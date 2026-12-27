# wasm_tools.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Finds the compiler and the linker that make WebAssembly on this machine."""

from __future__ import annotations

from collections.abc import Iterator
from dataclasses import dataclass
from pathlib import Path

from sushicore.errors import ConfigError

from ..config import Config
from ..host import Host
from ..processes import Processes

_COMPILER = "clang++"
_LINKER = "wasm-ld"
_TARGET = "wasm32"


@dataclass(frozen=True, slots=True)
class WasmTools:
    """Holds the two programs a module is made with.

    Attributes:
        compiler: The clang++ whose build holds the WebAssembly target.
        linker: The wasm-ld.
    """

    compiler: str
    linker: str


def find_wasm_tools(cfg: Config, host: Host, processes: Processes) -> WasmTools:
    """Returns the first clang++ that targets WebAssembly, and a wasm-ld for it.

    Raises:
        ConfigError: This machine has no such compiler, or no wasm-ld.
    """
    compiler = next((path for path in _compilers(cfg, host)
                     if _targets_wasm(path, processes)), None)
    if compiler is None:
        raise ConfigError("No clang++ on this machine makes WebAssembly. Install LLVM from "
                          "https://releases.llvm.org, whose clang++ does, and put it on PATH.")
    linker = next(_linkers(cfg, host, compiler), None)
    if linker is None:
        raise ConfigError(f"There is no {_LINKER}, which links WebAssembly. It is part of LLVM's "
                          "lld package; put it on PATH.")
    return WasmTools(compiler, linker)


def _targets_wasm(compiler: str, processes: Processes) -> bool:
    """Tells whether a clang++ was built with the WebAssembly target."""
    code, printed = processes.capture([compiler, "--print-targets"])
    return code == 0 and _TARGET in printed.split()


def _compilers(cfg: Config, host: Host) -> Iterator[str]:
    """Yields every clang++ found: the build's own, the one on PATH, the provisioned ones."""
    chosen = cfg.resolved_compiler(host=host)
    if chosen and Path(chosen).stem == _COMPILER:
        yield chosen
    on_path = host.which(_COMPILER)
    if on_path:
        yield on_path
    yield from _provisioned(cfg, host, _COMPILER)


def _linkers(cfg: Config, host: Host, compiler: str) -> Iterator[str]:
    """Yields every wasm-ld found: beside the compiler, on PATH, the provisioned ones."""
    beside = Path(compiler).with_name(_file_name(cfg, _LINKER))
    if host.is_file(beside):
        yield str(beside)
    on_path = host.which(_LINKER)
    if on_path:
        yield on_path
    yield from _provisioned(cfg, host, _LINKER)


def _file_name(cfg: Config, name: str) -> str:
    """Returns the file name of a program on this platform."""
    return f"{name}.exe" if cfg.is_windows else name


def _provisioned(cfg: Config, host: Host, name: str) -> Iterator[str]:
    """Yields the program *name* of every toolchain in the provision roots."""
    for toolchain in host.toolchains():
        program = toolchain / "bin" / _file_name(cfg, name)
        if host.is_file(program):
            yield str(program)
