# project.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Drives SushiDSP's configure, build, test, clean, docs, check, host and run steps.

Holds the build policy: the cache variables, the tree each build type and sanitizer owns, the test
sizes and their CTest labels, the check command and the host GUI's place in the tree. cmake and ctest
run through ``sushicore.cmake_driver.CMakeDriver`` under the environment ``sushidsp.env``
assembles; every compile and link goes through sushicore's memory gate.
"""

from __future__ import annotations

import enum
import os
import stat
import sys
from collections.abc import Callable, Mapping, Sequence
from dataclasses import dataclass
from functools import cached_property
from pathlib import Path
from typing import Protocol

from sushicore import build_admission, build_report
from sushicore.aliases import AliasTable
from sushicore.build_tree import K_DEFAULT_BUILD_TYPE, tree_dir
from sushicore.cmake_driver import CleanTreeError, CMakeDriver
from sushicore.errors import ConfigError
from sushicore.example_catalog import ExampleCatalog
from sushicore.job_resolution import resolve_jobs
from sushicore.ninja_log import NinjaLogMark, mark_ninja_log
from sushicore.proc import CommandRunner, ConsoleLike, Runner
from sushicore.provision.sushi_packages import PackageError, PackageSet
from sushicore.testing import ModuleTests, SanitizedTests, TestLabel, run_tests, select_labels
from sushicore.testing.program_runner import ProgramRunner
from sushicore.toolchain_args import c_compiler_for
from sushicore.tree_guard import refuse_unfit_tree

from .. import console
from ..aliases import ALIASES
from ..config import Config, PROFILE, find_project_root, load_config
from ..env import load_build_env
from ..files import Files
from ..files_system import SystemFiles
from ..package_resolver import PackageResolver
from ..processes import Processes
from ..processes_system import SystemProcesses
from . import discovery, library_packages


class BuildType(str, enum.Enum):
    """Names the build types `--type` accepts."""

    debug = "debug"
    release = "release"
    relwithdebinfo = "relwithdebinfo"


class Sanitizer(str, enum.Enum):
    """Names the sanitizer builds `--sanitize` accepts; each is a SUSHIDSP_SANITIZE value."""

    address = "address"
    thread = "thread"


_BENCHMARK = "sushidsp_bench"


def sanitizer_defines(sanitizer: Sanitizer | None) -> list[str]:
    """Returns the cache variable that turns *sanitizer* on, or nothing."""
    return [f"SUSHIDSP_SANITIZE={sanitizer.value}"] if sanitizer is not None else []

_CMAKE_BUILD_TYPE = {
    BuildType.debug: "Debug",
    BuildType.release: "Release",
    BuildType.relwithdebinfo: "RelWithDebInfo",
}

#: The type a command builds when --type is absent.
K_DEFAULT_TYPE = BuildType(K_DEFAULT_BUILD_TYPE.lower())

#: The type the benchmark builds when --type is absent: a timing is taken on what ships.
K_BENCHMARK_TYPE = BuildType.release

#: The name of the tree each sanitizer owns; the plain tree is `default`.
_TREE_NAME = {None: "default", Sanitizer.address: "asan", Sanitizer.thread: "tsan"}

#: The arguments after the interpreter that run SushiCore's check command.
_CHECK_ALL = ("-m", "sushicore.tools", "check")

_HOST_GUI = "sushidsp_host_gui"
_HOST_GUI_FOLDERS = (Path("applications", "host_gui"), Path("bin"))

_DOXYGEN_HINT = (
    "  - Windows: winget install DimitriVanHeesch.Doxygen\n"
    "  - Linux:   apt-get install -y doxygen graphviz\n"
    "  - macOS:   brew install doxygen graphviz\n"
    "  - or set doxygen_exe in cli/config.local.toml to an existing doxygen binary.")


class ServiceConsole(ConsoleLike, Protocol):
    """The console methods the project service prints through, beyond what the runner uses."""

    def info(self, text: str) -> None:
        """Prints an information line."""

    def success(self, text: str) -> None:
        """Prints a success line."""

    def header(self, title: str) -> None:
        """Prints a section header."""


@dataclass(frozen=True)
class Workspace:
    """Holds what the project service acts on and acts through.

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
        processes: What runs a checker to read the rules it lists.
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
    packages: PackageResolver | None = None
    threads: Callable[[], int] | None = None
    checkers: Callable[[], Sequence[str]] | None = None

    def tree_path(self, build_type: "BuildType", sanitizer: "Sanitizer | None" = None) -> Path:
        """Returns the build tree the type and the sanitizer own, build/<name>-<type>."""
        return _build_dir(self.root, build_type, sanitizer)

    def shared_checkers(self) -> Sequence[str]:
        """Returns the module of each shared checker, in the order SushiCore's check runs them."""
        return (self.checkers or _package_checkers)()

    def hardware_threads(self) -> int:
        """Returns the threads a compile uses when neither the user nor the config gave a job count."""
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


