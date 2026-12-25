# test_check.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests of `sd check`: the checkers it runs and how their rules are read."""

from __future__ import annotations

import sys
from dataclasses import replace

import pytest
from sushicore.errors import ProjectRootNotFoundError

from sushidsp.processes_memory import MemoryProcesses
from sushidsp.services import check as check_svc, checkers as checkers_svc
from sushidsp.services.workspace import Workspace

pytestmark = pytest.mark.medium

K_MODULES = (
    "sushicore.tools.documentation.check_docs_layout",
    "sushicore.tools.testing.check_test_mirror",
)


def test_check_runs_the_package_check_command_over_the_checkout(project):
    """check alone starts `python -m sushicore.tools check <root>` once, in the checkout."""
    assert check_svc.check(workspace=project.workspace) == 0

    assert project.commands == [
        [sys.executable, "-m", "sushicore.tools", "check", str(project.root)]]


def _with_checkers(project, tables: dict[str, set[str]]) -> Workspace:
    """Returns the workspace with two shared checkers, each listing the rules *tables* gives it."""
    outputs = {(sys.executable, "-m", module, "--list-rules"):
               (0, " ".join(sorted(tables.get(module, set())))) for module in K_MODULES}
    return replace(project.workspace, processes=MemoryProcesses(outputs),
                   checkers=lambda: K_MODULES)


def test_check_report_runs_each_shared_checker_module_with_report(project):
    """--report starts every shared checker through its module and forwards the flag."""
    space = _with_checkers(project, {})

    assert check_svc.check(report=True, workspace=space) == 0

    assert project.commands == [
        [sys.executable, "-m", module, str(project.root), "--report"] for module in K_MODULES]


def test_check_sends_a_rule_to_the_checker_whose_table_names_it(project):
    """--rule reaches the shared checker that lists it and no other."""
    space = _with_checkers(
        project, {"sushicore.tools.testing.check_test_mirror": {"rule_untested_unit"}})

    assert check_svc.check(rule="rule_untested_unit", workspace=space) == 0

    assert project.commands == [
        [sys.executable, "-m", "sushicore.tools.testing.check_test_mirror", str(project.root),
         "--rule", "rule_untested_unit"]]


def test_check_fails_a_rule_no_checker_lists_and_runs_nothing(project):
    """A rule no shared checker has ends with code 1, one error line and no run."""
    space = _with_checkers(
        project, {"sushicore.tools.testing.check_test_mirror": {"rule_untested_unit"}})

    assert check_svc.check(rule="rule_nowhere", workspace=space) == 1

    assert project.commands == []
    assert project.console.texts("error") == ["no shared checker has the rule rule_nowhere"]


def test_rules_of_reads_the_rules_a_checker_module_lists():
    """_rules_of splits the output of `--list-rules` into names, and reads none from a failure."""
    module = "sushicore.tools.testing.check_x"
    listing = [sys.executable, "-m", module, "--list-rules"]
    processes = MemoryProcesses({tuple(listing): (0, "rule_a rule_b")})

    assert checkers_svc.rules_of(processes, module) == {"rule_a", "rule_b"}
    assert checkers_svc.rules_of(MemoryProcesses(), module) == frozenset()


def test_check_outside_a_checkout_fails_like_every_other_command(tmp_path, monkeypatch):
    """check has no fallback root: outside a checkout it ends with the shared message."""
    monkeypatch.chdir(tmp_path)

    with pytest.raises(ProjectRootNotFoundError, match="SushiDSP"):
        check_svc.check()
