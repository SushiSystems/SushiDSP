# test_project.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""The command lines the project service hands cmake, ctest, the checkers and the host GUI.

Every test runs against the `project` fixture, which records argv and starts no process.
"""

from __future__ import annotations

import os
import stat
import sys
from dataclasses import replace
from pathlib import Path

import pytest
from sushicore.errors import ConfigError, ProjectRootNotFoundError
from sushicore.proc_memory import RecordingRunner
from typer.testing import CliRunner

from sushidsp.cli import app
from sushidsp.config import Config
from sushidsp.services import project as project_svc
from sushicore.testing import TestLabel
from sushicore.testing.session import K_UNJUDGED_TEXT
from sushidsp.files_memory import MemoryFiles
from sushidsp.processes_memory import MemoryProcesses
from sushidsp.services.project import BuildType, Sanitizer, Workspace


pytestmark = pytest.mark.medium


def _is_configure(command: list[str]) -> bool:
    """Tells whether a recorded command is a cmake configure."""
    return "-S" in command


def _is_compile(command: list[str]) -> bool:
    """Tells whether a recorded command is a cmake build."""
    return "--build" in command


def test_build_passes_a_define_to_an_already_configured_tree(project):
    """A -D on a configured tree reconfigures with the variable before compiling."""
    project.configure_tree("Debug")

    assert project_svc.build(None, defines=["FOO=1"], workspace=project.workspace) == 0

    configure, compile_ = project.commands
    assert _is_configure(configure) and _is_compile(compile_)
    assert configure[configure.index("FOO=1") - 1] == "-D"


def test_configure_hands_cmake_the_sushilog_package(project):
    """SushiLog reaches cmake as its package config folder, and no checkout directory does."""
    assert project_svc.build(BuildType.release, workspace=project.workspace) == 0

    configure = project.commands[0]
    assert f"-DSushiLog_DIR={project.packages.config_dir}" in configure
    assert not [item for item in configure if item.startswith("-DSUSHILOG_DIR")]


@pytest.mark.parametrize("command", [project_svc.configure, project_svc.build])
def test_a_command_stops_before_cmake_when_the_compiler_found_would_go_unused(project, command):
    """A tree Visual Studio had configured was built with MSVC in the compiler's place."""
    project.configure_tree("Debug")

    class NoNinja(Config):
        def resolved_ninja(self, host=None):
            return ""

    workspace = replace(project.workspace, config=NoNinja(platform="windows", cxx="/llvm/clang++"))

    with pytest.raises(ConfigError, match=r"build with MSVC, not with /llvm/clang\+\+ \[pinned"):
        command(None, workspace=workspace)

    assert project.commands == []


def test_build_leaves_a_configured_tree_alone_without_a_define(project):
    """A configured tree of the requested type is compiled without a configure."""
    project.configure_tree("Debug")

    assert project_svc.build(None, workspace=project.workspace) == 0

    assert [_is_compile(command) for command in project.commands] == [True]


def test_build_refuses_a_tree_of_another_generator_and_keeps_it(project):
    """A tree CMake cannot reuse stops the build, names `sd clean` and stays on disk."""
    tree = project.configure_tree("Debug")
    cache = tree / "CMakeCache.txt"
    cache.write_text(cache.read_text(encoding="utf-8").replace("=Ninja", "=Another Generator"),
                     encoding="utf-8")
    (tree / "object.o").write_text("", encoding="utf-8")

    with pytest.raises(ConfigError) as refused:
        project_svc.build(None, workspace=project.workspace)

    assert "`sd clean`" in str(refused.value)
    assert project.commands == []
    assert (tree / "object.o").is_file()


def test_build_configures_the_tree_of_another_type_and_leaves_the_first_alone(project):
    """Each type owns a tree: asking for release configures build/default-release."""
    debug = project.configure_tree("Debug")
    cache = (debug / "CMakeCache.txt").read_text(encoding="utf-8")

    assert project_svc.build(BuildType.release, workspace=project.workspace) == 0

    configure = project.commands[0]
    assert _is_configure(configure) and "-DCMAKE_BUILD_TYPE=Release" in configure
    assert configure[configure.index("-B") + 1] == str(project.tree_of("Release"))
    assert (debug / "CMakeCache.txt").read_text(encoding="utf-8") == cache