def _build_dir(root: Path, build_type: BuildType, sanitizer: Sanitizer | None = None) -> Path:
    """Returns `build/<name>-<type>` of the checkout at *root*, the one tree of that pair."""
    return tree_dir(root, _TREE_NAME[sanitizer], _CMAKE_BUILD_TYPE[build_type])


def _link_packages(space: Workspace, build_dir: Path,
                   build_type: BuildType) -> PackageSet | None:
    """Returns the library packages of this build and records their run-time folders.

    Returns:
        None, after one error line, when a package cannot be chosen or built.
    """
    cfg = space.config
    try:
        packages = library_packages.resolve(cfg, space.root, build_type.value, space.console.info,
                                            space.console.warn, space.packages)
    except PackageError as error:
        space.console.error(str(error))
        return None
    library_packages.record_run_dirs(build_dir, packages.run_dirs(cfg.platform))
    return packages


def resolve_build_type(requested: BuildType | None,
                       default: BuildType = K_DEFAULT_TYPE) -> BuildType:
    """Settles which build type a command acts on: the requested one, else *default*."""
    return requested if requested is not None else default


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


def _needs_configure(space: Workspace, build_dir: Path) -> bool:
    """Tells whether the tree must be configured before it can be compiled.

    CMake's platform default, the generator left empty when no compiler is found, leaves no
    generator sentinel, so the driver cannot judge it and the cache file stands in.
    """
    generator = space.config.resolved_generator()
    if generator:
        return space.driver.needs_configure(build_dir, generator)
    return not (build_dir / "CMakeCache.txt").is_file()


def _refuse_a_wrong_start(space: Workspace, build_dir: Path, build_type: BuildType,
                          defines: Sequence[str] | None) -> None:
    """Raises when a configure of the checkout as *build_type* may not use *build_dir*, or its compiler."""
    _refuse_an_unused_compiler(space.config)
    refuse_unfit_tree(space.driver, build_dir, build_type=_CMAKE_BUILD_TYPE[build_type],
                      generator=space.config.generator_in_use(), source=space.root,
                      program="sd", defines=defines or ())


def _refuse_an_unused_compiler(cfg: Config) -> None:
    """Raises when CMake would build with another compiler than the one the search chose."""
    compiler = cfg.unused_compiler()
    if compiler:
        raise ConfigError(
            f"There is no ninja, so CMake would take Visual Studio and build with MSVC, not with "
            f"{compiler} [{cfg.compiler_source()}]. Put ninja on PATH, name it as `ninja_exe`, or "
            "pin a `generator`.")


def _print_report(console: ServiceConsole, build_dir: Path, mark: NinjaLogMark) -> None:
    """Prints the report of the build that ran after *mark* and saves it in the tree."""
    report = build_report.of_build(build_dir, mark, build_admission.state_dir(build_dir))
    for line in report.lines():
        console.info(line)
    console.info(f"Report: {report.write(build_dir)}")


