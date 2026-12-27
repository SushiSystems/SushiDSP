# test_gear.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests of `sd gear new` and `sd gear build`: the file they write and the command they run."""

from __future__ import annotations

from dataclasses import replace
from pathlib import Path

import pytest
from typer.testing import CliRunner

from sushidsp.cli import app
from sushidsp.host_memory import MemoryHost
from sushidsp.processes_memory import MemoryProcesses
from sushidsp.services import gear as gear_svc

pytestmark = pytest.mark.medium

K_STARTER = Path("modules", "session", "gear_runtime", "programs", "starter_pedal.cpp")
K_STARTER_TEXT = ("/* a licence */\n#include <x>\nclass StarterPedal\n{\n};\n"
                  "SUSHIDSP_PROGRAM(StarterPedal);\n")


@pytest.fixture
def starter(project):
    """Returns the scratch checkout with a starter program in it."""
    path = project.root / K_STARTER
    path.parent.mkdir(parents=True)
    path.write_text(K_STARTER_TEXT, encoding="utf-8")
    return project


@pytest.fixture
def compiling(project):
    """Returns the scratch checkout's workspace on a machine that makes WebAssembly."""
    return replace(project.workspace,
                   host=MemoryHost(executables={"wasm-ld": "ld/wasm-ld"}),
                   processes=MemoryProcesses({("clang++", "--print-targets"): (0, " wasm32 - ")}))


def test_a_new_program_is_named_after_its_file_and_carries_no_licence(starter):
    """The class takes the file's name, and the text starts at the first include."""
    source = starter.root / "my_preamp.cpp"

    assert gear_svc.new(source, starter.workspace) == 0

    assert source.read_text(encoding="utf-8") == (
        "#include <x>\nclass MyPreamp\n{\n};\nSUSHIDSP_PROGRAM(MyPreamp);\n")


def test_a_new_program_never_overwrites_a_file(starter):
    """A file that is there stays as it is, and the command fails."""
    source = starter.root / "mine.cpp"
    source.write_text("mine", encoding="utf-8")

    assert gear_svc.new(source, starter.workspace) == 1

    assert source.read_text(encoding="utf-8") == "mine"


@pytest.mark.parametrize("name", ["mine.txt", "5150.cpp", "missing/mine.cpp"])
def test_a_name_no_program_can_have_is_refused(starter, name):
    """A file that is no C++ file, names no class or lies in no folder is not written."""
    source = starter.root / name

    assert gear_svc.new(source, starter.workspace) == 1

    assert not source.exists()
    assert len(starter.console.texts("error")) == 1


def test_build_compiles_the_file_against_the_checkouts_headers(project, compiling):
    """The compiler gets the file, the module beside it, the headers and the linker found."""
    source = project.root / "mine.cpp"
    source.write_text("", encoding="utf-8")

    assert gear_svc.build(source, workspace=compiling) == 0

    (command,) = project.commands
    assert command[0] == "clang++" and str(source) in command
    assert command[command.index("-o") + 1] == str(project.root / "mine.wasm")
    assert command[command.index("-I") + 1] == str(
        project.root / "modules" / "session" / "gear_runtime" / "include")
    assert "-fuse-ld=ld/wasm-ld" in command


def test_build_of_a_missing_file_compiles_nothing(project, compiling):
    """A source that is not there ends in one error line."""
    assert gear_svc.build(project.root / "none.cpp", workspace=compiling) == 1

    assert project.commands == []
    assert len(project.console.texts("error")) == 1


def test_build_without_a_compiler_says_so(project):
    """A machine that makes no WebAssembly ends in one error line."""
    source = project.root / "mine.cpp"
    source.write_text("", encoding="utf-8")
    bare = replace(project.workspace, host=MemoryHost(), processes=MemoryProcesses())

    assert gear_svc.build(source, workspace=bare) == 1

    assert project.commands == []
    (line,) = project.console.texts("error")
    assert "WebAssembly" in line


def test_the_command_hands_the_output_to_the_service(project, compiling):
    """sd gear build -o writes the module where it is told."""
    source, module = project.root / "mine.cpp", project.root / "other.wasm"
    source.write_text("", encoding="utf-8")

    result = CliRunner().invoke(app, ["gear", "build", str(source), "-o", str(module)],
                                obj=compiling)

    assert result.exit_code == 0
    (command,) = project.commands
    assert command[command.index("-o") + 1] == str(module)
