# sushidsp-cli

`cli/` is `sd`, the SushiDSP developer CLI: a Python package that configures, builds, tests and
runs the repository. Each command in `sushidsp/cli.py` parses its arguments and hands them to
`sushidsp/services/`, which issues the `cmake` and `ctest` calls. `make_app(console_provider)` builds the Typer app and its help group on the console the provider returns, and `cli.app` is `make_app()`. The commands and their flags
are described in [`docs/guides/COMMAND_LINE_INTERFACE.md`](../docs/guides/COMMAND_LINE_INTERFACE.md).

## Install

`pyproject.toml` names the Python and `sushicore` versions it requires; pip resolves
`sushicore` from PyPI:

```bash
python -m pip install -e ./cli
```

The distribution is `sushidsp-cli`. Its console script is `sd`, with `sushidsp` as a second
name and `python -m sushidsp` as a third way in.

## What it owns

| Module | What it owns |
| --- | --- |
| `cli.py` | The Typer commands and `main()`, the entry point. |
| `aliases.py` | The old spellings `sd` still answers to, removed after 2027-03-25. |
| `config.py` | The module profile, the layered configuration and the compiler search. |
| `env.py` | The environment `cmake`, `ctest` and the host GUI run under. |
| `console.py` | The console, built from `config.toml` on first use. |
| `services/configure.py`, `build.py` | `sd configure` and `sd build`: what a start is refused for, the packages, the cmake arguments, the report. |
| `services/testing.py`, `bench.py` | `sd test` and `sd bench`. |
| `services/host_gui.py`, `run.py` | `sd host`, and `sd run` over the programs a tree holds. |
| `services/gear.py`, `wasm_tools.py` | `sd gear`: the starter program, the compile of a module, and the search for a clang++ and a `wasm-ld` that make one. |
| `services/check.py`, `checkers.py` | `sd check`, and the shared checkers with their rules. |
| `services/api_docs.py`, `clean_target.py` | The Doxygen run; the removal of a tree behind `sd clean`. |
| `services/build_type.py`, `sanitizer.py`, `build_trees.py` | The types, the sanitizers, what a tree is built for, and the one tree of the three. |
| `services/workspace.py`, `service_console.py` | What a service acts on and prints through. |
| `services/library_packages.py` | SushiLog as a built package: the request, the configure arguments and the run-time folders. |
| `services/discovery.py` | The executable search behind `sd run`, over sushicore's index. |
| `services/diag.py` | The diagnostics object behind `sd config` and `sd env`. |

sushicore supplies `--version`, `--describe`, `config`, `env`, `setup`, `doctor`, `link`,
`unlink`, the alias table's mechanism and the entry point that turns a configuration error into
one line. It also supplies the `docs` group: `cli.py` hands `register_docs_commands` the
Doxygen build in `services/api_docs.py` and the folder its XML lands in, so `sd docs` builds the
API reference and `sd docs bundle` packs the documentation bundle `docs/publish.toml` describes.

## Configuration

`config.toml` in this folder holds the committed defaults. A gitignored `config.local.toml`
beside it holds machine-specific paths, in the same `[tool]` layout. `SD_*` environment
variables override both: `SD_CXX`, `SD_CMAKE_GENERATOR`, `SD_CMAKE`, `SD_CTEST`, `SD_NINJA`,
`SD_VCVARS`, `SD_CCACHE` and `SD_TARGET_BIN`. `sd config` prints every value and the layer it came from.

## Tests

```bash
cd cli
python -m pytest -q
```

The suite starts no `cmake`, `ctest` or build. `tests/conftest.py` provides the `project`
fixture, a `Workspace` over sushicore's `RecordingRunner` and `RecordingConsole`. Each of
`configure`, `build`, `test`, `bench`, `clean`, `docs`, `check`, `host` and `run` takes a
`workspace`: the root, the configuration, the console, the runners and, when given, the
environment. `sd` passes the checkout it runs in; a command test hands the workspace in as the
context object.

## Notes on the source

### config.py

The layers, from lowest precedence to highest: built-in defaults, `config.toml`, the workspace's
`workspace.toml`, the repository `config.local.toml`, then the `SD_*` environment
variables, then the compiler of a build above (`SUSHISTACK_CXX`).

SushiDSP pins no toolchain. It builds with whatever C++17 compiler it can find, in this order,
and `sd config` reports which one won:

1. the compiler of the build above, which `SUSHISTACK_CXX` names while SushiDSP is built as a
   package;
2. an explicit `cxx`, from `config.local.toml` or `SD_CXX`;
3. the intel/llvm `clang++` that `sd setup` or the workspace provides (`llvm_root` in the
   configuration of either), found by sushicore's own search;
4. a `clang++` on `PATH`;
5. nothing, which leaves CMake's platform default: MSVC through the Visual Studio generator on
   Windows, the system compiler elsewhere.

Step 5 is why a standalone checkout keeps building with no SushiStack at all. The workspace
only upgrades the compiler when it is there to be found.

`_ENV_OVERRIDES` maps each field to its environment variable and is derived from the profile's
prefix. It is a module attribute because `sd config` reports which values came from the
environment and needs the reverse map.