def test_test_passes_the_filter_as_a_ctest_name_regex(project):
    """--filter reaches ctest as -R, beside the size label and the configuration."""
    project.configure_tree("Debug")

    assert project_svc.test(None, (TestLabel.SMALL,), filter="Jmc80.*",
        workspace=project.workspace) == 0

    ctest = project.commands[-1]
    assert ctest[ctest.index("-R") + 1] == "Jmc80.*"
    assert ctest[ctest.index("-L") + 1] == "^(small)$"
    assert "--output-junit" in ctest
    assert ctest[ctest.index("-C") + 1] == "Debug"


def test_test_without_a_filter_or_a_size_runs_small_and_medium(project):
    """ctest gets no -R when --filter is absent and small and medium when no size is named."""
    project.configure_tree("Debug")

    assert project_svc.test(None, workspace=project.workspace) == 0

    ctest = project.commands[-1]
    assert "--test-dir" in ctest and "-R" not in ctest
    assert ctest[ctest.index("-L") + 1] == "^(small|medium)$"


def test_test_refuses_an_unfiltered_large_run(project):
    """A large run without --filter ends with code 2 and starts no ctest."""
    project.configure_tree("Debug")

    assert project_svc.test(None, (TestLabel.LARGE,), workspace=project.workspace) == 2

    assert not [command for command in project.commands if "--test-dir" in command]


def test_test_passes_jobs_to_ctest_as_parallel(project):
    """--jobs reaches ctest as --parallel."""
    project.configure_tree("Debug")

    assert project_svc.test(None, jobs=1, workspace=project.workspace) == 0

    ctest = project.commands[-1]
    assert ctest[ctest.index("--parallel") + 1] == "1"


def test_test_without_jobs_lets_sushicore_choose_at_least_one_parallel_test(project):
    """Without --jobs sushicore picks the count from the cores and the free memory, never zero."""
    project.configure_tree("Debug")

    assert project_svc.test(None, workspace=project.workspace) == 0

    ctest = project.commands[-1]
    assert int(ctest[ctest.index("--parallel") + 1]) >= 1


def test_a_sanitizer_reconfigures_with_its_cache_variable(project):
    """--sanitize reaches cmake as SUSHIDSP_SANITIZE before the tests run."""
    project.tree_of("Debug", "asan").mkdir(parents=True)

    assert project_svc.test(None, (TestLabel.SMALL,), sanitizer=Sanitizer.address,
        workspace=project.workspace) == 0

    configure = project.commands[0]
    assert _is_configure(configure)
    assert configure[configure.index("SUSHIDSP_SANITIZE=address") - 1] == "-D"
    assert configure[configure.index("-B") + 1] == str(project.tree_of("Debug", "asan"))


def test_a_sanitizer_run_tests_its_tree_and_judges_no_time_limit(project):
    """--sanitize hands the shared command its sanitizer, which runs ctest there and judges no limit."""
    project.configure_tree("Debug", "asan")

    assert project_svc.test(None, (TestLabel.SMALL,), sanitizer=Sanitizer.address,
        workspace=project.workspace) == 0

    ctest = project.commands[-1]
    assert ctest[ctest.index("--test-dir") + 1] == str(project.tree_of("Debug", "asan"))
    assert K_UNJUDGED_TEXT in project.console.texts("info")


def test_clean_removes_the_build_tree_with_its_read_only_files(project):
    """clean deletes build/, read-only files included, and starts no process."""
    project.configure_tree()
    locked = project.build_dir / "_deps" / "pack.idx"
    locked.parent.mkdir()
    locked.write_text("", encoding="utf-8")
    os.chmod(locked, stat.S_IREAD)

    assert CliRunner().invoke(app, ["clean", "--yes"], obj=project.workspace).exit_code == 0

    assert not project.build_dir.exists()
    assert project.commands == []


