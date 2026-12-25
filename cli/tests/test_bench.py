# test_bench.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests of `sd bench`: the program it runs and the tree it reads."""

from __future__ import annotations

import pytest
from command_lines import is_compile

from sushidsp.services import bench as bench_svc

pytestmark = pytest.mark.medium


def test_bench_builds_and_runs_the_release_tree_by_default(project):
    """A timing is taken on what ships, so bench without --type is a release build."""
    exe = project.plant_executable("sushidsp_bench", "tests", build_type="Release")

    assert bench_svc.bench(None, workspace=project.workspace) == 0

    configure, compile_, launch = project.commands
    assert "-DCMAKE_BUILD_TYPE=Release" in configure and is_compile(compile_)
    assert launch == [str(exe)]
