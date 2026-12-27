# gear.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Starts and compiles the programs people put into their gear."""

from __future__ import annotations

import re
from pathlib import Path

from sushicore.errors import ConfigError

from ..config import system_host
from .wasm_tools import find_wasm_tools
from .workspace import Workspace, current_workspace

_RUNTIME = Path("modules", "session", "gear_runtime")
_STARTER = _RUNTIME / "programs" / "starter_pedal.cpp"
_STARTER_CLASS = "StarterPedal"
_FIRST_LINE = "#include"
_MODULE_SUFFIX = ".wasm"

# The stack is small, since a program's state is a global; the flags are in the module's README.
_COMPILE_FLAGS = ("--target=wasm32", "-std=c++17", "-O3", "-ffreestanding", "-fno-exceptions",
                  "-fno-rtti", "-msimd128", "-mbulk-memory", "-Wall", "-Wextra")
_LINK_FLAGS = ("-nostdlib", "-Wl,--no-entry", "-Wl,--strip-all", "-Wl,-z,stack-size=65536")


def new(source: Path, workspace: Workspace | None = None) -> int:
    """Writes the starter program into a new C++ file, its class named after the file.

    Args:
        source: The file to write; its folder exists and it does not.
        workspace: The checkout the starter is copied from; none uses the one `sd` runs in.

    Returns:
        0, or 1 after one error line when the file cannot be started.
    """
    space = workspace or current_workspace()
    name = _class_name(source.stem)
    if source.suffix != ".cpp" or not name:
        space.console.error(f"{source} is not a name for a C++ file, such as my_preamp.cpp.")
        return 1
    if source.exists():
        space.console.error(f"{source} is already there. Give another name.")
        return 1
    if not source.parent.is_dir():
        space.console.error(f"The folder {source.parent} is not there.")
        return 1
    starter = (space.root / _STARTER).read_text(encoding="utf-8")
    text = starter[starter.index(_FIRST_LINE):].replace(_STARTER_CLASS, name)
    source.write_text(text, encoding="utf-8")
    space.console.success(f"Wrote {source}. Compile it with `sd gear build {source}`.")
    return 0


def build(source: Path, output: Path | None = None, workspace: Workspace | None = None) -> int:
    """Compiles a program into the WebAssembly module the editor loads.

    Args:
        source: The C++ file.
        output: The module to write; none writes it beside the source.
        workspace: The checkout whose headers are used; none uses the one `sd` runs in.

    Returns:
        0, 1 when there is no source or no compiler, else the compiler's exit code.
    """
    space = workspace or current_workspace()
    if not source.is_file():
        space.console.error(f"{source} is not there. `sd gear new {source}` starts one.")
        return 1
    try:
        tools = find_wasm_tools(space.config, space.host or system_host(), space.processes)
    except ConfigError as error:
        space.console.error(str(error))
        return 1
    module = output or source.with_suffix(_MODULE_SUFFIX)
    command = [tools.compiler, *_COMPILE_FLAGS, "-I", str(space.root / _RUNTIME / "include"),
               str(source), *_LINK_FLAGS, f"-fuse-ld={tools.linker}", "-o", str(module)]
    code = space.runner.run(command, space.root)
    if code == 0:
        space.console.success(f"Wrote {module}. Load it on the Inside page of a piece of gear.")
    return code


def _class_name(stem: str) -> str:
    """Returns a file's name as a class's, or '' when it cannot be one."""
    words = re.findall(r"[A-Za-z0-9]+", stem)
    name = "".join(word[0].upper() + word[1:] for word in words)
    return name if name[:1].isalpha() else ""
