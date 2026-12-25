# sanitizer.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Names the sanitizer builds `sd build --sanitize` accepts."""

from __future__ import annotations

import enum


class Sanitizer(str, enum.Enum):
    """Names the sanitizer builds `--sanitize` accepts; each is a SUSHIDSP_SANITIZE value."""

    address = "address"
    thread = "thread"


def sanitizer_defines(sanitizer: Sanitizer | None) -> list[str]:
    """Returns the cache variable that turns *sanitizer* on, or nothing."""
    return [f"SUSHIDSP_SANITIZE={sanitizer.value}"] if sanitizer is not None else []
