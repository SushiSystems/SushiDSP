# bench.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Builds and runs the benchmark program."""

from __future__ import annotations

from collections.abc import Sequence

from sushicore.build_purpose import Purpose

from . import discovery
from .build import build
from .build_trees import tree_folder
from .build_type import K_BENCHMARK_TYPE, K_CMAKE_BUILD_TYPE, BuildType, resolve_build_type
from .workspace import Workspace, current_workspace

_BENCHMARK = "sushidsp_bench"


def bench(build_type: BuildType | None, groups: Sequence[str] = (),
          workspace: Workspace | None = None, runs_on: Purpose | None = None) -> int:
    """Builds when needed, then runs the benchmark program over the groups *groups* name.

    Args:
        groups: Substrings of the case groups to run; none runs every group.
        workspace: The checkout to benchmark; none uses the one `sd` runs in.
        runs_on: What the measured tree is built for; none takes the settings, else this machine.

    Returns:
        The build's code when it fails, 1 when the tree holds no benchmark program, else the
        program's own code.
    """
    space = workspace or current_workspace()
    build_type = resolve_build_type(build_type, K_BENCHMARK_TYPE)
    purpose = space.purpose("bench", runs_on)
    rc = build(build_type, workspace=space, runs_on=purpose)
    if rc != 0:
        return rc

    root = space.root
    build_dir = tree_folder(root, build_type, purpose=purpose)
    exe = discovery.resolve(build_dir, space.console, target=_BENCHMARK, sort=False, default=None)
    if exe is None:
        return 1
    space.console.header(f"Benchmark ({K_CMAKE_BUILD_TYPE[build_type]})")
    return space.runner.run([str(exe), *groups], root, space.build_env(build_dir))
