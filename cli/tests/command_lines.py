# command_lines.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Reads what a recorded cmake command line says."""

from __future__ import annotations


def is_configure(command: list[str]) -> bool:
    """Tells whether a recorded command is a cmake configure."""
    return "-S" in command


def is_compile(command: list[str]) -> bool:
    """Tells whether a recorded command is a cmake build."""
    return "--build" in command