def test_clean_succeeds_when_there_is_no_build_tree(project):
    """clean on a checkout that was never built reports that and exits zero."""
    assert CliRunner().invoke(app, ["clean"], obj=project.workspace).exit_code == 0
    assert project.console.texts("error") == []


def _with_a_locked_tree(project) -> Workspace:
    """Returns the workspace of *project* whose files refuse to remove the default tree."""
    project.configure_tree()
    return replace(project.workspace, files=MemoryFiles(locked=frozenset({project.build_dir})))


def test_clean_reports_a_locked_tree_and_exits_one(project):
    """A file held open ends clean with exit code 1, and the message names the tree."""
    result = CliRunner().invoke(app, ["clean", "--yes"], obj=_with_a_locked_tree(project))

    assert result.exit_code == 1
    assert str(project.build_dir) in str(result.exception)


def test_host_builds_the_requested_type_then_launches_its_binary(project):
    """host builds the tree of the requested type before it starts that tree's host GUI."""
    exe = project.plant_host_gui(build_type="Release")

    assert project_svc.host(BuildType.release, app_args=["--foo"], workspace=project.workspace) == 0

    configure, compile_, launch = project.commands
    assert "-DCMAKE_BUILD_TYPE=Release" in configure and _is_compile(compile_)
    assert launch == [str(exe), "--foo"]


def test_host_without_launch_builds_and_starts_nothing(project):
    """host with launch off compiles the tree and leaves the host GUI alone."""
    project.configure_tree("Debug")
    project.plant_host_gui()

    assert project_svc.host(None, launch=False, workspace=project.workspace) == 0

    assert [_is_compile(command) for command in project.commands] == [True]


def test_host_ignores_a_binary_from_another_configuration(project):
    """A single-config tree never launches a binary that sits in a per-configuration folder."""
    project.configure_tree("Debug")
    project.plant_host_gui("Release")

    assert project_svc.host(None, workspace=project.workspace) == 1

    assert all(_is_compile(command) for command in project.commands)
    (line,) = project.console.texts("error")
    assert "sushidsp_host_gui" in line


def test_run_starts_the_executable_of_that_exact_name_without_building(project):
    """run prefers the exact name over a longer one that contains it."""
    project.configure_tree("Debug")
    project.plant_executable("sushidsp_tests_extra", "tests")
    exe = project.plant_executable("sushidsp_tests", "tests")

    assert project_svc.run("sushidsp_tests", workspace=project.workspace) == 0

    assert project.commands == [[str(exe)]]


def test_run_forwards_its_arguments_to_the_executable(project):
    """run starts the executable with the arguments it was given after the name."""
    project.configure_tree("Debug")
    exe = project.plant_executable("sushidsp_tests", "tests")

    assert project_svc.run("sushidsp_tests", app_args=["--gtest_shuffle"],
        workspace=project.workspace) == 0

    assert project.commands == [[str(exe), "--gtest_shuffle"]]


def test_run_falls_back_to_a_substring_of_the_name(project):
    """A target no executable is named after matches the first name that contains it."""
    project.configure_tree("Debug")
    exe = project.plant_executable("sushidsp_tests", "tests")

    assert project_svc.run("tests", workspace=project.workspace) == 0

    assert project.commands == [[str(exe)]]


def test_run_reports_a_target_the_tree_does_not_hold(project):
    """An unmatched target ends with one error line and starts nothing."""
    project.configure_tree("Debug")
    project.plant_executable("sushidsp_tests", "tests")

    assert project_svc.run("absent", workspace=project.workspace) == 1

    assert project.commands == []
    (line,) = project.console.texts("error")
    assert "absent" in line


def test_run_without_a_build_tree_points_at_sd_build(project):
    """run on a checkout that was never built names the command that builds it."""
    assert project_svc.run("sushidsp_tests", workspace=project.workspace) == 1

    assert project.commands == []
    (line,) = project.console.texts("error")
    assert "sd build --type debug" in line


