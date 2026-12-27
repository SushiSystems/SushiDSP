# run.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Runs a program a tree already holds."""

from __future__ import annotations

from collections.abc import Sequence

from sushicore.build_purpose import Purpose
from sushicore.example_catalog import ExampleCatalog

from . import discovery
from .build_trees import tree_folder, tree_options
from .build_type import BuildType, resolve_build_type
from .workspace import Workspace, current_workspace


def run(target: str | None = None, sort: bool = False,
        app_args: Sequence[str] | None = None, build_type: BuildType | None = None,
        workspace: Workspace | None = None, list_all: bool = False,
        runs_on: Purpose | None = None) -> int:
    """Runs an executable the tree of *build_type* already holds, without building first.

    Args:
        target: The executable's name, matched exactly and then as a substring; None runs
            the configured `target_bin`.
        sort: Prompts for one built example from a list and ignores *target*.
        list_all: Makes the prompt list every executable, not only the examples.
        app_args: Arguments handed to the executable unchanged.
        build_type: Whose tree to look in; none is the default type's.
        workspace: The checkout to run from; none uses the one `sd` runs in.
        runs_on: What the tree is built for; none takes the settings, else this machine.

    Returns:
        1 when there is no build tree or no match, 130 after Ctrl+C, else the executable's code.
    """
    space = workspace or current_workspace()
    console = space.console
    root, cfg = space.root, space.config
    build_type = resolve_build_type(build_type)
    purpose = space.purpose("run", runs_on)
    build_dir = tree_folder(root, build_type, purpose=purpose)
    if not build_dir.is_dir():
        console.error(
            f"{build_dir} does not exist. Run "
            f"`sd build {tree_options(build_type, None, purpose)}` first.")
        return 1

    exe = discovery.resolve(build_dir, console, examples=ExampleCatalog.in_project(root),
                            target=target, sort=sort, default=cfg.target_bin, list_all=list_all)
    if exe is None:
        return 1

    console.info(f"Executing: {exe}")
    return space.app_runner.run([str(exe), *(app_args or ())], root, space.build_env(build_dir))
