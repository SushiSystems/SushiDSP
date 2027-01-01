# build_trees.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Names the build tree of each build type and sanitizer."""

from __future__ import annotations

from sushicore.build_purpose import Purpose, PurposeSwitch
from sushicore.tree_catalog import TreeCatalog
from sushicore.tree_name import TreeName
from sushicore.tree_variants import TreeVariants

from .build_type import K_CMAKE_BUILD_TYPE, BuildType
from .sanitizer import Sanitizer

#: The word of each sanitizer in the name of its tree.
K_SANITIZER_WORD = {Sanitizer.address: "asan", Sanitizer.thread: "tsan"}

#: How CMake hears that a build is given away: no Steinberg ASIO SDK, no profiler, pinned libraries.
K_PURPOSE_SWITCH = PurposeSwitch("SUSHIDSP_DISTRIBUTION")

#: The features a tree can be built with; each gives the tree a name of its own.
K_TREE_VARIANTS = TreeVariants((K_PURPOSE_SWITCH.feature,))


#: The kinds of tree `sd build` makes, from which `sd clean` selects.
K_TREE_CATALOG = TreeCatalog(
    TreeCatalog.of_build_types([build_type.value for build_type in BuildType]),
    {sanitizer.value: word for sanitizer, word in K_SANITIZER_WORD.items()}, K_TREE_VARIANTS)


def tree_name(compiler: str, build_type: BuildType, sanitizer: Sanitizer | None = None,
              purpose: Purpose = Purpose.THIS_MACHINE) -> TreeName:
    """Returns the name of the one tree of these four, such as `clang-release-any-machine`.

    Args:
        compiler: The word of the compiler, from `Config.compiler_word`.
    """
    word = K_SANITIZER_WORD[sanitizer] if sanitizer is not None else ""
    return TreeName(compiler, K_CMAKE_BUILD_TYPE[build_type], word, K_PURPOSE_SWITCH.words(purpose))


def tree_options(build_type: BuildType, sanitizer: Sanitizer | None, purpose: Purpose) -> str:
    """Returns the options of `sd build` that make the tree of :func:`tree_name`."""
    flags = K_TREE_VARIANTS.build_flags(K_PURPOSE_SWITCH.words(purpose))
    return " ".join([*_tree_filter(build_type, sanitizer), *flags])


def clean_command(build_type: BuildType, sanitizer: Sanitizer | None, purpose: Purpose) -> str:
    """Returns the `sd clean` command line that removes the tree of :func:`tree_name`."""
    flags = K_TREE_VARIANTS.clean_flags(K_PURPOSE_SWITCH.words(purpose))
    return " ".join(["sd clean", *_tree_filter(build_type, sanitizer), *flags, "--yes"])


def _tree_filter(build_type: BuildType, sanitizer: Sanitizer | None) -> list[str]:
    """Returns the options `build` and `clean` share, the type and the sanitizer of a tree."""
    words = ["--type", build_type.value]
    return words if sanitizer is None else [*words, "--sanitize", sanitizer.value]