def test_run_looks_in_the_tree_of_the_type_it_is_given(project):
    """run --type release starts the executable of build/default-release, not the debug one."""
    project.plant_executable("sushidsp_tests", "tests")
    exe = project.plant_executable("sushidsp_tests", "tests", build_type="Release")

    assert project_svc.run("sushidsp_tests", build_type=BuildType.release,
        workspace=project.workspace) == 0

    assert project.commands == [[str(exe)]]


def test_bench_builds_and_runs_the_release_tree_by_default(project):
    """A timing is taken on what ships, so bench without --type is a release build."""
    exe = project.plant_executable("sushidsp_bench", "tests", build_type="Release")

    assert project_svc.bench(None, workspace=project.workspace) == 0

    configure, compile_, launch = project.commands
    assert "-DCMAKE_BUILD_TYPE=Release" in configure and _is_compile(compile_)
    assert launch == [str(exe)]


def test_run_without_a_target_resolves_the_configured_target_bin(project):
    """With neither a target nor a pick, run starts what target_bin names."""
    project.configure_tree("Debug")
    exe = project.plant_host_gui()

    assert project_svc.run(workspace=project.workspace) == 0

    assert project.commands == [[str(exe)]]


def test_check_runs_the_package_check_command_over_the_checkout(project):
    """check alone starts `python -m sushicore.tools check <root>` once, in the checkout."""
    assert project_svc.check(workspace=project.workspace) == 0

    assert project.commands == [
        [sys.executable, "-m", "sushicore.tools", "check", str(project.root)]]


K_MODULES = (
    "sushicore.tools.documentation.check_docs_layout",
    "sushicore.tools.testing.check_test_mirror",
)


def _with_checkers(project, tables: dict[str, set[str]]) -> Workspace:
    """Returns the workspace with two shared checkers, each listing the rules *tables* gives it."""
    outputs = {(sys.executable, "-m", module, "--list-rules"):
               (0, " ".join(sorted(tables.get(module, set())))) for module in K_MODULES}
    return replace(project.workspace, processes=MemoryProcesses(outputs),
                   checkers=lambda: K_MODULES)


def test_check_report_runs_each_shared_checker_module_with_report(project):
    """--report starts every shared checker through its module and forwards the flag."""
    space = _with_checkers(project, {})

    assert project_svc.check(report=True, workspace=space) == 0

    assert project.commands == [
        [sys.executable, "-m", module, str(project.root), "--report"] for module in K_MODULES]


def test_check_sends_a_rule_to_the_checker_whose_table_names_it(project):
    """--rule reaches the shared checker that lists it and no other."""
    space = _with_checkers(
        project, {"sushicore.tools.testing.check_test_mirror": {"rule_untested_unit"}})

    assert project_svc.check(rule="rule_untested_unit", workspace=space) == 0

    assert project.commands == [
        [sys.executable, "-m", "sushicore.tools.testing.check_test_mirror", str(project.root),
         "--rule", "rule_untested_unit"]]


def test_check_fails_a_rule_no_checker_lists_and_runs_nothing(project):
    """A rule no shared checker has ends with code 1, one error line and no run."""
    space = _with_checkers(
        project, {"sushicore.tools.testing.check_test_mirror": {"rule_untested_unit"}})

    assert project_svc.check(rule="rule_nowhere", workspace=space) == 1

    assert project.commands == []
    assert project.console.texts("error") == ["no shared checker has the rule rule_nowhere"]


def test_rules_of_reads_the_rules_a_checker_module_lists():
    """_rules_of splits the output of `--list-rules` into names, and reads none from a failure."""
    module = "sushicore.tools.testing.check_x"
    listing = [sys.executable, "-m", module, "--list-rules"]
    processes = MemoryProcesses({tuple(listing): (0, "rule_a rule_b")})

    assert project_svc._rules_of(processes, module) == {"rule_a", "rule_b"}
    assert project_svc._rules_of(MemoryProcesses(), module) == frozenset()


