# test_library_packages.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests that `sd` consumes SushiLog as a package and puts its run-time folders on the path."""

from __future__ import annotations

import os
from dataclasses import replace

import pytest
from sushicore.provision.sushi_packages import PackageError

from sushidsp.config import Config
from sushidsp.package_resolver_memory import MemoryPackages
from sushidsp.services import library_packages
from sushidsp.services import build as build_svc
from sushidsp.services import run as run_svc
from sushidsp.services.build_type import BuildType

@pytest.mark.medium
def test_the_build_asks_for_the_sushilog_closure_with_its_compiler_and_type(project):
    assert build_svc.build(BuildType.relwithdebinfo, workspace=project.workspace) == 0

    assert project.packages.asked == [{
        "root": project.root, "build_type": "relwithdebinfo", "options": {},
        "compiler": "clang++"}]


@pytest.mark.medium
def test_a_debug_build_asks_for_release_packages(project):
    assert build_svc.build(BuildType.debug, workspace=project.workspace) == 0

    assert [asked["build_type"] for asked in project.packages.asked] == ["release"]


@pytest.mark.medium
def test_the_packages_are_chosen_on_every_build_not_only_on_a_configure(project):
    project.configure_tree("Debug")

    assert build_svc.build(BuildType.debug, workspace=project.workspace) == 0

    assert len(project.packages.asked) == 1
    assert "-S" not in project.commands[0]


@pytest.mark.medium
def test_the_run_dirs_are_recorded_and_lead_the_search_path_of_a_run(project):
    project.plant_executable("sushidsp_host")
    assert build_svc.build(BuildType.debug, workspace=project.workspace) == 0

    assert library_packages.read_run_dirs(project.build_dir) == [project.packages.run_dir]
    assert run_svc.run(target="sushidsp_host", workspace=project.workspace) == 0

    path = project.runner.commands[-1].env["LD_LIBRARY_PATH"].split(os.pathsep)
    assert path[0] == project.packages.run_dir



def _cleans(project) -> int:
    """Returns how many clean targets the runner was asked to run."""
    return sum(1 for command in project.runner.commands if "clean" in command.argv)


@pytest.mark.medium
def test_a_moved_package_leaves_the_tree_uncleaned(project):
    project.configure_tree("Debug")
    assert build_svc.build(BuildType.debug, workspace=project.workspace) == 0
    first = _cleans(project)

    project.packages.package_digests["sushilog"] = "abd"
    assert build_svc.build(BuildType.debug, workspace=project.workspace) == 0

    assert _cleans(project) == first


@pytest.mark.medium
def test_the_same_packages_leave_the_built_objects_alone(project):
    project.configure_tree("Debug")
    assert build_svc.build(BuildType.debug, workspace=project.workspace) == 0
    first = _cleans(project)

    assert build_svc.build(BuildType.debug, workspace=project.workspace) == 0

    assert _cleans(project) == first

@pytest.mark.small
def test_the_windows_run_dirs_lead_path():
    env = {"PATH": "C:/old"}

    library_packages.prepend_run_dirs(Config(platform="windows"), env, ["C:/pkg/bin"])

    assert env["PATH"].startswith("C:/pkg/bin")


@pytest.mark.medium
def test_a_package_that_cannot_be_chosen_ends_the_build_in_one_error_line(project):
    """A resolver that refuses stops the build before any command and prints its message once."""
    class RefusingPackages(MemoryPackages):
        """Fails the way a library without a CLI and without a stored package fails."""

        def resolve(self, *arguments, **options):
            """Raises the error of a package that cannot be chosen."""
            raise PackageError("SushiLog has no cli and no stored package.")

    workspace = replace(project.workspace, packages=RefusingPackages())

    assert build_svc.build(BuildType.debug, workspace=workspace) == 1

    assert project.console.texts("error") == ["SushiLog has no cli and no stored package."]
    assert project.commands == []
