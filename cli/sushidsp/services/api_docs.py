# api_docs.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Generates the API reference with Doxygen."""

from __future__ import annotations

from .build_trees import tree_folder
from .build_type import K_DEFAULT_TYPE
from .workspace import Workspace, current_workspace

_DOXYGEN_HINT = (
    "  - Windows: winget install DimitriVanHeesch.Doxygen\n"
    "  - Linux:   apt-get install -y doxygen graphviz\n"
    "  - macOS:   brew install doxygen graphviz\n"
    "  - or set doxygen_exe in cli/config.local.toml to an existing doxygen binary.")


def docs(workspace: Workspace | None = None) -> int:
    """Generates the API reference from the headers through .config/doxygen/Doxyfile.

    Args:
        workspace: The checkout to document; none documents the one `sd` runs in.
    """
    space = workspace or current_workspace()
    space.console.header("Doxygen Generation")
    root, cfg = space.root, space.config
    doxyfile = root / ".config" / "doxygen" / "Doxyfile"
    (root / "build" / "docs").mkdir(parents=True, exist_ok=True)
    return space.driver.doxygen(cfg, doxyfile, root,
                                env=space.build_env(tree_folder(root, K_DEFAULT_TYPE)),
                                install_hint=_DOXYGEN_HINT)
