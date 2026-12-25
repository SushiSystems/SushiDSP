# test_build.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests of `sd build`: the tree it takes, what it hands cmake and what it refuses."""

from __future__ import annotations

from dataclasses import replace

import pytest
from command_lines import is_compile, is_configure
from sushicore.errors import ConfigError

from sushidsp.config import Config
from sushidsp.services import build as build_svc, configure as configure_svc
from sushidsp.services.build_type import BuildType

pytestmark = pytest.mark.medium


def test_build_passes_a_define_to_an_already_configured_tree(project):
    """A -D on a configured tree reconfigures with the variable before compiling."""
    project.configure_tree("Debug")

    assert build_svc.build(None, defines=["FOO=1"], workspace=project.workspace) == 0

    configure, compile_ = project.commands
    assert is_configure(configure) and is_compile(compile_)
    assert configure[configure.index("FOO=1") - 1] == "-D"


def test_configure_hands_cmake_the_sushilog_package(project):
    """SushiLog reaches cmake as its package config folder, and no checkout directory does."""
    assert build_svc.build(BuildType.release, workspace=project.workspace) == 0

    configure = project.commands[0]
    assert f"-DSushiLog_DIR={project.packages.config_dir}" in configure
    assert not [item for item in configure if item.startswith("-DSUSHILOG_DIR")]


@pytest.mark.parametrize("command", [configure_svc.configure, build_svc.build])
def test_a_command_stops_before_cmake_when_the_compiler_found_would_go_unused(project, command):
    """A tree Visual Studio had configured was built with MSVC in the compiler's place."""
    project.configure_tree("Debug")

    class NoNinja(Config):
        def resolved_ninja(self, host=None):
            return ""

    workspace = replace(project.workspace, config=NoNinja(platform="windows", cxx="/llvm/clang++"))

    with pytest.raises(ConfigError, match=r"build with MSVC, not with /llvm/clang\+\+ \[pinned"):
        command(None, workspace=workspace)

    assert project.commands == []


def test_build_leaves_a_configured_tree_alone_without_a_define(project):
    """A configured tree of the requested type is compiled without a configure."""
    project.configure_tree("Debug")

    assert build_svc.build(None, workspace=project.workspace) == 0

    assert [is_compile(command) for command in project.commands] == [True]


def test_build_refuses_a_tree_of_another_generator_and_keeps_it(project):
    """A tree CMake cannot reuse stops the build, names `sd clean` and stays on disk."""
    tree = project.configure_tree("Debug")
    cache = tree / "CMakeCache.txt"
    cache.write_text(cache.read_text(encoding="utf-8").replace("=Ninja", "=Another Generator"),
                     encoding="utf-8")
    (tree / "object.o").write_text("", encoding="utf-8")

    with pytest.raises(ConfigError) as refused:
        build_svc.build(None, workspace=project.workspace)

    assert "`sd clean`" in str(refused.value)
    assert project.commands == []
    assert (tree / "object.o").is_file()


def test_build_configures_the_tree_of_another_type_and_leaves_the_first_alone(project):
    """Each type owns a tree: asking for release configures build/default-release."""
    debug = project.configure_tree("Debug")
    cache = (debug / "CMakeCache.txt").read_text(encoding="utf-8")

    assert build_svc.build(BuildType.release, workspace=project.workspace) == 0

    configure = project.commands[0]
    assert is_configure(configure) and "-DCMAKE_BUILD_TYPE=Release" in configure
    assert configure[configure.index("-B") + 1] == str(project.tree_of("Release"))
    assert (debug / "CMakeCache.txt").read_text(encoding="utf-8") == cache
