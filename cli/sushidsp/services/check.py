# check.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Runs the shared checkers over the checkout."""

from __future__ import annotations

import sys

from .checkers import rules_of
from .workspace import Workspace, current_workspace

#: The arguments after the interpreter that run SushiCore's check command.
_CHECK_ALL = ("-m", "sushicore.tools", "check")


def check(report: bool = False, rule: str | None = None,
          workspace: Workspace | None = None) -> int:
    """Runs `python -m sushicore.tools check` over the checkout, the gate every commit passes.

    With *report* or *rule* the shared checkers run one by one through their modules instead,
    since SushiCore's check command takes neither option.

    Args:
        report: Makes each shared checker print issue counts and exit zero.
        rule: The one rule to run; only the shared checkers whose rule table names it run.
        workspace: The checkout to check; none checks the one `sd` runs in.

    Returns:
        The check command's exit code, the highest exit code among the checkers that ran, or 1
        when no shared checker names *rule*.
    """
    space = workspace or current_workspace()
    root = space.root
    if not report and rule is None:
        return space.runner.run([sys.executable, *_CHECK_ALL, str(root)], root)
    modules = [module for module in space.shared_checkers()
               if rule is None or rule in rules_of(space.processes, module)]
    if not modules:
        space.console.error(f"no shared checker has the rule {rule}")
        return 1
    arguments = (["--report"] if report else []) + (["--rule", rule] if rule else [])
    return max(space.runner.run([sys.executable, "-m", module, str(root), *arguments], root)
               for module in modules)
