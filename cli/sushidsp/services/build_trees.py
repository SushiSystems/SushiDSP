# build_trees.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Names the build tree of each build type and sanitizer."""

from __future__ import annotations

from pathlib import Path

from sushicore.build_purpose import Purpose, PurposeSwitch
from sushicore.tree_variants import K_PLAIN_NAME, TreeVariants

from .build_type import K_CMAKE_BUILD_TYPE, BuildType
from .sanitizer import Sanitizer

#: The name of the tree each sanitizer owns; the plain tree is `default`.
K_TREE_NAME = {None: K_PLAIN_NAME, Sanitizer.address: "asan", Sanitizer.thread: "tsan"}

#: How CMake hears that a build is given away: no Steinberg ASIO SDK, no profiler, pinned libraries.
K_PURPOSE_SWITCH = PurposeSwitch("SUSHIDSP_DISTRIBUTION")

#: The features a tree can be built with; each gives the tree a name of its own.
K_TREE_VARIANTS = TreeVariants((K_PURPOSE_SWITCH.feature,))


def tree_folder(root: Path, build_type: BuildType, sanitizer: Sanitizer | None = None,
                purpose: Purpose = Purpose.THIS_MACHINE) -> Path:
    """Returns `build/<name>-<type>` of the checkout at *root*, the one tree of these three."""
    return K_TREE_VARIANTS.directory(root, K_TREE_NAME[sanitizer], K_CMAKE_BUILD_TYPE[build_type],
                                     K_PURPOSE_SWITCH.words(purpose))


def tree_options(build_type: BuildType, sanitizer: Sanitizer | None, purpose: Purpose) -> str:
    """Returns the options of `sd build` that make the tree of :func:`tree_folder`."""
    flags = K_TREE_VARIANTS.build_flags(K_PURPOSE_SWITCH.words(purpose))
    return " ".join([*_tree_filter(build_type, sanitizer), *flags])


def clean_command(build_type: BuildType, sanitizer: Sanitizer | None, purpose: Purpose) -> str:
    """Returns the `sd clean` command line that removes the tree of :func:`tree_folder`."""
    flags = K_TREE_VARIANTS.clean_flags(K_PURPOSE_SWITCH.words(purpose))
    return " ".join(["sd clean", *_tree_filter(build_type, sanitizer), *flags, "--yes"])


def _tree_filter(build_type: BuildType, sanitizer: Sanitizer | None) -> list[str]:
    """Returns the options `build` and `clean` share, the type and the sanitizer of a tree."""
    words = ["--type", build_type.value]
    return words if sanitizer is None else [*words, "--sanitize", sanitizer.value]
