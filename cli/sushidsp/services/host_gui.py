# host_gui.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Builds and launches the standalone host GUI."""

from __future__ import annotations

import os
from collections.abc import Sequence
from pathlib import Path

from sushicore.build_purpose import Purpose

from ..config import Config
from .build import build
from .build_trees import tree_folder
from .build_type import K_CMAKE_BUILD_TYPE, BuildType, resolve_build_type
from .workspace import Workspace, current_workspace

_HOST_GUI = "sushidsp_host_gui"
_HOST_GUI_FOLDERS = (Path("applications", "host_gui"), Path("bin"))


def _locate_host_gui(cfg: Config, build_dir: Path, config: str) -> Path | None:
    """Returns the host GUI binary the tree holds for *config*, or None.

    A multi-config generator keeps each configuration in a folder of its own; a single-config
    tree holds one binary, of the type it was configured with.
    """
    name = f"{_HOST_GUI}.exe" if os.name == "nt" else _HOST_GUI
    suffix = Path(config) if cfg.is_multi_config() else Path()
    for folder in _HOST_GUI_FOLDERS:
        candidate = build_dir / folder / suffix / name
        if candidate.is_file():
            return candidate
    return None


def host(build_type: BuildType | None = None, launch: bool = True,
         app_args: Sequence[str] | None = None, workspace: Workspace | None = None,
         runs_on: Purpose | None = None) -> int:
    """Builds the requested type, then launches the standalone host GUI of that type.

    Args:
        launch: False stops after the build.
        app_args: Arguments handed to the host GUI unchanged.
        workspace: The checkout to build and launch from; none uses the one `sd` runs in.
        runs_on: What the tree is built for; none takes the settings, else this machine.

    Returns:
        The build's code when it fails or *launch* is off, 1 when the tree holds no host GUI,
        130 after Ctrl+C, else the host GUI's own exit code.
    """
    space = workspace or current_workspace()
    console = space.console
    build_type = resolve_build_type(build_type)
    purpose = space.purpose("host", runs_on)
    rc = build(build_type, workspace=space, runs_on=purpose)
    if rc != 0 or not launch:
        return rc

    root, cfg = space.root, space.config
    build_dir = tree_folder(root, build_type, purpose=purpose)
    config = K_CMAKE_BUILD_TYPE[build_type]

    exe = _locate_host_gui(cfg, build_dir, config)
    if exe is None:
        console.error(
            f"{_HOST_GUI} was not found under {build_dir} after a {config} build. "
            "It is built only when SUSHIDSP_BUILD_GUI is ON.")
        return 1

    console.header(f"Launching {exe.name} ({config})")
    return space.app_runner.run([str(exe), *(app_args or ())], root, space.build_env(build_dir))