`Config.generator` is left unset so that, with no compiler found, CMake picks the platform
default, which on Windows is Visual Studio's multi-config generator. When a compiler is found,
`resolved_generator()` chooses the generator `sd` passes, and `generator_in_use()` adds the one
`CMAKE_GENERATOR` names. `unused_compiler()` names the compiler that Visual
Studio would ignore, and `sd configure` and `sd build` refuse to start with one.

### host.py

The `Host` port is how `sd` reads the machine when it picks a toolchain: `which(name)`, `is_file(path)`, `cmake_generator()`, `provision_roots()`, `toolchains()` and `workspace_home()`. `host_system.py` answers
it from `shutil.which`, the environment, the disk and sushicore; `host_memory.py` answers it from its
fields, for tests. `Config.resolved_compiler`, `bundled_clang`, `compiler_source`, `resolved_ninja`,
`resolved_generator`, `generator_in_use` and `is_multi_config` take a `host`; none means the system one, built by
`config.system_host()`.

### files.py, processes.py and package_resolver.py

Three ports the services act through, each with a system or default adapter and an
in-memory one for tests. `Files.rmtree` removes a build tree (`files_system.py`, `files_memory.py`,
whose `locked` folders fail as a file held open fails). `Processes.capture` runs a checker for
its `--list-rules` output and a clang++ for its targets (`processes_system.py`, `processes_memory.py`). `PackageResolver.resolve`
chooses the library packages (`package_resolver_memory.py`; none means the one `Config` holds).
`Workspace` carries them as `files`, `processes` and `packages`, plus `threads`, the hardware
thread count a compile uses with neither `--jobs` nor the `build_jobs` key, `host`, the `Host` a service asks
(none means the system's), and
`tree_path(build_type, sanitizer)`, the public build tree of a pair. `cli.main(argv, error_console)`
takes its arguments and the console that prints a failure; `cli.module_provision(actions)` builds what the provision commands receive.

### console.py

`console.py` is a thin wrapper around sushicore. The theme, icon and renderer logic and its
`[cli]` config schema live there, shared with every other Sushi CLI; sushicore's README says
how to change colours.

`sushicore.cli_console.LazyConsole` builds the console on first use. Constructing it needs this
repository's `cli/` directory, and locating that fails outside a checkout. Building at import
time would make every `sd` invocation abort with "Not inside a SushiDSP project", `sd --help`
included, which Typer can serve with no project at all. The module-level `__getattr__` (PEP 562)
resolves attributes on first access, so importing the module never touches the filesystem or
the project layout.

### env.py

A found `clang++` needs two things the parent shell may not have. On Windows it needs the MSVC
headers, libraries and linker that `clang++` targets. `env.py` loads them through sushicore's
`CompilerBuildEnv`, which runs `vcvars64` in a child shell and caches the snapshot on disk, keyed by
the settings that produced it. A toolchain that `PATH` does not find needs its `bin` directory first
on `PATH`, and on Linux a toolchain needs its `lib` directory on `LD_LIBRARY_PATH`. A compiler in
`/usr/bin` or `/bin`, and one named without a path, add nothing: `/usr/bin` in front would take the
cmake that lies there.

With no compiler found nothing is snapshotted and the current environment is used as is. A
plain checkout with MSVC or g++ already reachable needs no help.

### services/library_packages.py

SushiDSP links SushiLog and SushiProfiler as built packages and never compiles them. Every `sd build` asks
`cfg.sushi_packages` for the packages of its closure, with the compiler `resolved_compiler`
finds and the build type of the command, builds a missing one through SushiLog's own CLI, and
prints one `reused` or `built` line. The configure passes `-DSushiLog_DIR` and `-DSushiProfiler_DIR`, and no
`-DSUSHILOG_DIR`. The packages are chosen on every build, so a changed SushiLog reaches the
link and the path without a reconfigure. A package that cannot be chosen ends the command with
one error line. With no compiler found there is nothing to build a package with, so the
resolver refuses.

The run-time folders of the packages go first on `PATH` (Windows) or `LD_LIBRARY_PATH` (Linux)
in `env.py`'s result for every command. `build` records them in `.sushidsp_package_dirs.json`
in the tree, and `sd run`, `sd host` and `sd test` read the file, so a program starts with the
same folders the build linked.

Each package reaches CMake through a folder of the module's own, which sushicore
keeps as a copy of the chosen package: a file whose bytes did not change keeps its
time, so a new digest compiles again only what includes a changed header, and the tree is never
cleaned for it.

### tests/test_console_lazy.py

`console.wired()` returns the lazy console the module prints through, so a test reads its public
surface (`built`, `sources()`) instead of a private name.

These are regression tests for the lazy console. `console.py` once built the console at import
time, which called `config_dir()`, then `find_project_root()`, and raised `SystemExit` outside
a checkout. `cli.py` imports the console transitively, so every `sd` invocation died with "Not
inside a SushiDSP project". That included `sd --help`, which Typer can answer with no project.

Four of the five CLIs fixed this independently and sushiengine's copy never did, so `se --help`
outside a checkout failed for as long as the copies existed. The lifecycle now lives in
`sushicore.cli_console.LazyConsole`. The tests pin that this CLI is wired to it, which is the
part a shared implementation cannot check on its own.