def configure(build_type: BuildType | None, defines: Sequence[str] | None = None,
              packages: PackageSet | None = None, sanitizer: Sanitizer | None = None,
              workspace: Workspace | None = None) -> int:
    """Runs `cmake -S . -B build/<name>-<type>` with the detected compiler and generator.

    SushiLog is linked as a built package: its config folder reaches CMake as
    `-DSushiLog_DIR`, and no checkout directory does. Every compile and link of the tree
    goes through the memory gate, which the launcher entries below name.

    Args:
        defines: `VAR=VALUE` cache variables, passed after every flag this function sets.
        packages: The packages `build` already resolved; resolved here when None.
        sanitizer: Configures the tree that sanitizer owns.
        workspace: The checkout to configure; none configures the one `sd` runs in.

    Raises:
        sushicore.errors.ConfigError: The tree holds another build type, *defines* name one, or the
            compiler found needs a ninja that is not there.
        sushicore.build_admission.BuildStoppedError: The gate's stop file exists.
    """
    space = workspace or current_workspace()
    console = space.console
    build_type = resolve_build_type(build_type)
    root, cfg = space.root, space.config
    build_dir = _build_dir(root, build_type, sanitizer)
    _refuse_a_wrong_start(space, build_dir, build_type, defines)
    build_dir.mkdir(parents=True, exist_ok=True)
    if packages is None:
        packages = _link_packages(space, build_dir, build_type)
        if packages is None:
            return 1

    cmd = [
        space.driver.cmake(cfg), "-S", str(root), "-B", str(build_dir),
        f"-DCMAKE_BUILD_TYPE={_CMAKE_BUILD_TYPE[build_type]}",
    ]
    generator = cfg.resolved_generator()
    if generator:
        cmd += ["-G", generator]
    if generator == "Ninja":
        cmd += [f"-DCMAKE_MAKE_PROGRAM={cfg.resolved_ninja()}"]
    compiler = cfg.resolved_compiler()
    if compiler:
        console.info(f"Compiler: {compiler}  [{cfg.compiler_source()}]")
        cmd += [f"-DCMAKE_CXX_COMPILER={compiler}",
                f"-DCMAKE_C_COMPILER={c_compiler_for(compiler)}"]
    else:
        console.info(f"Compiler: {cfg.compiler_source()}")
    cmd += library_packages.configure_arguments(cfg, root, packages)
    gate = build_admission.launcher_defines(
        build_dir, build_admission.compiler_cache(cfg.ccache_exe))
    for define in (*gate, *sanitizer_defines(sanitizer), *(defines or ())):
        cmd += ["-D", define]

    return space.driver.configure(cmd, cwd=root, env=space.build_env(build_dir))


def build(build_type: BuildType | None,
          defines: Sequence[str] | None = None, sanitizer: Sanitizer | None = None,
          jobs: int | None = None, report: bool = False,
          workspace: Workspace | None = None) -> int:
    """Configures when the tree needs it or *defines* are given, then compiles every target.

    A tree configured with another generator, or for another source folder, is refused, because
    CMake cannot change either in place; nothing removes a tree but `sd clean`.

    Args:
        defines: `VAR=VALUE` cache variables; any of them reconfigures a configured tree.
        sanitizer: Builds the tree that sanitizer owns.
        jobs: Compile jobs; none takes the build_jobs key, else the hardware threads.
        report: Prints the edges this build compiled and saves the report in the tree.
        workspace: The checkout to build; none builds the one `sd` runs in.

    Raises:
        sushicore.errors.ConfigError: The tree holds another build type, *defines* name one, or the
            compiler found needs a ninja that is not there.
        sushicore.build_admission.BuildStoppedError: The gate's stop file exists.
    """
    space = workspace or current_workspace()
    console = space.console
    build_type = resolve_build_type(build_type)
    root, cfg = space.root, space.config
    build_dir = _build_dir(root, build_type, sanitizer)
    _refuse_a_wrong_start(space, build_dir, build_type, defines)

    # The packages are chosen on every build, so a changed library reaches the link and the path.
    packages = _link_packages(space, build_dir, build_type)
    if packages is None:
        return 1

    if defines or _needs_configure(space, build_dir):
        rc = configure(build_type, defines, packages, sanitizer, workspace=space)
        if rc != 0:
            return rc

    mark = mark_ninja_log(build_dir)
    rc = space.driver.compile(cfg, build_dir, cwd=root, env=space.build_env(build_dir),
                              config=_CMAKE_BUILD_TYPE[build_type],
                              jobs=resolve_jobs(jobs, cfg.build_jobs, space.hardware_threads))
    if report:
        _print_report(console, build_dir, mark)
    return rc