def test_check_outside_a_checkout_fails_like_every_other_command(tmp_path, monkeypatch):
    """check has no fallback root: outside a checkout it ends with the shared message."""
    monkeypatch.chdir(tmp_path)

    with pytest.raises(ProjectRootNotFoundError, match="SushiDSP"):
        project_svc.check()


def test_docs_runs_doxygen_on_the_doxyfile_and_exits_with_its_code(project):
    """docs hands the Doxyfile of the checkout to the configured doxygen and returns its code."""
    doxyfile = project.root / ".config" / "doxygen" / "Doxyfile"
    doxyfile.parent.mkdir(parents=True)
    doxyfile.write_text("", encoding="utf-8")
    doxygen = project.root / "doxygen"
    doxygen.write_text("", encoding="utf-8")
    project.workspace.config.doxygen_exe = str(doxygen)
    project.runner.script(6)

    assert project_svc.docs(workspace=project.workspace) == 6
    assert project.commands == [[str(doxygen), ".config/doxygen/Doxyfile"]]


def test_docs_creates_the_parent_of_the_doxygen_output_folder_in_a_fresh_clone(project):
    """Doxygen creates api-site itself and not build/docs above it, which no clone has."""
    doxyfile = project.root / ".config" / "doxygen" / "Doxyfile"
    doxyfile.parent.mkdir(parents=True)
    doxyfile.write_text("", encoding="utf-8")
    doxygen = project.root / "doxygen"
    doxygen.write_text("", encoding="utf-8")
    project.workspace.config.doxygen_exe = str(doxygen)

    project_svc.docs(workspace=project.workspace)

    assert (project.root / "build" / "docs").is_dir()


class _FailingShardRunner(RecordingRunner):
    """A runner whose ctest leaves the files of a run in which one case of one shard failed."""

    def __init__(self, console, tree: Path, shard: str) -> None:
        """Keeps the tree the run writes its results into and the shard that fails."""
        super().__init__(console)
        self._tree = tree
        self._shard = shard

    def run_drained(self, cmd, cwd, env=None) -> int:
        """Records *cmd*; a ctest run writes its JUnit file and the shard's result file and fails."""
        code = super().run_drained(cmd, cwd, env)
        if "--output-junit" not in cmd:
            return code
        junit = Path(cmd[cmd.index("--output-junit") + 1])
        junit.parent.mkdir(parents=True, exist_ok=True)
        junit.write_text(
            f'<testsuite><testcase name="{self._shard}" status="fail"><failure/></testcase></testsuite>',
            encoding="utf-8")
        results = self._tree / "test_results" / "gtest"
        results.mkdir(parents=True, exist_ok=True)
        (results / f"{self._shard}.xml").write_text(
            '<testsuites><testsuite><testcase name="One" classname="Small_A"><failure/></testcase>'
            "</testsuite></testsuites>", encoding="utf-8")
        return 1


def test_a_failed_shard_reruns_by_gtest_filter_on_its_program_and_not_by_ctest_over_the_shard(project):
    """sd hands the shared command a run_program, so only the failing case of a failed shard reruns."""
    tree = project.configure_tree("Debug")
    shard = "sushidsp_tests.small_shard_0of1"
    program = project.plant_executable("sushidsp_tests", "tests")
    (tree / "CTestTestfile.cmake").write_text(
        f'add_test([=[{shard}]=] "{program.as_posix()}")\n', encoding="utf-8")
    runner = _FailingShardRunner(project.console, tree, shard)
    workspace = Workspace(project.root, project.workspace.config, project.console, runner, runner,
                          environment={}, packages=project.packages)

    assert project_svc.test(None, workspace=workspace) == 1

    commands = [list(command.argv) for command in runner.commands]
    reruns = [argv for argv in commands if argv[0] == str(program)]
    assert [argv[1] for argv in reruns] == ["--gtest_filter=Small_A.One"]
    assert len([argv for argv in commands if "--output-junit" in argv]) == 1
