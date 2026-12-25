# build_trees.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Names the build tree of each build type and sanitizer."""

from __future__ import annotations

from pathlib import Path

from sushicore.build_tree import tree_dir

from .build_type import K_CMAKE_BUILD_TYPE, BuildType
from .sanitizer import Sanitizer

#: The name of the tree each sanitizer owns; the plain tree is `default`.
K_TREE_NAME = {None: "default", Sanitizer.address: "asan", Sanitizer.thread: "tsan"}


def tree_folder(root: Path, build_type: BuildType, sanitizer: Sanitizer | None = None) -> Path:
    """Returns `build/<name>-<type>` of the checkout at *root*, the one tree of that pair."""
    return tree_dir(root, K_TREE_NAME[sanitizer], K_CMAKE_BUILD_TYPE[build_type])
