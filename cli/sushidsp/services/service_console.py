# service_console.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Names the lines a service prints through its console."""

from __future__ import annotations

from typing import Protocol

from sushicore.proc import ConsoleLike


class ServiceConsole(ConsoleLike, Protocol):
    """The console methods a service prints through, beyond what the runner uses."""

    def info(self, text: str) -> None:
        """Prints an information line."""

    def success(self, text: str) -> None:
        """Prints a success line."""

    def header(self, title: str) -> None:
        """Prints a section header."""
