# test_wasm_tools.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests of the search for a compiler and a linker that make WebAssembly."""

from __future__ import annotations

from pathlib import Path

import pytest

from sushicore.errors import ConfigError
from sushidsp.config import Config
from sushidsp.host_memory import MemoryHost
from sushidsp.processes_memory import MemoryProcesses
from sushidsp.services.wasm_tools import WasmTools, find_wasm_tools

pytestmark = pytest.mark.small

K_TARGETS = "  Registered Targets:\n    {0} - a target\n    x86-64 - another\n"
K_OWN = Path("own", "bin", "clang++")
K_FULL = Path("full", "bin", "clang++")
K_LINKER = Path("full", "bin", "wasm-ld")


def _config(**fields: str) -> Config:
    """Returns the settings of a Linux machine, whose programs have no suffix."""
    return Config(platform="linux", **fields)


def _compilers(**targets: str) -> MemoryProcesses:
    """Returns compilers that each print one target, by the folder they are in."""
    return MemoryProcesses({(str(Path(folder, "bin", "clang++")), "--print-targets"):
                            (0, K_TARGETS.format(target)) for folder, target in targets.items()})


def test_a_compiler_without_the_target_is_passed_over():
    """The build's own clang++ is asked first, and one that has the target wins."""
    host = MemoryHost(files=frozenset({K_FULL, K_LINKER}), toolchain_folders=(Path("full"),))
    processes = _compilers(own="aarch64", full="wasm32")

    found = find_wasm_tools(_config(cxx=str(K_OWN)), host, processes)

    assert found == WasmTools(str(K_FULL), str(K_LINKER))
    assert [asked[0] for asked in processes.asked] == [str(K_OWN), str(K_FULL)]


def test_the_linker_beside_the_compiler_wins_over_the_path():
    """wasm-ld is taken from the compiler's own folder when it is there."""
    host = MemoryHost(executables={"wasm-ld": "elsewhere"}, files=frozenset({K_LINKER}))

    found = find_wasm_tools(_config(cxx=str(K_FULL)), host, _compilers(full="wasm32"))

    assert found.linker == str(K_LINKER)


def test_the_linker_of_another_toolchain_serves():
    """A compiler without a wasm-ld beside it links with the one another toolchain holds."""
    host = MemoryHost(files=frozenset({K_LINKER}), toolchain_folders=(Path("full"),))

    found = find_wasm_tools(_config(cxx=str(K_OWN)), host, _compilers(own="wasm32"))

    assert found == WasmTools(str(K_OWN), str(K_LINKER))


def test_a_machine_without_a_compiler_for_it_says_what_to_install():
    """With no clang++ that has the target, the failure names LLVM."""
    with pytest.raises(ConfigError, match="Install LLVM"):
        find_wasm_tools(_config(cxx=str(K_OWN)), MemoryHost(), _compilers(own="aarch64"))


def test_a_machine_without_the_linker_names_it():
    """With a compiler and no wasm-ld, the failure names wasm-ld."""
    with pytest.raises(ConfigError, match="wasm-ld"):
        find_wasm_tools(_config(cxx=str(K_OWN)), MemoryHost(), _compilers(own="wasm32"))
