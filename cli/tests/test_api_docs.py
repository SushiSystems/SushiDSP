# test_api_docs.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests of `sd docs`: the Doxyfile it reads and the folder it makes."""

from __future__ import annotations

import pytest

from sushidsp.services import api_docs as api_docs_svc

pytestmark = pytest.mark.medium


def test_docs_runs_doxygen_on_the_doxyfile_and_exits_with_its_code(project):
    """docs hands the Doxyfile of the checkout to the configured doxygen and returns its code."""
    doxyfile = project.root / ".config" / "doxygen" / "Doxyfile"
    doxyfile.parent.mkdir(parents=True)
    doxyfile.write_text("", encoding="utf-8")
    doxygen = project.root / "doxygen"
    doxygen.write_text("", encoding="utf-8")
    project.workspace.config.doxygen_exe = str(doxygen)
    project.runner.script(6)

    assert api_docs_svc.docs(workspace=project.workspace) == 6
    assert project.commands == [[str(doxygen), ".config/doxygen/Doxyfile"]]


def test_docs_creates_the_parent_of_the_doxygen_output_folder_in_a_fresh_clone(project):
    """Doxygen creates api-site itself and not build/docs above it, which no clone has."""
    doxyfile = project.root / ".config" / "doxygen" / "Doxyfile"
    doxyfile.parent.mkdir(parents=True)
    doxyfile.write_text("", encoding="utf-8")
    doxygen = project.root / "doxygen"
    doxygen.write_text("", encoding="utf-8")
    project.workspace.config.doxygen_exe = str(doxygen)

    api_docs_svc.docs(workspace=project.workspace)

    assert (project.root / "build" / "docs").is_dir()
