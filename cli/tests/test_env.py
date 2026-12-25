# test_env.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests the environment `sd` hands cmake, ctest and the bench."""

from __future__ import annotations

import os

import pytest

from sushidsp import env
from sushidsp.config import Config

pytestmark = pytest.mark.medium


def test_a_compiler_off_the_path_puts_its_folder_first(tmp_path):
    compiler = tmp_path / "bin" / "clang++"

    built = env.load_build_env(Config(cxx=str(compiler), platform="linux"), tmp_path / "build")

    assert built["PATH"].split(os.pathsep)[0] == str(compiler.parent)


def test_a_compiler_the_path_finds_leaves_the_path(tmp_path, monkeypatch):
    """/usr/bin came first again, and cmake was the older one that lies there."""
    compiler = tmp_path / "bin" / ("clang++.exe" if os.name == "nt" else "clang++")
    compiler.parent.mkdir()
    compiler.write_text("", encoding="utf-8")
    compiler.chmod(0o755)
    path = os.pathsep.join([str(tmp_path / "newer"), str(compiler.parent)])
    monkeypatch.setenv("PATH", path)

    built = env.load_build_env(Config(cxx=str(compiler), platform="linux"), tmp_path / "build")

    assert built["PATH"] == path
