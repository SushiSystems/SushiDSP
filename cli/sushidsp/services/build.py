# build.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Builds a tree of SushiDSP, configured first when it needs it."""

from __future__ import annotations

from collections.abc import Sequence
from pathlib import Path

from sushicore import build_admission, build_report
from sushicore.build_purpose import Purpose
from sushicore.job_resolution import resolve_jobs
from sushicore.ninja_log import NinjaLogMark, mark_ninja_log

from .build_trees import tree_folder
from .build_type import K_CMAKE_BUILD_TYPE, BuildType, resolve_build_type
from .configure import configure, link_packages, refuse_a_wrong_start
from .sanitizer import Sanitizer
from .service_console import ServiceConsole
from .workspace import Workspace, current_workspace


def _needs_configure(space: Workspace, build_dir: Path) -> bool:
    """Tells whether the tree must be configured before it can be compiled.

    CMake's platform default, the generator left empty when no compiler is found, leaves no
    generator sentinel, so the driver cannot judge it and the cache file stands in.
    """
    generator = space.config.resolved_generator()
    if generator:
        return space.driver.needs_configure(build_dir, generator)
    return not (build_dir / "CMakeCache.txt").is_file()


def _print_report(console: ServiceConsole, build_dir: Path, mark: NinjaLogMark) -> None:
    """Prints the report of the build that ran after *mark* and saves it in the tree."""
    report = build_report.of_build(build_dir, mark, build_admission.state_dir(build_dir))
    for line in report.lines():
        console.info(line)
    console.info(f"Report: {report.write(build_dir)}")


def build(build_type: BuildType | None,
          defines: Sequence[str] | None = None, sanitizer: Sanitizer | None = None,
          jobs: int | None = None, keep_going: bool = False, report: bool = False,
          workspace: Workspace | None = None, runs_on: Purpose | None = None) -> int:
    """Configures when the tree needs it or *defines* are given, then compiles every target.

    A tree configured with another generator, or for another source folder, is refused, because
    CMake cannot change either in place; nothing removes a tree but `sd clean`.

    Args:
        defines: `VAR=VALUE` cache variables; any of them reconfigures a configured tree.
        sanitizer: Builds the tree that sanitizer owns.
        jobs: Compile jobs; none takes the build_jobs key, else the hardware threads.
        keep_going: Goes on after an error with every step that does not need the failed one.
        report: Prints the edges this build compiled and saves the report in the tree.
        workspace: The checkout to build; none builds the one `sd` runs in.
        runs_on: What the tree is built for; none takes the settings, else this machine.

    Raises:
        sushicore.errors.ConfigError: The tree holds another build type or purpose, *defines* name
            one, or the compiler found needs a ninja that is not there.
        sushicore.build_admission.BuildStoppedError: The gate's stop file exists.
    """
    space = workspace or current_workspace()
    console = space.console
    build_type = resolve_build_type(build_type)
    root, cfg = space.root, space.config
    purpose = space.purpose("build", runs_on)
    build_dir = tree_folder(root, build_type, sanitizer, purpose)
    refuse_a_wrong_start(space, build_type, sanitizer, purpose, defines)

    # The packages are chosen on every build, so a changed library reaches the link and the path.
    packages = link_packages(space, build_dir, build_type)
    if packages is None:
        return 1

    if defines or _needs_configure(space, build_dir):
        rc = configure(build_type, defines, packages, sanitizer, workspace=space, runs_on=purpose)
        if rc != 0:
            return rc

    mark = mark_ninja_log(build_dir)
    rc = space.driver.compile(cfg, build_dir, cwd=root, env=space.build_env(build_dir),
                              config=K_CMAKE_BUILD_TYPE[build_type],
                              jobs=resolve_jobs(jobs, cfg.build_jobs, space.hardware_threads),
                              keep_going=keep_going)
    if report:
        _print_report(console, build_dir, mark)
    return rc
