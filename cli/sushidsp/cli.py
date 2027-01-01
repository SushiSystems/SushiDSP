# cli.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares the commands of `sd`, the SushiDSP developer CLI.

A thin Typer layer: each command parses its arguments and delegates to ``sushidsp.services``,
handing it the context object as its workspace; `sd` leaves it unset, so the services work on
the checkout it runs in. The root options, `config`, `env`, the `docs` group, the provision
commands and the entry point come from sushicore.
"""

from __future__ import annotations

from collections.abc import Callable, Sequence
from dataclasses import replace
from pathlib import Path
from typing import Any, NoReturn, Optional, Protocol

import typer
from sushicore.build_purpose import Purpose, runs_on_option
from sushicore.clean_command import register_clean_command
from sushicore.command_surface import K_KEEP_GOING_HELP, register_records_commands
from sushicore.diag_commands import register_diagnostic_commands
from sushicore.docs_bundle import ApiSource, register_docs_commands
from sushicore.entry import run as run_app
from sushicore.provision.commands import ModuleProvision, register_provision_commands
from sushicore.provision.machine_actions import MachineActions
from sushicore.provision.ship_command import register_ship_command
from sushicore.root_options import register_root_options
from sushicore.testing import (TestLabel, all_option, filter_option, jobs_option, label_option,
                               repeat_option)
from sushicore.typer_help import help_group

from . import console
from .aliases import ALIASES
from .config import PROFILE, find_project_root, load_config
from .services import diag as diag_svc
from .services import api_docs as api_docs_svc
from .services import bench as bench_svc
from .services import build as build_svc
from .services import check as check_svc
from .services import clean_target as clean_target_svc
from .services import configure as configure_svc
from .services import gear as gear_svc
from .services import host_gui as host_gui_svc
from .services import run as run_svc
from .services import testing as testing_svc
from .services.build_trees import K_PURPOSE_SWITCH, K_TREE_CATALOG
from .services.build_type import BuildType
from .services.sanitizer import Sanitizer

K_PROGRAM = "sd"
K_DISTRIBUTION = "sushidsp-cli"

K_BUILD = "Build"
K_APPLICATION = "Application"
K_ENVIRONMENT = "Environment"

K_TYPE_HELP = ("Build type: debug | release | relwithdebinfo. Each type has its own tree, "
               "build/<compiler>-<type>. Default: debug.")
K_BENCH_TYPE_HELP = ("Build type: debug | release | relwithdebinfo. Default: release, the type "
                     "a timing is taken on.")
K_DEFINE_HELP = ("Pass a CMake cache variable to configure; on a configured tree it "
                 "reconfigures. Repeatable.")

K_API_XML = "build/docs/api-site/xml"

K_FORWARDING = {"allow_extra_args": True, "ignore_unknown_options": True}
K_BARE_RUN = "sd run"

def _type_option(description: str = K_TYPE_HELP) -> Any:
    """Returns the default of a `--type/-t` parameter."""
    return typer.Option(None, "--type", "-t", case_sensitive=False,
                        help=description)


def _define_option() -> Any:
    """Returns the default of a `--define/-D` parameter."""
    return typer.Option(None, "--define", "-D", metavar="VAR=VALUE", help=K_DEFINE_HELP)


def _sanitize_option() -> Any:
    """Returns the default of a `--sanitize` parameter."""
    return typer.Option(None, "--sanitize", case_sensitive=False,
                        help="Sanitizer, in a tree of its own: address (ASan and UBSan, "
                             "build/<compiler>-<type>-asan) | thread (TSan, "
                             "build/<compiler>-<type>-tsan).")


def configure(
    ctx: typer.Context,
    type: Optional[BuildType] = _type_option(),
    define: Optional[list[str]] = _define_option(),
    sanitize: Optional[Sanitizer] = _sanitize_option(),
    runs_on: Optional[Purpose] = runs_on_option("configure"),
) -> None:
    """Run cmake's configure step against the tree of the type, Debug by default."""
    raise typer.Exit(configure_svc.configure(type, define, sanitizer=sanitize,
                                             workspace=ctx.obj, runs_on=runs_on))


