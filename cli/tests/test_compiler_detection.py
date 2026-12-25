# test_compiler_detection.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Pins the compiler search order `sd` runs with no toolchain pinned, on an in-memory host.

    pinned cxx -> workspace intel/llvm bundle -> clang++ on PATH -> platform default
"""

from __future__ import annotations

from pathlib import Path

import pytest

from sushidsp.config import Config
from sushidsp.host_memory import MemoryHost

pytestmark = pytest.mark.small

K_ROOT = Path("/stack")
K_BUNDLE = K_ROOT / "dependencies" / "toolchains" / "llvm-sycl"
K_PATH_CLANG = {"clang++": "/usr/bin/clang++"}
K_BOTH_ON_PATH = {"clang++": "/usr/bin/clang++", "ninja": "/usr/bin/ninja"}


def _clang(folder: Path) -> Path:
    """Returns the clang++ a bundle in *folder* holds on this platform."""
    return folder / "bin" / ("clang++.exe" if Config().is_windows else "clang++")


def test_a_pinned_cxx_wins_over_every_other_step():
    host = MemoryHost(executables=K_PATH_CLANG, files=frozenset({_clang(K_BUNDLE)}),
                      workspace=K_ROOT)
    cfg = Config(cxx="/opt/mycc", llvm_root="/llvm")

    assert cfg.resolved_compiler(host=host) == "/opt/mycc"
    assert cfg.compiler_source(host).startswith("pinned")


def test_the_compiler_of_the_build_above_wins_over_the_pinned_one():
    """A package of SushiDSP is built with the compiler of what links it."""
    cfg = Config(cxx="/opt/mycc", stack_cxx="/stack/clang++")

    assert cfg.resolved_compiler(host=MemoryHost()) == "/stack/clang++"
    assert "SUSHISTACK_CXX" in cfg.compiler_source(MemoryHost())


def test_the_bundle_llvm_root_names_is_the_compiler():
    exe = _clang(Path("/llvm"))
    cfg = Config(llvm_root="/llvm")

    assert cfg.resolved_compiler(host=MemoryHost(files=frozenset({exe}))) == str(exe)
    assert "intel/llvm" in cfg.compiler_source(MemoryHost(files=frozenset({exe})))


def test_the_bundle_of_the_workspace_is_probed_without_llvm_root():
    exe = _clang(K_BUNDLE)
    host = MemoryHost(files=frozenset({exe}), workspace=K_ROOT)

    assert Config().resolved_compiler(host=host) == str(exe)


def test_the_bundle_of_a_provision_root_wins_over_the_workspace_one():
    home = Path("/home")
    exe = _clang(home / "toolchains" / "llvm-sycl")
    host = MemoryHost(files=frozenset({exe, _clang(K_BUNDLE)}), roots=(home,),
                      workspace=K_ROOT)
    cfg = Config()

    assert cfg.bundled_clang(host) == str(exe)
    assert cfg.compiler_source(host).startswith("provision root")


def test_the_clang_on_path_comes_after_the_bundle():
    cfg = Config()
    host = MemoryHost(executables=K_PATH_CLANG)

    assert cfg.resolved_compiler(host=host) == "/usr/bin/clang++"
    assert cfg.compiler_source(host).startswith("PATH")


def test_nothing_found_means_platform_default():
    cfg = Config()
    host = MemoryHost()

    assert cfg.resolved_compiler(host=host) == ""
    assert cfg.compiler_source(host).startswith("platform default")
    assert cfg.resolved_generator(host) == ""


@pytest.mark.parametrize(("executables", "generator"), [
    (K_BOTH_ON_PATH, "Ninja"),
    (K_PATH_CLANG, ""),
])
def test_a_found_compiler_takes_ninja_only_when_ninja_is_available(executables, generator):
    assert Config().resolved_generator(MemoryHost(executables=executables)) == generator


@pytest.mark.parametrize(("platform", "executables", "unused"), [
    ("windows", K_PATH_CLANG, "/usr/bin/clang++"),
    ("windows", K_BOTH_ON_PATH, ""),
    ("windows", {}, ""),
    ("windows", {"clang++": "C:/VC/bin/cl.exe"}, ""),
    ("linux", K_PATH_CLANG, ""),
])
def test_a_found_compiler_is_unused_only_when_windows_has_no_ninja(platform, executables, unused):
    """Visual Studio, CMake's default there, built with MSVC while `sd` printed the clang++."""
    assert Config(platform=platform).unused_compiler(MemoryHost(executables=executables)) == unused


@pytest.mark.parametrize(("pinned", "of_the_environment"), [
    ("Visual Studio 17 2022", ""),
    ("", "NMake Makefiles"),
])
def test_a_generator_the_user_names_uses_the_compiler_it_wants(pinned, of_the_environment):
    host = MemoryHost(executables=K_PATH_CLANG, generator=of_the_environment)
    cfg = Config(platform="windows", generator=pinned)

    assert cfg.unused_compiler(host) == ""
    assert cfg.resolved_generator(host) == pinned
    assert cfg.generator_in_use(host) == (pinned or of_the_environment)


@pytest.mark.parametrize(("platform", "of_the_environment", "multi_config"), [
    ("windows", "", True),
    ("windows", "NMake Makefiles", False),
    ("windows", "Ninja Multi-Config", True),
    ("linux", "", False),
    ("linux", "Ninja Multi-Config", True),
])
def test_the_folder_of_a_program_follows_the_generator_of_the_environment(
        platform, of_the_environment, multi_config):
    host = MemoryHost(generator=of_the_environment)

    assert Config(platform=platform).is_multi_config(host) == multi_config


def test_a_pinned_generator_is_never_overridden():
    host = MemoryHost(executables=K_BOTH_ON_PATH)

    assert Config(generator="Unix Makefiles").resolved_generator(host) == "Unix Makefiles"
