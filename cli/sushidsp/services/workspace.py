# workspace.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Holds the checkout a service acts on and what it reaches the outside through."""

from __future__ import annotations

from collections.abc import Callable, Mapping, Sequence
from dataclasses import dataclass
from functools import cached_property
from pathlib import Path

from sushicore import build_admission
from sushicore.aliases import AliasTable
from sushicore.build_purpose import Purpose, choose_purpose
from sushicore.cmake_driver import CMakeDriver
from sushicore.proc import CommandRunner, Runner

from .. import console
from ..aliases import ALIASES
from ..config import PROFILE, Config, find_project_root, load_config
from ..env import load_build_env
from ..files import Files
from ..files_system import SystemFiles
from ..host import Host
from ..package_resolver import PackageResolver
from ..processes import Processes
from ..processes_system import SystemProcesses
from . import library_packages
from .build_trees import tree_name
from .build_type import BuildType
from .checkers import package_checkers
from .sanitizer import Sanitizer
from .service_console import ServiceConsole


@dataclass(frozen=True)
class Workspace:
    """Holds what a service acts on and acts through.

    Attributes:
        root: The checkout's root folder.
        config: The resolved configuration.
        console: Where the service prints.
        runner: What starts cmake, ctest, the benchmark and the checkers.
        app_runner: What starts the host GUI and the executables `sd run` picks; it turns
            Ctrl+C into exit code 130.
        environment: The environment the started commands run under; ``None`` assembles it per
            tree through ``sushidsp.env.load_build_env``.
        aliases: The old spellings and the record of which of them were announced; a test hands
            in its own table.
        files: What removes a build tree.
        processes: What runs a checker to read the rules it lists, and a compiler its targets.
        host: What reads the machine for a compiler; none reads the one `sd` runs on.
        packages: What chooses the library packages; none uses the one the configuration holds.
        threads: Returns the hardware threads a compile uses without a job count; none reads the
            machine through the memory gate.
        checkers: Returns the modules of the shared checkers `sd check --report` and `--rule` run
            one by one; none reads the list ``sushicore.tools.check_all`` runs.
    """

    root: Path
    config: Config
    console: ServiceConsole
    runner: CommandRunner
    app_runner: CommandRunner
    environment: Mapping[str, str] | None = None
    aliases: AliasTable = ALIASES
    files: Files = SystemFiles()
    processes: Processes = SystemProcesses()
    host: Host | None = None
    packages: PackageResolver | None = None
    threads: Callable[[], int] | None = None
    checkers: Callable[[], Sequence[str]] | None = None

    def tree_path(self, build_type: "BuildType", sanitizer: "Sanitizer | None" = None,
                  purpose: Purpose = Purpose.THIS_MACHINE) -> Path:
        """Returns the build tree these three own, build/<compiler>-<type> and their words."""
        name = tree_name(self.config.compiler_word(self.host), build_type, sanitizer, purpose)
        return name.directory(self.root, self.driver.cached_value)

    def purpose(self, command: str, asked: Purpose | None) -> Purpose:
        """Returns what *command* builds for: *asked*, else the settings, else the command itself."""
        return choose_purpose(command, self.config.runs_on, asked)

    def shared_checkers(self) -> Sequence[str]:
        """Returns the module of each shared checker, in the order SushiCore's check runs them."""
        return (self.checkers or package_checkers)()

    def hardware_threads(self) -> int:
        """Returns the threads a compile uses when no job count was given."""
        return (self.threads or build_admission.hardware_threads)()

    @cached_property
    def driver(self) -> CMakeDriver:
        """Returns the cmake, ctest and doxygen driver over this workspace's console and runner."""
        return CMakeDriver(self.console, self.runner)

    def build_env(self, build_dir: Path) -> dict[str, str]:
        """Returns the environment cmake, ctest and the programs run under for *build_dir*.

        The run-time folders of the library packages the tree linked go first on the search path.
        """
        if self.environment is not None:
            env = dict(self.environment)
        else:
            env = load_build_env(self.config, build_dir)
        library_packages.prepend_run_dirs(
            self.config, env, library_packages.read_run_dirs(build_dir))
        return env


def current_workspace() -> Workspace:
    """Returns the workspace of the checkout `sd` runs in, with the real console and runners."""
    return Workspace(find_project_root(), load_config(), console,
                     Runner(console, PROFILE.program),
                     Runner(console, PROFILE.program, catch_interrupt=True))