def build(
    ctx: typer.Context,
    type: Optional[BuildType] = _type_option(),
    define: Optional[list[str]] = _define_option(),
    sanitize: Optional[Sanitizer] = _sanitize_option(),
    runs_on: Optional[Purpose] = runs_on_option("build"),
    jobs: Optional[int] = typer.Option(
        None, "--jobs", "-j", min=1,
        help="Compile jobs. Default: the build_jobs config key, else the hardware threads "
             "(CMAKE_BUILD_PARALLEL_LEVEL when it is set)."),
    keep_going: bool = typer.Option(False, "--keep-going", help=K_KEEP_GOING_HELP),
    report: bool = typer.Option(
        False, "--report", help="Print the edges this build compiled by kind, with their time "
                                "and peak memory, and save the report in the tree."),
) -> None:
    """Configure if needed, then build every CMake target behind the memory gate.

    A cache variable set with -D stays in the build tree, so a later run without the
    flag keeps it; pass VAR= to clear one, or remove the tree with `sd clean --yes` to start over.
    """
    raise typer.Exit(build_svc.build(type, defines=define, sanitizer=sanitize,
                                     jobs=jobs, keep_going=keep_going, report=report,
                                     workspace=ctx.obj, runs_on=runs_on))


def test(
    ctx: typer.Context,
    type: Optional[BuildType] = _type_option(),
    label: Optional[list[TestLabel]] = label_option(),
    filter: Optional[str] = filter_option(),
    repeat: int = repeat_option(),
    jobs: Optional[int] = jobs_option(),
    all_sizes: bool = all_option(),
    sanitize: Optional[Sanitizer] = _sanitize_option(),
    runs_on: Optional[Purpose] = runs_on_option("test"),
) -> None:
    """Build if needed, then run the tests of the sizes and the filter, then print the budget line."""
    raise typer.Exit(testing_svc.test(type, label or (), filter=filter,
                                      sanitizer=sanitize, jobs=jobs, repeat=repeat,
                                      every_size=all_sizes, workspace=ctx.obj, runs_on=runs_on))


def bench(
    ctx: typer.Context,
    group: Optional[list[str]] = typer.Argument(
        None, help="Substrings of the case groups to run. Default: every group."),
    type: Optional[BuildType] = _type_option(K_BENCH_TYPE_HELP),
    runs_on: Optional[Purpose] = runs_on_option("bench"),
) -> None:
    """Build if needed, then run the benchmark program and print its table."""
    raise typer.Exit(bench_svc.bench(type, group or (), workspace=ctx.obj, runs_on=runs_on))


def run(
    ctx: typer.Context,
    target: Optional[str] = typer.Argument(
        None, help="Executable name to run (exact, then substring match)."),
    pick: bool = typer.Option(
        False, "--pick", help="Interactively pick an example."),
    sort: bool = typer.Option(
        False, "--sort", hidden=True, callback=ALIASES.flag_announcer("sd run --sort"),
        help="The old spelling of --pick."),
    list_all: bool = typer.Option(
        False, "--all", help="With --pick, also list the test and benchmark programs."),
    type: Optional[BuildType] = _type_option(
        "Whose tree to run from: debug | release | relwithdebinfo. Default: debug."),
    runs_on: Optional[Purpose] = runs_on_option("run"),
) -> None:
    """Run a built executable. Args after `--` are forwarded to it."""
    picking = pick or sort
    forwarded_only = target is not None and target.startswith("-")
    if forwarded_only or (target is None and not picking):
        table = ALIASES if ctx.obj is None else ctx.obj.aliases
        table.announce(table.alias_for(K_BARE_RUN))
        app_args = [target, *ctx.args] if forwarded_only else None
        raise typer.Exit(host_gui_svc.host(type, app_args=app_args, workspace=ctx.obj,
                                           runs_on=runs_on))
    raise typer.Exit(run_svc.run(target=target, sort=picking, app_args=list(ctx.args),
                                 build_type=type, workspace=ctx.obj, list_all=list_all,
                                 runs_on=runs_on))


