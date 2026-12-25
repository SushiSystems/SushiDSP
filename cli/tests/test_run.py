# test_run.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests of `sd run`: the program it finds and what it says when there is none."""

from __future__ import annotations

import pytest

from sushidsp.services import run as run_svc
from sushidsp.services.build_type import BuildType

pytestmark = pytest.mark.medium


def test_run_starts_the_executable_of_that_exact_name_without_building(project):
    """run prefers the exact name over a longer one that contains it."""
    project.configure_tree("Debug")
    project.plant_executable("sushidsp_tests_extra", "tests")
    exe = project.plant_executable("sushidsp_tests", "tests")

    assert run_svc.run("sushidsp_tests", workspace=project.workspace) == 0

    assert project.commands == [[str(exe)]]


def test_run_forwards_its_arguments_to_the_executable(project):
    """run starts the executable with the arguments it was given after the name."""
    project.configure_tree("Debug")
    exe = project.plant_executable("sushidsp_tests", "tests")

    assert run_svc.run("sushidsp_tests", app_args=["--gtest_shuffle"],
                       workspace=project.workspace) == 0

    assert project.commands == [[str(exe), "--gtest_shuffle"]]


def test_run_falls_back_to_a_substring_of_the_name(project):
    """A target no executable is named after matches the first name that contains it."""
    project.configure_tree("Debug")
    exe = project.plant_executable("sushidsp_tests", "tests")

    assert run_svc.run("tests", workspace=project.workspace) == 0

    assert project.commands == [[str(exe)]]


def test_run_reports_a_target_the_tree_does_not_hold(project):
    """An unmatched target ends with one error line and starts nothing."""
    project.configure_tree("Debug")
    project.plant_executable("sushidsp_tests", "tests")

    assert run_svc.run("absent", workspace=project.workspace) == 1

    assert project.commands == []
    (line,) = project.console.texts("error")
    assert "absent" in line


def test_run_without_a_build_tree_points_at_sd_build(project):
    """run on a checkout that was never built names the command that builds it."""
    assert run_svc.run("sushidsp_tests", workspace=project.workspace) == 1

    assert project.commands == []
    (line,) = project.console.texts("error")
    assert "sd build --type debug" in line


def test_run_looks_in_the_tree_of_the_type_it_is_given(project):
    """run --type release starts the executable of build/default-release, not the debug one."""
    project.plant_executable("sushidsp_tests", "tests")
    exe = project.plant_executable("sushidsp_tests", "tests", build_type="Release")

    assert run_svc.run("sushidsp_tests", build_type=BuildType.release,
                       workspace=project.workspace) == 0

    assert project.commands == [[str(exe)]]


def test_run_without_a_target_resolves_the_configured_target_bin(project):
    """With neither a target nor a pick, run starts what target_bin names."""
    project.configure_tree("Debug")
    exe = project.plant_host_gui()

    assert run_svc.run(workspace=project.workspace) == 0

    assert project.commands == [[str(exe)]]
