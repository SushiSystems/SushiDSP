# library_packages.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Takes SushiLog as a built package and puts its run-time folders on the path.

See cli/README.md.
"""

from __future__ import annotations

from collections.abc import Callable, Mapping, Sequence
from pathlib import Path

from sushicore.build_tree import package_build_type
from sushicore.proc import CommandRunner
from sushicore.provision.sushi_packages import DigestRecord, PackageSet, RunDirs, StaleObjectGuard
from sushicore.provision.sushi_packages.package_builder import run_process
from sushicore.provision.sushi_packages import configure_arguments  # noqa: F401  (callers take it from here)

from ..config import Config
from ..package_resolver import PackageResolver

#: The file of a build tree that names the run-time folders of the packages it linked.
K_RUN_DIRS_FILE = ".sushidsp_package_dirs.json"


def resolve(cfg: Config, root: Path, build_type: str, report: Callable[[str], None],
            warn: Callable[[str], None], resolver: PackageResolver | None = None) -> PackageSet:
    """Return a built package of every library the project links, building a missing one.

    SushiDSP passes no option to a library, and the packages are built with the compiler
    ``cfg.resolved_compiler`` finds, as the build type ``package_build_type`` gives: a Debug tree
    links Release packages.

    Args:
        cfg: The resolved configuration.
        root: The project root.
        build_type: The build type of this configure, such as ``release``.
        report: Receives one ``reused`` or ``built`` line per library.
        warn: Receives the warnings of the resolver.
        resolver: Chooses the packages; none uses the one *cfg* holds.

    Raises:
        sushicore.provision.sushi_packages.PackageError: A package cannot be chosen.
    """
    compiler = cfg.resolved_compiler(root)
    packages_type = package_build_type(build_type)
    if resolver is not None:
        return resolver.resolve(root, packages_type, {}, report, warn, compiler)
    return cfg.sushi_packages(root, packages_type, {}, report=report, warn=warn, compiler=compiler)


#: The run-time folders of the packages a tree linked, kept in the tree for the commands that run it.
_RUN_DIRS = RunDirs(K_RUN_DIRS_FILE)

def record_run_dirs(tree: Path, dirs: Sequence[str]) -> None:
    """Write the run-time folders of the packages *tree* linked, for the commands that run it."""
    _RUN_DIRS.save(tree, dirs)


def read_run_dirs(tree: Path) -> list[str]:
    """Return the folders :func:`record_run_dirs` wrote for *tree*, none when it wrote none."""
    return _RUN_DIRS.read(tree)


def prepend_run_dirs(cfg: Config, env: dict[str, str], dirs: Sequence[str]) -> None:
    """Put *dirs* first on the search path of *env*, where a binary finds the package libraries."""
    _RUN_DIRS.prepend(env, dirs, cfg.is_windows)


#: The package digests each tree was built against, kept in the tree.
_DIGESTS = DigestRecord.for_module("sushidsp")


def clean_stale_objects(tree: Path, packages: PackageSet, env: Mapping[str, str],
                        runner: CommandRunner) -> bool:
    """Run the clean target of *tree* when it was built against other packages, then record them.

    A package link that moves to another digest keeps its path, so without this the build would
    keep objects compiled against the old headers.

    Returns:
        Whether the clean target ran.

    Raises:
        sushicore.provision.sushi_packages.PackageError: The clean target failed.
    """
    def run(command: list[str], cwd: Path, run_env: Mapping[str, str]) -> int:
        return run_process(command, cwd, run_env, runner)

    return StaleObjectGuard(_DIGESTS, run).prepare(tree, packages, env)
