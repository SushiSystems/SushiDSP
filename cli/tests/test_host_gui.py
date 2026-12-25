# test_host_gui.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests of `sd host`: the build it asks for and the program it launches."""

from __future__ import annotations

import pytest
from command_lines import is_compile

from sushidsp.services import host_gui as host_gui_svc
from sushidsp.services.build_type import BuildType

pytestmark = pytest.mark.medium


def test_host_builds_the_requested_type_then_launches_its_binary(project):
    """host builds the tree of the requested type before it starts that tree's host GUI."""
    exe = project.plant_host_gui(build_type="Release")

    assert host_gui_svc.host(BuildType.release, app_args=["--foo"],
                             workspace=project.workspace) == 0

    configure, compile_, launch = project.commands
    assert "-DCMAKE_BUILD_TYPE=Release" in configure and is_compile(compile_)
    assert launch == [str(exe), "--foo"]


def test_host_without_launch_builds_and_starts_nothing(project):
    """host with launch off compiles the tree and leaves the host GUI alone."""
    project.configure_tree("Debug")
    project.plant_host_gui()

    assert host_gui_svc.host(None, launch=False, workspace=project.workspace) == 0

    assert [is_compile(command) for command in project.commands] == [True]


def test_host_ignores_a_binary_from_another_configuration(project):
    """A single-config tree never launches a binary that sits in a per-configuration folder."""
    project.configure_tree("Debug")
    project.plant_host_gui("Release")

    assert host_gui_svc.host(None, workspace=project.workspace) == 1

    assert all(is_compile(command) for command in project.commands)
    (line,) = project.console.texts("error")
    assert "sushidsp_host_gui" in line
