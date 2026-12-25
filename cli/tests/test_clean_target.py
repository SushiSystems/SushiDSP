# test_clean_target.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests of `sd clean`: the tree it removes and the file that holds it."""

from __future__ import annotations

import os
import stat
from dataclasses import replace

import pytest
from typer.testing import CliRunner

from sushidsp.cli import app
from sushidsp.files_memory import MemoryFiles
from sushidsp.services.workspace import Workspace

pytestmark = pytest.mark.medium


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
