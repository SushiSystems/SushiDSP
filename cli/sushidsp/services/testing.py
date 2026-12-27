# testing.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Runs SushiDSP's tests through the shared test command."""

from __future__ import annotations

from collections.abc import Sequence

from sushicore.build_purpose import Purpose
from sushicore.testing import ModuleTests, SanitizedTests, TestLabel, run_tests, select_labels
from sushicore.testing.program_runner import ProgramRunner

from ..config import PROFILE
from .build import build
from .build_trees import tree_folder
from .build_type import K_CMAKE_BUILD_TYPE, BuildType, resolve_build_type
from .sanitizer import Sanitizer
from .workspace import Workspace, current_workspace


def test(build_type: BuildType | None, sizes: Sequence[TestLabel] = (),
         filter: str | None = None, sanitizer: Sanitizer | None = None,
         jobs: int | None = None, repeat: int = 0, every_size: bool = False,
         workspace: Workspace | None = None, runs_on: Purpose | None = None) -> int:
    """Builds when needed, then runs the tests *sizes* and *filter* select through sushicore.

    Args:
        sizes: The sizes to run; none runs small and medium.
        filter: A ctest -R regex over the `Suite.Case` names the test build registers.
        sanitizer: Builds with this sanitizer first.
        jobs: Tests run at once; none takes the build_jobs key, else sushicore's default, and free
            memory may lower either.
        repeat: Reruns each test up to this many times, stopping at its first failure.
        every_size: Runs every size, the large tests included.
        workspace: The checkout to test; none tests the one `sd` runs in.
        runs_on: What the tested tree is built for; none takes the settings, else this machine.
    """
    space = workspace or current_workspace()
    build_type = resolve_build_type(build_type)
    purpose = space.purpose("test", runs_on)
    # The shared command builds a sanitizer's tree itself, and judges no time limit under it.
    if sanitizer is None:
        rc = build(build_type, workspace=space, runs_on=purpose)
        if rc != 0:
            return rc

    root, cfg = space.root, space.config
    build_dir = tree_folder(root, build_type, sanitizer, purpose)
    env = space.build_env(build_dir)
    config = K_CMAKE_BUILD_TYPE[build_type]
    module = ModuleTests(
        profile=PROFILE, project_root=lambda: root, console=lambda: space.console,
        build_tree=lambda: build_dir, run=space.runner.run,
        run_ctest=lambda directory, **options: space.driver.ctest_run(
            cfg, directory, env, config=config, **options),
        run_program=ProgramRunner(build_dir, space.runner.run, env),
        # The build above succeeded just now, so the tree is current whatever its generator.
        rebuilt=lambda directory: True,
        configured_jobs=lambda: cfg.build_jobs,
        sanitized=_sanitized_tests(space, build_type, purpose))
    return run_tests(module, select_labels(sizes, every_size=every_size), name_filter=filter,
                     repeat=repeat, jobs=jobs, every_size=every_size,
                     sanitizer=sanitizer.value if sanitizer else None)


def _sanitized_tests(space: Workspace, build_type: BuildType, purpose: Purpose) -> SanitizedTests:
    """Returns the sanitizer trees of *build_type* and *purpose* the shared test command tests."""
    return SanitizedTests(
        names=tuple(item.value for item in Sanitizer),
        build=lambda name: build(build_type, sanitizer=Sanitizer(name), workspace=space,
                                 runs_on=purpose),
        tree=lambda name: tree_folder(space.root, build_type, Sanitizer(name), purpose))