def _api_source() -> ApiSource:
    """Returns how `sd` builds the API reference and where Doxygen leaves its XML."""
    return ApiSource(build=api_docs_svc.docs, xml_dir=find_project_root() / K_API_XML)


def _docs_alias(ctx: typer.Context) -> None:
    """Builds the API reference; the callback behind the old spelling `sd doxygen`."""
    raise typer.Exit(api_docs_svc.docs(workspace=ctx.obj))


def check(
    ctx: typer.Context,
    report: bool = typer.Option(
        False, "--report", "-r", help="Report issue counts without failing."),
    rule: Optional[str] = typer.Option(None, "--rule", help="Run only the specified rule."),
) -> None:
    """Run every checker and the checker tests through `python -m sushicore.tools check`."""
    raise typer.Exit(check_svc.check(report=report, rule=rule, workspace=ctx.obj))


def host(
    ctx: typer.Context,
    type: Optional[BuildType] = _type_option(),
    no_run: bool = typer.Option(
        False, "--no-run", help="Build the host GUI but do not launch it."),
    runs_on: Optional[Purpose] = runs_on_option("host"),
) -> None:
    """Build if needed, then launch the standalone host GUI. Args after `--` reach it."""
    raise typer.Exit(host_gui_svc.host(type, launch=not no_run, app_args=list(ctx.args),
                                       workspace=ctx.obj, runs_on=runs_on))


def gear_new(
    ctx: typer.Context,
    source: Path = typer.Argument(..., metavar="FILE.cpp", help="The C++ file to write."),
) -> None:
    """Write a small working program to start from."""
    raise typer.Exit(gear_svc.new(source.resolve(), workspace=ctx.obj))


def gear_build(
    ctx: typer.Context,
    source: Path = typer.Argument(..., metavar="FILE.cpp", help="The program's C++ file."),
    output: Optional[Path] = typer.Option(
        None, "--output", "-o", help="The module to write. Default: FILE.wasm beside the source."),
) -> None:
    """Compile a program into the module the editor loads into a piece of gear."""
    raise typer.Exit(gear_svc.build(source.resolve(), output.resolve() if output else None,
                                    workspace=ctx.obj))


def _register_gear(app: typer.Typer, group: type[Any]) -> None:
    """Adds the commands for the code people put into their gear."""
    gear = typer.Typer(name="gear", cls=group, no_args_is_help=True,
                       help="Write and compile code that goes inside an amplifier or a pedal.")
    gear.command("new", epilog="sd gear new my_preamp.cpp")(gear_new)
    gear.command(
        "build",
        epilog="sd gear build my_preamp.cpp\n"
               "sd gear build my_preamp.cpp -o modules/my_preamp.wasm",
    )(gear_build)
    app.add_typer(gear, name="gear", rich_help_panel=K_APPLICATION)


def module_provision(actions: MachineActions | None = None) -> ModuleProvision:
    """Returns what `sd` hands the shared provision commands.

    Args:
        actions: The calls the setup steps make that reach the machine; none makes the real ones.
    """
    return ModuleProvision(
        profile=PROFILE,
        project_root=find_project_root,
        load_config=load_config,
        console=lambda: console,
        panel=K_ENVIRONMENT,
        actions=actions,
        purpose_switch=K_PURPOSE_SWITCH,
    )


