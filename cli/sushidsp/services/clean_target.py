# clean_target.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Holds what the shared `clean` command acts on, and removes a tree."""

from __future__ import annotations

import os
import stat
from dataclasses import dataclass
from pathlib import Path

from sushicore.cmake_driver import CleanTreeError

from .build_trees import K_TREE_NAME
from .service_console import ServiceConsole
from .workspace import Workspace, current_workspace


def _rmtree(space: "Workspace", build_dir: Path) -> None:
    """Removes the build tree, read-only files included; raises OSError when a file stays."""
    def make_writable_and_retry(func, target, _exc_info) -> None:
        """Clears the read-only bit FetchContent's git objects carry and retries once."""
        os.chmod(target, stat.S_IWRITE)
        func(target)

    space.files.rmtree(build_dir, make_writable_and_retry)


def _partly_removed(error: OSError, build_dir: Path) -> str:
    """Returns the one line that names the file that stayed and the tree left partly removed."""
    return (f"Could not remove {error.filename or build_dir} ({error.strerror}); {build_dir} "
            "is left partly removed. Close the program that holds the file and run again.")


#: The tree name of each sanitizer value, ``None`` for the plain tree, as `sd clean` reads them.
K_CLEAN_TREE_NAMES = {None: K_TREE_NAME[None],
                       **{sanitizer.value: name for sanitizer, name in K_TREE_NAME.items()
                          if sanitizer is not None}}


class _TreeRemover:
    """Removes a build tree through the workspace's files, as `sd build` does."""

    def __init__(self, space: Workspace) -> None:
        self._space = space

    def clean_tree(self, build_dir: Path) -> None:
        """Removes *build_dir*.

        Raises:
            CleanTreeError: A file in the tree could not be removed; the message names it.
        """
        console = self._space.console
        console.info(f"Removing {build_dir} ...")
        try:
            _rmtree(self._space, build_dir)
        except OSError as error:
            raise CleanTreeError(_partly_removed(error, build_dir)) from error
        console.success(f"{build_dir} removed.")


@dataclass(frozen=True)
class CleanTarget:
    """What the shared `clean` command acts on: the checkout, where it prints and what removes."""

    root: Path
    console: ServiceConsole
    driver: _TreeRemover


def clean_target(workspace: Workspace | None = None) -> CleanTarget:
    """Returns the checkout *workspace* holds, or the one `sd` runs in, for the clean command."""
    space = workspace or current_workspace()
    return CleanTarget(space.root, space.console, _TreeRemover(space))
