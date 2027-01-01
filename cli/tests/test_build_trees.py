# test_build_trees.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""The build type a command acts on, the tree each type and sanitizer owns, and the memory gate."""

from __future__ import annotations

from dataclasses import replace
from pathlib import Path

import pytest
from typer.testing import CliRunner
from sushicore import build_admission
from sushicore.build_admission import BuildStoppedError
from sushicore.build_purpose import Purpose
from sushicore.errors import ConfigError

from sushidsp.cli import app
from sushidsp.services import build as build_svc
from sushidsp.services import build_type as build_type_svc
from sushidsp.services import run as run_svc
from sushidsp.services import testing as testing_svc
from sushidsp.services.build_trees import tree_name
from sushidsp.services.build_type import BuildType
from sushidsp.services.sanitizer import Sanitizer


def _configure_of(project) -> list[str]:
    """Returns the recorded cmake configure command."""
    return next(command for command in project.commands if "-S" in command)


def _define_values(command: list[str]) -> list[str]:
    """Returns the value of every `-D VALUE` pair of a recorded configure command."""
    return [command[index + 1] for index, word in enumerate(command) if word == "-D"]


@pytest.mark.small
@pytest.mark.parametrize(("requested", "default", "resolved"), [
    (None, None, BuildType.debug),
    (BuildType.release, None, BuildType.release),
    (None, build_type_svc.K_BENCHMARK_TYPE, BuildType.release),
    (BuildType.debug, build_type_svc.K_BENCHMARK_TYPE, BuildType.debug),
])
def test_a_command_builds_the_type_it_is_given_else_its_default(requested, default, resolved):
    """A command without a type builds Debug, a benchmark builds Release, and a given type wins."""
    if default is None:
        assert build_type_svc.resolve_build_type(requested) is resolved
    else:
        assert build_type_svc.resolve_build_type(requested, default) is resolved


@pytest.mark.small
@pytest.mark.parametrize(("build_type", "sanitizer", "purpose", "name"), [
    (BuildType.debug, None, Purpose.THIS_MACHINE, "clang-debug"),
    (BuildType.release, None, Purpose.THIS_MACHINE, "clang-release"),
    (BuildType.relwithdebinfo, None, Purpose.THIS_MACHINE, "clang-relwithdebinfo"),
    (BuildType.debug, Sanitizer.address, Purpose.THIS_MACHINE, "clang-debug-asan"),
    (BuildType.relwithdebinfo, Sanitizer.thread, Purpose.THIS_MACHINE, "clang-relwithdebinfo-tsan"),
    (BuildType.release, None, Purpose.ANY_MACHINE, "clang-release-any-machine"),
    (BuildType.debug, Sanitizer.address, Purpose.ANY_MACHINE, "clang-debug-asan-any-machine"),
])
def test_each_type_sanitizer_and_purpose_owns_one_tree(build_type, sanitizer, purpose, name):
    """The compiler and the three name one tree."""
    assert tree_name("clang", build_type, sanitizer, purpose).folder == name


@pytest.mark.medium
def test_a_tree_configured_under_its_former_name_is_used_on(project):
    """A tree of an earlier release keeps its objects: it is not made again under the new name."""
    former = project.root / "build" / "default-debug"
    former.mkdir(parents=True)
    (former / "CMakeCache.txt").write_text(
        "CMAKE_HOME_DIRECTORY:INTERNAL=x\nCMAKE_CXX_COMPILER:FILEPATH=/bin/clang++\n",
        encoding="utf-8")

    assert project.workspace.tree_path(BuildType.debug) == former


@pytest.mark.medium
def test_a_configure_of_another_type_into_a_tree_is_refused(project):
    project.build_dir.mkdir(parents=True)
    (project.build_dir / "CMakeCache.txt").write_text(
        "CMAKE_BUILD_TYPE:STRING=Release\n", encoding="utf-8")

    with pytest.raises(ConfigError, match="Release tree"):
        build_svc.build(None, workspace=project.workspace)

    assert project.commands == []


@pytest.mark.medium
def test_a_define_of_the_build_type_is_refused(project):
    with pytest.raises(ConfigError, match="CMAKE_BUILD_TYPE"):
        build_svc.build(None, defines=["CMAKE_BUILD_TYPE=Release"], workspace=project.workspace)

    assert project.commands == []


@pytest.mark.medium
@pytest.mark.parametrize(("asked", "setting", "name", "define"), [
    (None, "", "clang-release", "SUSHIDSP_DISTRIBUTION=OFF"),
    (Purpose.ANY_MACHINE, "", "clang-release-any-machine", "SUSHIDSP_DISTRIBUTION=ON"),
    (None, "any-machine", "clang-release-any-machine", "SUSHIDSP_DISTRIBUTION=ON"),
    (Purpose.THIS_MACHINE, "any-machine", "clang-release", "SUSHIDSP_DISTRIBUTION=OFF"),
])
def test_a_build_configures_the_tree_of_its_purpose(project, asked, setting, name, define):
    """The option outranks the setting, and the tree and the CMake variable follow both."""
    settings = replace(project.workspace.config, runs_on=setting)

    assert build_svc.build(BuildType.release, runs_on=asked,
                           workspace=replace(project.workspace, config=settings)) == 0

    configure = _configure_of(project)
    assert configure[configure.index("-B") + 1] == str(project.root / "build" / name)
    assert define in _define_values(configure)


@pytest.mark.medium
def test_the_distribution_switch_is_set_by_runs_on_alone(project):
    """-D SUSHIDSP_DISTRIBUTION=ON would turn the tree a person works in into one that ships."""
    with pytest.raises(ConfigError, match="--runs-on any-machine"):
        build_svc.build(None, defines=["SUSHIDSP_DISTRIBUTION=ON"], workspace=project.workspace)

    assert project.commands == []


