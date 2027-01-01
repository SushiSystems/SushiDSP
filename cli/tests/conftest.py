# conftest.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Holds the size rules and the fixtures every CLI test of SushiDSP shares."""

from __future__ import annotations

import os
from dataclasses import dataclass, field
from pathlib import Path

import pytest

from sushicore.console_memory import RecordingConsole
from sushicore.proc_memory import RecordingRunner
from sushicore.tree_name import TreeName

from sushidsp.config import Config
from sushidsp.package_resolver_memory import MemoryPackages
from sushidsp.services.workspace import Workspace


K_SIZE_TIMEOUTS = {"small": 1, "medium": 10, "large": 120}


def _sizes_of(item: pytest.Item) -> list[str]:
    """Returns the size labels *item* carries, one entry per label."""
    return [mark.name for mark in item.iter_markers() if mark.name in K_SIZE_TIMEOUTS]


def pytest_collection_modifyitems(items: list[pytest.Item]) -> None:
    """Fails collection when a test carries no size or more than one, and gives each its timeout."""
    wrong = [f"{item.nodeid}: {_sizes_of(item) or 'no size'}"
             for item in items if len(_sizes_of(item)) != 1]
    if wrong:
        raise pytest.UsageError(f"every test carries exactly one size: {', '.join(wrong)}")
    for item in items:
        item.add_marker(pytest.mark.timeout(K_SIZE_TIMEOUTS[_sizes_of(item)[0]]))


@dataclass
class Project:
    """Holds a scratch checkout and what the services did to it."""

    root: Path
    runner: RecordingRunner
    console: RecordingConsole
    packages: MemoryPackages
    workspace: Workspace
    build_dir: Path = field(init=False)

    @property
    def commands(self) -> list[list[str]]:
        """Returns the argv of every command the runner was handed to run, in order.

        The queries sushicore only captures, such as its question to the compiler for ld.lld,
        are left out.
        """
        return [list(command.argv) for command in self.runner.commands if not command.captured]

    def __post_init__(self) -> None:
        """Derives the default tree's path, build/clang-debug, from the root."""
        self.build_dir = self.tree_of("Debug")

    def tree_of(self, build_type: str = "Debug", sanitizer: str = "",
                features: tuple[str, ...] = ()) -> Path:
        """Returns the path of the tree of *build_type* and of the words of its flags."""
        return self.root / "build" / TreeName("clang", build_type, sanitizer, features).folder

    def configure_tree(self, build_type: str = "Debug", sanitizer: str = "",
                       features: tuple[str, ...] = ()) -> Path:
        """Plants the files a finished Ninja configure and build of *build_type* leave behind."""
        tree = self.tree_of(build_type, sanitizer, features)
        tree.mkdir(parents=True, exist_ok=True)
        (tree / "build.ninja").write_text("", encoding="utf-8")
        (tree / "CMakeCache.txt").write_text(
            f"CMAKE_BUILD_TYPE:STRING={build_type}\nCMAKE_GENERATOR:INTERNAL=Ninja\n",
            encoding="utf-8")
        return tree

    def plant_executable(self, stem: str, *folders: str, build_type: str = "Debug") -> Path:
        """Creates an empty runnable file named *stem* under the tree of *build_type*."""
        exe = self.tree_of(build_type).joinpath(
            *folders, f"{stem}.exe" if os.name == "nt" else stem)
        exe.parent.mkdir(parents=True, exist_ok=True)
        exe.write_text("", encoding="utf-8")
        exe.chmod(0o755)
        return exe

    def plant_host_gui(self, *folders: str, build_type: str = "Debug") -> Path:
        """Creates an empty host GUI binary under the tree's applications/host_gui."""
        return self.plant_executable("sushidsp_host_gui", "applications", "host_gui", *folders,
                                     build_type=build_type)


@pytest.fixture
def project(tmp_path) -> Project:
    """Returns a scratch checkout whose workspace records argv and starts nothing."""
    (tmp_path / "CMakeLists.txt").write_text("project(x)\n", encoding="utf-8")
    console = RecordingConsole()
    runner = RecordingRunner(console)
    cfg = Config(cxx="clang++", generator="Ninja", ninja_exe="ninja",
                 ccache_exe=str(tmp_path / "no_ccache"))
    packages = MemoryPackages()
    workspace = Workspace(tmp_path, cfg, console, runner, runner, environment={},
                          packages=packages)
    return Project(tmp_path, runner, console, packages, workspace)
