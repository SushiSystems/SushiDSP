# build_type.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Names the build types a command takes and the CMake type of each."""

from __future__ import annotations

import enum

from sushicore.build_tree import K_DEFAULT_BUILD_TYPE


class BuildType(str, enum.Enum):
    """Names the build types `--type` accepts."""

    debug = "debug"
    release = "release"
    relwithdebinfo = "relwithdebinfo"


K_CMAKE_BUILD_TYPE = {
     BuildType.debug: "Debug",
     BuildType.release: "Release",
     BuildType.relwithdebinfo: "RelWithDebInfo",
 }

#: The type a command builds when --type is absent.
K_DEFAULT_TYPE = BuildType(K_DEFAULT_BUILD_TYPE.lower())

#: The type the benchmark builds when --type is absent: a timing is taken on what ships.
K_BENCHMARK_TYPE = BuildType.release


def resolve_build_type(requested: BuildType | None,
                       default: BuildType = K_DEFAULT_TYPE) -> BuildType:
    """Settles which build type a command acts on: the requested one, else *default*."""
    return requested if requested is not None else default