def test(build_type: BuildType | None, sizes: Sequence[TestLabel] = (),
         filter: str | None = None, sanitizer: Sanitizer | None = None,
         jobs: int | None = None, repeat: int = 0, every_size: bool = False,
         workspace: Workspace | None = None) -> int:
    """Builds when needed, then runs the tests *sizes* and *filter* select through the shared test command.

    Args:
        sizes: The sizes to run; none runs small and medium.
        filter: A ctest -R regex over the `Suite.Case` names the test build registers.
        sanitizer: Builds with this sanitizer first.
        jobs: Tests run at once; none takes the build_jobs key, else sushicore's default, and free
            memory may lower either.
        repeat: Reruns each test up to this many times, stopping at its first failure.
        every_size: Runs every size, the large tests included.
        workspace: The checkout to test; none tests the one `sd` runs in.
    """
    space = workspace or current_workspace()
    build_type = resolve_build_type(build_type)
    # The shared command builds a sanitizer's tree itself, and judges no time limit under it.
    if sanitizer is None:
        rc = build(build_type, workspace=space)
        if rc != 0:
            return rc

    root, cfg = space.root, space.config
    build_dir = _build_dir(root, build_type, sanitizer)
    env = space.build_env(build_dir)
    config = _CMAKE_BUILD_TYPE[build_type]
    module = ModuleTests(
        profile=PROFILE, project_root=lambda: root, console=lambda: space.console,
        build_tree=lambda: build_dir, run=space.runner.run,
        run_ctest=lambda directory, **options: space.driver.ctest_run(
            cfg, directory, env, config=config, **options),
        run_program=ProgramRunner(build_dir, space.runner.run, env),
        # The build above succeeded just now, so the tree is current whatever its generator.
        rebuilt=lambda directory: True,
        configured_jobs=lambda: cfg.build_jobs,
        sanitized=_sanitized_tests(space, build_type))
    return run_tests(module, select_labels(sizes, every_size=every_size), name_filter=filter,
                     repeat=repeat, jobs=jobs, every_size=every_size,
                     sanitizer=sanitizer.value if sanitizer else None)


def _sanitized_tests(space: Workspace, build_type: BuildType) -> SanitizedTests:
    """Returns the sanitizer trees of *build_type* the shared test command builds and tests."""
    return SanitizedTests(
        names=tuple(item.value for item in Sanitizer),
        build=lambda name: build(build_type, sanitizer=Sanitizer(name), workspace=space),
        tree=lambda name: _build_dir(space.root, build_type, Sanitizer(name)))


def bench(build_type: BuildType | None, groups: Sequence[str] = (),
          workspace: Workspace | None = None) -> int:
    """Builds when needed, then runs the benchmark program over the groups *groups* name.

    Args:
        groups: Substrings of the case groups to run; none runs every group.
        workspace: The checkout to benchmark; none uses the one `sd` runs in.

    Returns:
        The build's code when it fails, 1 when the tree holds no benchmark program, else the
        program's own code.
    """
    space = workspace or current_workspace()
    build_type = resolve_build_type(build_type, K_BENCHMARK_TYPE)
    rc = build(build_type, workspace=space)
    if rc != 0:
        return rc

    root = space.root
    build_dir = _build_dir(root, build_type)
    exe = discovery.resolve(build_dir, space.console, target=_BENCHMARK, sort=False, default=None)
    if exe is None:
        return 1
    space.console.header(f"Benchmark ({_CMAKE_BUILD_TYPE[build_type]})")
    return space.runner.run([str(exe), *groups], root, space.build_env(build_dir))