@pytest.mark.medium
def test_a_tree_that_ships_under_another_name_is_refused(project):
    """A default tree configured to ship before the trees were split is not taken over."""
    cache = project.configure_tree() / "CMakeCache.txt"
    cache.write_text(cache.read_text(encoding="utf-8") + "SUSHIDSP_DISTRIBUTION:BOOL=ON\n",
                     encoding="utf-8")

    with pytest.raises(ConfigError, match="sd clean --type debug --yes"):
        build_svc.build(None, workspace=project.workspace)

    assert project.commands == []


@pytest.mark.medium
def test_a_run_names_the_build_that_makes_the_missing_tree(project):
    """The remedy names the purpose too, or it would build the wrong tree."""
    assert run_svc.run("sushidsp_tests", build_type=BuildType.release,
                       runs_on=Purpose.ANY_MACHINE, workspace=project.workspace) == 1

    (line,) = project.console.texts("error")
    assert "`sd build --type release --runs-on any-machine`" in line


@pytest.mark.medium
def test_a_stopped_gate_refuses_the_build_before_any_command(project):
    stop = build_admission.stop_file(project.build_dir)
    stop.parent.mkdir(parents=True)
    stop.write_text("", encoding="utf-8")

    with pytest.raises(BuildStoppedError):
        build_svc.build(None, workspace=project.workspace)

    assert project.commands == []


@pytest.mark.medium
def test_the_configure_carries_every_launcher_entry(project):
    assert build_svc.build(None, workspace=project.workspace) == 0

    configure = _configure_of(project)
    expected = build_admission.launcher_defines(project.build_dir, "")
    assert expected
    for entry in expected:
        assert configure[configure.index(entry) - 1] == "-D"


@pytest.mark.medium
def test_a_define_of_the_user_comes_after_the_gate_entries(project):
    assert build_svc.build(None, defines=["FOO=1"], workspace=project.workspace) == 0

    values = _define_values(_configure_of(project))
    assert values.index("FOO=1") > max(
        values.index(entry) for entry in build_admission.launcher_defines(project.build_dir, ""))


@pytest.mark.medium
@pytest.mark.parametrize(("jobs", "parallel"), [(None, "13"), (2, "2")])
def test_the_compile_takes_the_jobs_the_user_gave_else_the_hardware_threads(
        project, jobs, parallel):
    """The compile gets --parallel from -j, or from the hardware threads without it."""
    project.configure_tree()
    workspace = replace(project.workspace, threads=lambda: 13)

    assert build_svc.build(None, jobs=jobs, workspace=workspace) == 0

    compile_ = project.commands[-1]
    assert compile_[compile_.index("--parallel") + 1] == parallel


@pytest.mark.medium
def test_the_build_jobs_key_is_the_count_of_a_compile_and_the_most_of_a_test_run(project):
    """Check that the key the --jobs help names is read; free memory may lower a test run further."""
    project.configure_tree()
    settings = replace(project.workspace.config, build_jobs=5)

    assert testing_svc.test(None, workspace=replace(project.workspace, config=settings)) == 0

    compile_ = next(command for command in project.commands if "--build" in command)
    assert compile_[compile_.index("--parallel") + 1] == "5"
    assert any("default 5" in text for text in project.console.texts("info"))


@pytest.mark.medium
@pytest.mark.parametrize("report", [True, False])
def test_a_report_is_printed_and_saved_only_with_the_flag(project, report):
    """--report prints the report path and saves the file in the tree; without it nothing is."""
    project.configure_tree()

    assert build_svc.build(None, report=report, workspace=project.workspace) == 0

    lines = [text for text in project.console.texts("info") if text.startswith("Report: ")]
    assert len(lines) == int(report)
    assert all(Path(line.removeprefix("Report: ")).is_file() for line in lines)


def _clean(project, *arguments: str):
    """Runs `sd clean` with *arguments* on the workspace of *project*."""
    return CliRunner().invoke(app, ["clean", *arguments], obj=project.workspace)


@pytest.mark.medium
def test_clean_with_a_type_and_yes_removes_that_tree(project):
    """A clean of a type removes that tree and leaves the others."""
    debug = project.configure_tree("Debug")
    release = project.configure_tree("Release")

    assert _clean(project, "--type", "release", "--yes").exit_code == 0

    assert not release.exists() and debug.exists()


@pytest.mark.medium
def test_clean_with_a_sanitizer_and_yes_removes_its_tree(project):
    """A clean of a sanitizer removes its tree and leaves the default one."""
    debug = project.configure_tree("Debug")
    address = project.configure_tree("Debug", sanitizer="asan")

    assert _clean(project, "--sanitize", "address", "--yes").exit_code == 0

    assert not address.exists() and debug.exists()


@pytest.mark.medium
def test_clean_of_the_tree_that_ships_leaves_the_one_a_person_works_in(project):
    """--any-machine selects the trees built with --runs-on any-machine."""
    default = project.configure_tree("Release")
    ships = project.configure_tree("Release", features=("any-machine",))

    assert _clean(project, "--type", "release", "--any-machine", "--yes").exit_code == 0

    assert not ships.exists() and default.exists()


@pytest.mark.medium
def test_clean_without_yes_lists_the_trees_and_removes_none(project):
    """A clean with no --yes exits 2 and every tree stays."""
    debug = project.configure_tree("Debug")

    assert _clean(project).exit_code == 2

    assert debug.exists()


@pytest.mark.medium
def test_clean_all_removes_the_whole_build_folder(project):
    """Clean --all --yes removes build/ with every tree in it."""
    project.configure_tree("Debug")
    project.configure_tree("Release")

    assert _clean(project, "--all", "--yes").exit_code == 0

    assert not (project.root / "build").exists()