def make_app(console_provider: Callable[[], Any] = console.current) -> typer.Typer:
    """Builds the Typer application of `sd` with its help group drawn on a console.

    Args:
        console_provider: Returns the console a help page is drawn on; the module console, built on
            first use, when none is given.

    Returns:
        The application with every command registered.
    """
    group = help_group(console_provider)
    app = typer.Typer(
        name=K_PROGRAM,
        cls=group,
        help="SushiDSP developer CLI — configure, build, and test SushiDSP.",
        no_args_is_help=True,
        add_completion=False,
        rich_markup_mode="rich",
    )
    app.command(
        "configure",
        rich_help_panel=K_BUILD,
        epilog="sd configure\n"
               "sd configure --type release\n"
               "sd configure -D FOO=1  # Pass a CMake cache variable",
    )(configure)
    app.command(
        "build",
        rich_help_panel=K_BUILD,
        epilog="sd build\n"
               "sd build --type release\n"
               "sd build -D FOO=1  # Reconfigure with a CMake cache variable, then build\n"
               "sd build --sanitize address  # ASan and UBSan, in a tree of its own; thread for TSan\n"
               "sd build --report  # Print the build's edges by kind and save the report\n"
               "sd build --type release --runs-on any-machine  # The tree `sd ship` archives",
    )(build)
    app.command(
        "test",
        rich_help_panel=K_BUILD,
        epilog="sd test  # Small and medium\n"
               "sd test --all  # Every size, the large tests included\n"
               "sd test --label small --label medium  # What a pull request runs\n"
               "sd test --filter 'Jmc80.*'  # Match Suite.Case test names\n"
               "sd test --label small --sanitize address  # Small tests under ASan and UBSan",
    )(test)
    app.command(
        "bench",
        rich_help_panel=K_BUILD,
        epilog="sd bench  # Every group\n"
               "sd bench Room Jmc80  # Groups whose name holds an argument",
    )(bench)
    app.command(
        "run",
        context_settings=K_FORWARDING,
        rich_help_panel=K_BUILD,
        epilog="sd run sushidsp_tests\n"
               "sd run --pick  # Pick an example from a list\n"
               "sd run --pick --all  # Pick from every program, tests and benchmarks included\n"
               "sd run sushidsp_tests -- --gtest_filter='Jmc80.*'  # Flags after -- go to it",
    )(run)
    register_clean_command(
        app, lambda ctx: clean_target_svc.clean_target(ctx.obj), program=K_PROGRAM, panel=K_BUILD,
        catalog=K_TREE_CATALOG, whole_build=True)
    register_ship_command(app, replace(module_provision(), panel=K_BUILD),
                          compiler=lambda cfg: cfg.compiler_word())
    register_docs_commands(
        app,
        program=K_PROGRAM,
        panel=K_BUILD,
        project_root=find_project_root,
        api=_api_source,
        report=lambda line: console.success(line),
        group_cls=group,
    )
    register_records_commands(
        app,
        program=K_PROGRAM,
        project_root=find_project_root,
        group_cls=group,
    )
    app.command(
        "check",
        rich_help_panel=K_BUILD,
        epilog="sd check\n"
               "sd check --report  # Report issue counts without failing\n"
               "sd check --rule <name>  # Run only the specified rule",
    )(check)
    register_diagnostic_commands(
        app, diag_svc.DIAGNOSTICS, program=K_PROGRAM, panel=K_ENVIRONMENT)
    app.command(
        "host",
        context_settings=K_FORWARDING,
        rich_help_panel=K_APPLICATION,
        epilog="sd host\n"
               "sd host --type release\n"
               "sd host --no-run  # Build only\n"
               "sd host -- --foo  # Arguments after -- reach the host GUI",
    )(host)
    _register_gear(app, group)
    ALIASES.command(app, "doxygen", _docs_alias, "sd doxygen")

    register_root_options(app, distribution=K_DISTRIBUTION)
    register_provision_commands(app, module_provision())
    return app


app = make_app()


class ErrorConsole(Protocol):
    """What `main` prints a failure through."""

    def error(self, text: str) -> None:
        """Prints an error line."""


def main(argv: Sequence[str] | None = None, error_console: ErrorConsole | None = None) -> NoReturn:
    """Runs `sd` and exits; a failure sushicore reports becomes one line and exit code 1.

    Args:
        argv: The arguments to parse; the process's own when None.
        error_console: Where the failure line is printed; the module console, looked up when
            the failure happens, when None.
    """
    run_app(app, lambda message: (error_console or console).error(message), argv=argv)


if __name__ == "__main__":
    main()
