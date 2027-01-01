# config.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Loads the layered configuration of the SushiDSP CLI and finds the compiler it builds with.

The layer precedence and the compiler search order are in cli/README.md, "config.py".
"""

from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path

from sushicore.build_purpose import K_RUNS_ON_FIELD, K_RUNS_ON_VARIABLE
from sushicore.compiler_name import compiler_name
from sushicore.module_config import ModuleConfig
from sushicore.profile import ModuleProfile
from sushicore.provision.toolchains.building.llvm_bundle import bundle_compiler, bundle_root
from sushicore.provision.toolchains.toolchain_search import ToolchainSearch
from sushicore.stack_config import StackConfig

from .host import Host
from .host_system import SystemHost

#: How SushiDSP describes itself to the shared machinery.
PROFILE = ModuleProfile(
    name="SushiDSP",
    program="sd",
    env_prefix="SD",
    root_marker="CMakeLists.txt",
    default_target="sushidsp_host",
    # Every name here has a suffix in sushicore's table, so each one is a real SD_* variable.
    env_fields=("cxx", "generator", "cmake_exe", "ctest_exe", "ninja_exe",
                "vs_vcvars", "ccache_exe", "target_bin"),
    # Unprefixed: every CLI that ships something reads the same variable.
    extra_env_overrides={K_RUNS_ON_FIELD: K_RUNS_ON_VARIABLE},
)

# Layers the workspace-shared config.local.toml, which holds the intel/llvm root from the workspace.
_MODULE = ModuleConfig(PROFILE, use_workspace_config=True)

find_project_root = _MODULE.find_project_root
config_dir = _MODULE.config_dir
workspace_home = _MODULE.workspace_home


def system_host() -> Host:
    """Return the host of the machine `sd` runs on."""
    return SystemHost(workspace_home)

#: Maps each field to its SD_* variable; `sd config` reads the reverse map (cli/README.md).
_ENV_OVERRIDES = PROFILE.env_overrides()


@dataclass
class Config(StackConfig):
    """Resolved, platform-specific tool configuration for the SushiDSP build.

    Inherits every field (cmake/ninja paths, cxx, generator, vs_vcvars, ...) from
    :class:`StackConfig`, including the intel/llvm bundle root ``llvm_root``.
    """

    target_bin: str = "sushidsp_host"

    # What the commands build for; empty leaves it to each command. See cli/README.md.
    runs_on: str = ""

    # Left unset so CMake picks the platform default when no compiler is found; see cli/README.md.
    generator: str = ""

    def _bundle_search(self, host: Host) -> ToolchainSearch:
        """Return sushicore's toolchain search over the provision roots and the workspace of *host*."""
        home = host.workspace_home()
        roots = [*host.provision_roots(), *([home / "dependencies"] if home else [])]
        return ToolchainSearch(self, roots, is_file=host.is_file, which=host.which)

    def _bundle_origin(self, host: Host) -> str:
        """Return where the bundle of :meth:`bundled_clang` lies, or '' when there is none."""
        search = self._bundle_search(host)
        found = bundle_root(search)
        if found is None:
            return ""
        if found == search.configured(self.llvm_root):
            return "llvm_root (intel/llvm)"
        for root in host.provision_roots():
            if found.is_relative_to(root):
                return f"provision root {root} (intel/llvm)"
        return "SushiStack workspace (intel/llvm)"

    def bundled_clang(self, host: Host | None = None) -> str:
        """Return the bundled intel/llvm clang++ found on *host*, or '' when none is installed."""
        return bundle_compiler(self._bundle_search(host or system_host()))

    def resolved_compiler(self, root: Path | None = None, host: Host | None = None) -> str:
        """The C++ compiler to drive the build, or '' for CMake's platform default.

        @param root Unused; accepted so the shared `config` diagnostics, which
            call ``resolved_compiler(root)`` on every config that has one, work.
        @param host Where the search reads the machine; the system's when None.
        """
        host = host or system_host()
        if self.stack_cxx or self.cxx:
            return self.expand(self.stack_cxx or self.cxx)
        bundled = self.bundled_clang(host)
        if bundled:
            return bundled
        return host.which("clang++") or ""

    def compiler_source(self, host: Host | None = None) -> str:
        """Which step of the search produced resolved_compiler(), for diagnostics."""
        host = host or system_host()
        if self.stack_cxx:
            return "the build above (SUSHISTACK_CXX)"
        if self.cxx:
            return "pinned (cxx)"
        origin = self._bundle_origin(host)
        if origin:
            return origin
        if host.which("clang++"):
            return "PATH (clang++)"
        return "platform default (no clang++ found; `sd setup --toolchain intel-llvm` provisions one)"

    def resolved_ninja(self, host: Host | None = None) -> str:
        """The ninja binary to hand CMake, or '' when none is available."""
        if self.ninja_exe:
            return self.expand(self.ninja_exe)
        return (host or system_host()).which("ninja") or ""

    def resolved_generator(self, host: Host | None = None) -> str:
        """The CMake generator to pass: pinned, else Ninja with a found compiler, else none.

        :meth:`generator_in_use` says what CMake takes when none is passed.
        """
        if self.generator:
            return self.generator
        host = host or system_host()
        if self.resolved_compiler(host=host) and self.resolved_ninja(host):
            return "Ninja"
        return ""

    def generator_in_use(self, host: Host | None = None) -> str:
        """The generator of a new tree: the one passed, else that of `CMAKE_GENERATOR`, else ''.

        An empty answer is CMake's own default. It carries the compiler where it is Makefiles; on
        Windows it is Visual Studio, which :meth:`unused_compiler` accounts for.
        """
        host = host or system_host()
        return self.resolved_generator(host) or host.cmake_generator()

    def compiler_word(self, host: Host | None = None) -> str:
        """The word of the compiler in the name of a build tree, such as `clang` or `msvc`."""
        host = host or system_host()
        return compiler_name(self.resolved_compiler(host=host),
                             generator=self.generator_in_use(host), is_windows=self.is_windows)

    def unused_compiler(self, host: Host | None = None) -> str:
        """The compiler of the search when the generator in use ignores it, or ''.

        CMake's default on Windows is Visual Studio, which builds with MSVC whatever compiler
        it is given, so only a `cl` counts as used. A generator the user named, by a setting or
        `CMAKE_GENERATOR`, is not judged.
        """
        host = host or system_host()
        if not self.is_windows or self.generator_in_use(host):
            return ""
        compiler = self.resolved_compiler(host=host)
        return "" if Path(compiler).stem.lower() == "cl" else compiler

    def is_multi_config(self, host: Host | None = None) -> bool:
        """Whether the generator in use takes the configuration at build time (Visual Studio,
        Xcode, Ninja Multi-Config) rather than at configure time (Ninja, Makefiles)."""
        generator = self.generator_in_use(host)
        if not generator:
            return self.is_windows
        return generator.startswith(("Visual Studio", "Xcode")) or generator == "Ninja Multi-Config"


def load_config() -> Config:
    """Load and resolve the layered configuration for the current platform."""
    return _MODULE.load(Config)
