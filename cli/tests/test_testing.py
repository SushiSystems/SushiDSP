# test_testing.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests of `sd test`: what reaches ctest, and how a failed shard is run again."""

from __future__ import annotations

from pathlib import Path

import pytest
from command_lines import is_configure
from sushicore.proc_memory import RecordingRunner
from sushicore.testing import TestLabel
from sushicore.testing.session import K_UNJUDGED_TEXT

from sushidsp.services import testing as testing_svc
from sushidsp.services.sanitizer import Sanitizer
from sushidsp.services.workspace import Workspace

pytestmark = pytest.mark.medium


def test_test_passes_the_filter_as_a_ctest_name_regex(project):
    """--filter reaches ctest as -R, beside the size label and the configuration."""
    project.configure_tree("Debug")

    assert testing_svc.test(None, (TestLabel.SMALL,), filter="Jmc80.*",
                            workspace=project.workspace) == 0

    ctest = project.commands[-1]
    assert ctest[ctest.index("-R") + 1] == "Jmc80.*"
    assert ctest[ctest.index("-L") + 1] == "^(small)$"
    assert "--output-junit" in ctest
    assert ctest[ctest.index("-C") + 1] == "Debug"


def test_test_without_a_filter_or_a_size_runs_small_and_medium(project):
    """ctest gets no -R when --filter is absent and small and medium when no size is named."""
    project.configure_tree("Debug")

    assert testing_svc.test(None, workspace=project.workspace) == 0

    ctest = project.commands[-1]
    assert "--test-dir" in ctest and "-R" not in ctest
    assert ctest[ctest.index("-L") + 1] == "^(small|medium)$"


def test_test_refuses_an_unfiltered_large_run(project):
    """A large run without --filter ends with code 2 and starts no ctest."""
    project.configure_tree("Debug")

    assert testing_svc.test(None, (TestLabel.LARGE,), workspace=project.workspace) == 2

    assert not [command for command in project.commands if "--test-dir" in command]


def test_test_passes_jobs_to_ctest_as_parallel(project):
    """--jobs reaches ctest as --parallel."""
    project.configure_tree("Debug")

    assert testing_svc.test(None, jobs=1, workspace=project.workspace) == 0

    ctest = project.commands[-1]
    assert ctest[ctest.index("--parallel") + 1] == "1"


def test_test_without_jobs_lets_sushicore_choose_at_least_one_parallel_test(project):
    """Without --jobs sushicore picks the count from the cores and the free memory, never zero."""
    project.configure_tree("Debug")

    assert testing_svc.test(None, workspace=project.workspace) == 0

    ctest = project.commands[-1]
    assert int(ctest[ctest.index("--parallel") + 1]) >= 1


def test_a_sanitizer_reconfigures_with_its_cache_variable(project):
    """--sanitize reaches cmake as SUSHIDSP_SANITIZE before the tests run."""
    project.tree_of("Debug", "asan").mkdir(parents=True)

    assert testing_svc.test(None, (TestLabel.SMALL,), sanitizer=Sanitizer.address,
                            workspace=project.workspace) == 0

    configure = project.commands[0]
    assert is_configure(configure)
    assert configure[configure.index("SUSHIDSP_SANITIZE=address") - 1] == "-D"
    assert configure[configure.index("-B") + 1] == str(project.tree_of("Debug", "asan"))


def test_a_sanitizer_run_tests_its_tree_and_judges_no_time_limit(project):
    """--sanitize hands the shared command its sanitizer, which runs ctest there and judges no limit."""
    project.configure_tree("Debug", "asan")

    assert testing_svc.test(None, (TestLabel.SMALL,), sanitizer=Sanitizer.address,
                            workspace=project.workspace) == 0

    ctest = project.commands[-1]
    assert ctest[ctest.index("--test-dir") + 1] == str(project.tree_of("Debug", "asan"))
    assert K_UNJUDGED_TEXT in project.console.texts("info")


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

    assert testing_svc.test(None, workspace=workspace) == 1

    commands = [list(command.argv) for command in runner.commands]
    reruns = [argv for argv in commands if argv[0] == str(program)]
    assert [argv[1] for argv in reruns] == ["--gtest_filter=Small_A.One"]
    assert len([argv for argv in commands if "--output-junit" in argv]) == 1