#: The tree name of each sanitizer value, ``None`` for the plain tree, as `sd clean` reads them.
K_CLEAN_TREE_NAMES = {None: _TREE_NAME[None],
                      **{sanitizer.value: name for sanitizer, name in _TREE_NAME.items()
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


def docs(workspace: Workspace | None = None) -> int:
    """Generates the API reference from the headers through .config/doxygen/Doxyfile.

    Args:
        workspace: The checkout to document; none documents the one `sd` runs in.
    """
    space = workspace or current_workspace()
    space.console.header("Doxygen Generation")
    root, cfg = space.root, space.config
    doxyfile = root / ".config" / "doxygen" / "Doxyfile"
    (root / "build" / "docs").mkdir(parents=True, exist_ok=True)
    return space.driver.doxygen(cfg, doxyfile, root,
                                env=space.build_env(_build_dir(root, K_DEFAULT_TYPE)),
                                install_hint=_DOXYGEN_HINT)


def check(report: bool = False, rule: str | None = None,
          workspace: Workspace | None = None) -> int:
    """Runs `python -m sushicore.tools check` over the checkout, the gate every commit passes.

    With *report* or *rule* the shared checkers run one by one through their modules instead,
    since SushiCore's check command takes neither option.

    Args:
        report: Makes each shared checker print issue counts and exit zero.
        rule: The one rule to run; only the shared checkers whose rule table names it run.
        workspace: The checkout to check; none checks the one `sd` runs in.

    Returns:
        The check command's exit code, the highest exit code among the checkers that ran, or 1
        when no shared checker names *rule*.
    """
    space = workspace or current_workspace()
    root = space.root
    if not report and rule is None:
        return space.runner.run([sys.executable, *_CHECK_ALL, str(root)], root)
    modules = [module for module in space.shared_checkers()
               if rule is None or rule in _rules_of(space.processes, module)]
    if not modules:
        space.console.error(f"no shared checker has the rule {rule}")
        return 1
    arguments = (["--report"] if report else []) + (["--rule", rule] if rule else [])
    return max(space.runner.run([sys.executable, "-m", module, str(root), *arguments], root)
               for module in modules)


def _package_checkers() -> tuple[str, ...]:
    """Returns the module of each checker ``sushicore.tools.check_all`` runs.

    The import reads the checkout's tools/settings.py, so it waits until a command needs it.
    """
    from sushicore.tools.check_all import K_CHECKERS, module_of
    return tuple(module_of(name) for name in K_CHECKERS)


def _rules_of(processes: Processes, module: str) -> frozenset[str]:
    """Returns the rule names the checker *module* prints for --list-rules."""
    code, output = processes.capture([sys.executable, "-m", module, "--list-rules"])
    return frozenset(output.split()) if code == 0 else frozenset()


def _locate_host_gui(cfg: Config, build_dir: Path, config: str) -> Path | None:
    """Returns the host GUI binary the tree holds for *config*, or None.

    A multi-config generator keeps each configuration in a folder of its own; a single-config
    tree holds one binary, of the type it was configured with.
    """
    name = f"{_HOST_GUI}.exe" if os.name == "nt" else _HOST_GUI
    suffix = Path(config) if cfg.is_multi_config() else Path()
    for folder in _HOST_GUI_FOLDERS:
        candidate = build_dir / folder / suffix / name
        if candidate.is_file():
            return candidate
    return None


def host(build_type: BuildType | None = None, launch: bool = True,
         app_args: Sequence[str] | None = None, workspace: Workspace | None = None) -> int:
    """Builds the requested type, then launches the standalone host GUI of that type.

    Args:
        launch: False stops after the build.
        app_args: Arguments handed to the host GUI unchanged.
        workspace: The checkout to build and launch from; none uses the one `sd` runs in.

    Returns:
        The build's code when it fails or *launch* is off, 1 when the tree holds no host GUI,
        130 after Ctrl+C, else the host GUI's own exit code.
    """
    space = workspace or current_workspace()
    console = space.console
    build_type = resolve_build_type(build_type)
    rc = build(build_type, workspace=space)
    if rc != 0 or not launch:
        return rc

    root, cfg = space.root, space.config
    build_dir = _build_dir(root, build_type)
    config = _CMAKE_BUILD_TYPE[build_type]

    exe = _locate_host_gui(cfg, build_dir, config)
    if exe is None:
        console.error(
            f"{_HOST_GUI} was not found under {build_dir} after a {config} build. "
            "It is built only when SUSHIDSP_BUILD_GUI is ON.")
        return 1

    console.header(f"Launching {exe.name} ({config})")
    return space.app_runner.run([str(exe), *(app_args or ())], root, space.build_env(build_dir))


def run(target: str | None = None, sort: bool = False,
        app_args: Sequence[str] | None = None, build_type: BuildType | None = None,
        workspace: Workspace | None = None, list_all: bool = False) -> int:
    """Runs an executable the tree of *build_type* already holds, without building first.

    Args:
        target: The executable's name, matched exactly and then as a substring; None runs
            the configured `target_bin`.
        sort: Prompts for one built example from a list and ignores *target*.
        list_all: Makes the prompt list every executable, not only the examples.
        app_args: Arguments handed to the executable unchanged.
        build_type: Whose tree to look in; none is the default type's.
        workspace: The checkout to run from; none uses the one `sd` runs in.

    Returns:
        1 when there is no build tree or no match, 130 after Ctrl+C, else the executable's code.
    """
    space = workspace or current_workspace()
    console = space.console
    root, cfg = space.root, space.config
    build_type = resolve_build_type(build_type)
    build_dir = _build_dir(root, build_type)
    if not build_dir.is_dir():
        console.error(
            f"{build_dir} does not exist. Run `sd build --type {build_type.value}` first.")
        return 1

    exe = discovery.resolve(build_dir, console, examples=ExampleCatalog.in_project(root),
                            target=target, sort=sort, default=cfg.target_bin, list_all=list_all)
    if exe is None:
        return 1

    console.info(f"Executing: {exe}")
    return space.app_runner.run([str(exe), *(app_args or ())], root, space.build_env(build_dir))
