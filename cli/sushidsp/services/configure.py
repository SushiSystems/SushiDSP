# configure.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Configures a tree of SushiDSP against the packages it links."""

from __future__ import annotations

from collections.abc import Sequence
from pathlib import Path

from sushicore import build_admission
from sushicore.errors import ConfigError
from sushicore.provision.sushi_packages import PackageError, PackageSet
from sushicore.toolchain_args import c_compiler_for
from sushicore.tree_guard import refuse_unfit_tree

from ..config import Config
from . import library_packages
from .build_trees import tree_folder
from .build_type import K_CMAKE_BUILD_TYPE, BuildType, resolve_build_type
from .sanitizer import Sanitizer, sanitizer_defines
from .workspace import Workspace, current_workspace


def link_packages(space: Workspace, build_dir: Path,
                  build_type: BuildType) -> PackageSet | None:
    """Returns the library packages of this build and records their run-time folders.

    Returns:
        None, after one error line, when a package cannot be chosen or built.
    """
    cfg = space.config
    try:
        packages = library_packages.resolve(cfg, space.root, build_type.value, space.console.info,
                                            space.console.warn, space.packages)
    except PackageError as error:
        space.console.error(str(error))
        return None
    library_packages.record_run_dirs(build_dir, packages.run_dirs(cfg.platform))
    return packages


def refuse_a_wrong_start(space: Workspace, build_dir: Path, build_type: BuildType,
                         defines: Sequence[str] | None) -> None:
    """Raises when *build_dir* cannot become a *build_type* tree, or CMake ignores the compiler."""
    _refuse_an_unused_compiler(space.config)
    refuse_unfit_tree(space.driver, build_dir, build_type=K_CMAKE_BUILD_TYPE[build_type],
                       generator=space.config.generator_in_use(), source=space.root,
                       program="sd", defines=defines or ())


def _refuse_an_unused_compiler(cfg: Config) -> None:
    """Raises when CMake would build with another compiler than the one the search chose."""
    compiler = cfg.unused_compiler()
    if compiler:
        raise ConfigError(
            f"There is no ninja, so CMake would take Visual Studio and build with MSVC, not with "
            f"{compiler} [{cfg.compiler_source()}]. Put ninja on PATH, name it as `ninja_exe`, or "
            "pin a `generator`.")


def configure(build_type: BuildType | None, defines: Sequence[str] | None = None,
              packages: PackageSet | None = None, sanitizer: Sanitizer | None = None,
              workspace: Workspace | None = None) -> int:
    """Runs `cmake -S . -B build/<name>-<type>` with the detected compiler and generator.

    SushiLog is linked as a built package: its config folder reaches CMake as
    `-DSushiLog_DIR`, and no checkout directory does. Every compile and link of the tree
    goes through the memory gate, which the launcher entries below name.

    Args:
        defines: `VAR=VALUE` cache variables, passed after every flag this function sets.
        packages: The packages `build` already resolved; resolved here when None.
        sanitizer: Configures the tree that sanitizer owns.
        workspace: The checkout to configure; none configures the one `sd` runs in.

    Raises:
        sushicore.errors.ConfigError: The tree holds another build type, *defines* name one, or the
            compiler found needs a ninja that is not there.
        sushicore.build_admission.BuildStoppedError: The gate's stop file exists.
    """
    space = workspace or current_workspace()
    console = space.console
    build_type = resolve_build_type(build_type)
    root, cfg = space.root, space.config
    build_dir = tree_folder(root, build_type, sanitizer)
    refuse_a_wrong_start(space, build_dir, build_type, defines)
    build_dir.mkdir(parents=True, exist_ok=True)
    if packages is None:
        packages = link_packages(space, build_dir, build_type)
        if packages is None:
            return 1

    cmd = [
        space.driver.cmake(cfg), "-S", str(root), "-B", str(build_dir),
        f"-DCMAKE_BUILD_TYPE={K_CMAKE_BUILD_TYPE[build_type]}",
    ]
    generator = cfg.resolved_generator()
    if generator:
        cmd += ["-G", generator]
    if generator == "Ninja":
        cmd += [f"-DCMAKE_MAKE_PROGRAM={cfg.resolved_ninja()}"]
    compiler = cfg.resolved_compiler()
    if compiler:
        console.info(f"Compiler: {compiler}  [{cfg.compiler_source()}]")
        cmd += [f"-DCMAKE_CXX_COMPILER={compiler}",
                f"-DCMAKE_C_COMPILER={c_compiler_for(compiler)}"]
    else:
        console.info(f"Compiler: {cfg.compiler_source()}")
    cmd += library_packages.configure_arguments(cfg, root, packages)
    gate = build_admission.launcher_defines(
        build_dir, build_admission.compiler_cache(cfg.ccache_exe))
    for define in (*gate, *sanitizer_defines(sanitizer), *(defines or ())):
        cmd += ["-D", define]

    return space.driver.configure(cmd, cwd=root, env=space.build_env(build_dir))
