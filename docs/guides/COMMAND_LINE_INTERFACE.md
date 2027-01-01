# The `sd` command line

SushiDSP is never built by calling `cmake` or `ctest` directly (`docs/CONTRIBUTING.md`). Every
build action goes through `sd`, the Typer-based CLI in `cli/sushidsp/cli.py`. This guide covers
its two root options, each of its subcommands and how it picks a compiler.

## Root options

- `--version`, prints `sushidsp-cli` and its installed version, then exits.
- `--describe`, prints the command catalogue as JSON, then exits: every command the help
  lists, with its parameters, in the shape SushiHub's `contract/describe.schema.json` fixes.

A `cli/config.toml` or `config.local.toml` that is not valid TOML ends any command with one
line naming the file and the position, and exit code 1.

## `sd configure`

Runs CMake's configure step against the tree of one build type. Each type has a tree of its
own, `build/<compiler>-debug`, `build/<compiler>-release` and `build/<compiler>-relwithdebinfo`, so
switching type never recompiles a tree. `<compiler>` is the word of the compiler the build uses: `clang`,
`gcc` or `msvc`. A sanitizer build has a tree of its own too, `build/<compiler>-<type>-asan` or
`build/<compiler>-<type>-tsan`. A tree that an earlier release configured as `default-<type>` or
`asan-<type>` is used on. A configure refuses a tree that holds another type, and refuses
`-D CMAKE_BUILD_TYPE=...`: the type picks the tree.

A build is made for this machine unless you say otherwise. `--runs-on any-machine` makes one that may be
given away, in `build/<compiler>-<type>-any-machine`: it leaves out the Steinberg ASIO SDK and the profiler, and
fetches SDL2, GLFW, Dear ImGui and nlohmann/json at their pinned versions instead of taking an installed copy.
The tree you work in is never reconfigured for it. `sd setup`, `configure`, `build`, `test`, `bench`, `run`,
`host` and `ship` take the option; `SUSHI_RUNS_ON` in the environment and `runs_on` in `config.local.toml` set it for
all of them, and the option wins over both.

Every compile and link of a tree runs through sushicore's memory gate, which admits an edge only
when its expected peak fits in the free memory. An empty `build/build_gate/stop` file makes the
gate refuse every edge. When `ccache` is on `PATH`, or `ccache_exe` in `config.local.toml` or
`SD_CCACHE` names it, host compiles go through it.

- `--type` / `-t debug | release | relwithdebinfo`, the build type. Default: `debug`.
- `--define` / `-D VAR=VALUE`, passes a CMake cache variable through to configure. Repeatable.
- `--sanitize address | thread`, configures the tree of that sanitizer.
- `--runs-on this-machine | any-machine`, what the tree is built for. Default: `this-machine`.

## `sd build`

Configures the tree if it isn't already, then builds every CMake target.

- `--type` / `-t`, same values and default as `sd configure`.
- `--define` / `-D VAR=VALUE`, passes a CMake cache variable to configure. On a tree that is
  already configured it runs configure again with the variable, then builds. Repeatable.
- `--sanitize address | thread`, builds the tree of that sanitizer with AddressSanitizer and
  UndefinedBehaviorSanitizer, or with ThreadSanitizer, through `SUSHIDSP_SANITIZE`. Clang and
  GCC only; MSVC ignores it.
- `--jobs` / `-j <count>`, compile jobs. Without it the count is the `build_jobs` key of the
  config, else the hardware threads (`CMAKE_BUILD_PARALLEL_LEVEL` where it is set).
- `--keep-going`, after an error, goes on with every step that does not need the failed one;
  the build still fails.
- `--report`, prints the edges this build compiled by kind, with their time and peak memory,
  and saves the report in the tree.

A variable set with `-D` stays in that tree's cache, so a later `sd build` of the same tree
without the flag keeps it. `-D VAR=` clears one; `sd clean --yes` starts over.

## `sd test`

Builds the tree if it isn't already, then runs `ctest`.

- `--type` / `-t`, same values and default as `sd configure`.
- `--label` / `-l small | medium | large | quarantined`, the test size to run. Repeatable; without
  it `small` and `medium` run. `large` alone is refused: add `--filter` or `--all`.
  `docs/CONTRIBUTING.md` says what each size allows.
- `--all`, runs every size, the large tests included.
- `--filter` / `-f <filter>`, a GoogleTest filter over the `Suite.Case` names, applied inside the
  chosen sizes: patterns joined by `:`, then `-` and the patterns to leave out, as in
  `'Small_*:Medium_*-*Slow*'`.
- `--repeat` / `-r <count>`, reruns each test up to that many times and stops at the first failure.
- `--jobs` / `-j <count>`, how many tests run at once, passed to `ctest --parallel`. Without it the
  count is the `build_jobs` key, else the hardware threads (`CMAKE_BUILD_PARALLEL_LEVEL` where it is
  set) less four, at least one; free memory may lower either.
- `--sanitize address | thread`, builds and tests the tree of that sanitizer, as
  `sd build --sanitize` does. Such a run judges no time limit, since the sanitizer slows every
  test; its oracle is the sanitizer's report.

## `sd bench`

Builds the tree if it isn't already, then runs `sushidsp_bench` and prints its table. A case
that carries a checks file prints a verdict line under its row, `check pass` or `check FAIL`
with the reason, and a failure that a known issue explains is labelled with its id. Each
row is the median of 2000 repetitions on a profiler timeline, with the 99th percentile, the
maximum and the jitter beside it. A verdict never changes the exit code.

- `GROUP...`, substrings of the case groups to run, such as `Room` or `Jmc80`. Without one
  every group runs.
- `--type` / `-t`, same values as `sd configure`. Default: `release`, because a timing is a
  Release figure.

## `sd clean`

Says which build trees it would remove, with their sizes, and removes them only with `--yes`.
Without it nothing is removed and the exit code is 2, so a script that expected the trees gone
sees that they are not. The removal includes the read-only files FetchContent's git checkouts
leave under `_deps`. When a file is held open, by a running `sushidsp_host_gui` for example,
it prints one line naming the file and exits 1.

- `--type` / `-t`, the build type of the tree, repeatable. Without it and without `--sanitize`
  every tree is selected.
- `--sanitize address | thread`, selects the trees of that sanitizer instead.
- `--any-machine`, selects the trees built with `--runs-on any-machine` instead.
- `--all`, selects `build/` whole: every tree, the gate's state and its cache. It takes no
  `--type` or `--sanitize`.
- `--yes` / `-y`, removes what the command listed.

```bash
sd clean                  # list every tree, remove none
sd clean --yes            # remove every tree
sd clean --type release --yes
sd clean --all --yes      # remove build/ whole
```

`sd build`, `sd test` and `sd bench` take no `--clean`: a build never removes a tree. One that was
configured with another generator, or for another source folder, is refused with a message that
names `sd clean`, because CMake cannot change either in place.

## `sd ship`

Installs a built tree into a folder and archives it: `sushidsp_host_gui` with the libraries and
assets it needs, `SushiDSP.clap` in a `plugin` folder, `LICENSE`, `NOTICE.md` and the licence text of every
component inside. The command comes from sushicore, builds nothing and compiles nothing.

```bash
sd build --type release --runs-on any-machine
sd ship
```

The archive is `build/<compiler>-release-any-machine/packages/SushiDSP-<version>-<system>-<processor>`, a `.zip` on
Windows and a `.tar.gz` on Linux, with its `.sha256` beside it.

- `--build-dir <folder>`, the built tree. Default: `build/<compiler>-release-any-machine`.
- `--runs-on this-machine`, takes `build/<compiler>-release` instead, which makes no archive.
- `--prefix <folder>`, where the files are installed. Default: `build/dist`. The folder is emptied
  first; one that holds files the command did not put there is refused.
- `--force`, empties such a folder anyway.
- `--no-archive`, installs and stops, which works on any tree and gives a copy for your own use.

Only a tree that may be handed out is archived. The command installs, then stops and names the reason
when the tree is built for this machine, is not a Release build, or misses the host, the plugin, a licence
text or the Visual C++ runtime. ASIO drivers work either way, through cwASIO.

`release.yml` runs the command on Windows and Linux for every version tag and attaches both
archives to the GitHub release. Started by hand, it builds the same files as artifacts of
the run and publishes nothing.

## `sd config`

Prints the resolved configuration, every field `Config` carries (compiler, generator,
CMake/Ninja/CTest paths, vcvars, the intel/llvm bundle root) and which layer each value came
from: built-in default, `config.toml`, the workspace, `config.local.toml`, an `SD_*` environment
variable, or the variable of a build above.
It then reports two things `sd env` doesn't: which step of the compiler search won
(`Config.compiler_source()`) and which generator was resolved (`Config.resolved_generator()`).
This is the command to run before asking "which compiler is actually building this."

## `sd env`

Prints the environment the build subprocesses run in: the `vcvars` snapshot on Windows, the
toolchain's `bin` directory first on `PATH` when `PATH` does not find the compiler, and on Linux its
`lib` directory on `LD_LIBRARY_PATH`. A compiler in `/usr/bin` or `/bin` adds no directory.

- `--all` / `-a`, show every variable, not just the build-relevant ones.

## `sd docs`

Generates the API reference at `build/docs/api-site/html/` from the headers under
`modules/foundation/`, starting from `docs/reference/API_REFERENCE.md`. It takes no flags and
exits with Doxygen's code.

`sd docs bundle --release X.Y.Z` writes the archive `docs.sushisystems.io` reads:
`docs-bundle-X.Y.Z.tar.gz` and its `.sha256` file. `docs/publish.toml` lists what goes in: the
manual pages of the sections it names and, because it sets `api = true`, the Doxygen XML from
`build/docs/api-site/xml`, which the command builds first.

- `--release X.Y.Z`, the release the bundle is built for, three integers. Required; without
  it the command exits 2.
- `--out <folder>`, where the archive is written. Defaults to `build/docs/bundle`.

A page with no level-one heading, a page `docs/README.md` does not link, or a link to a file
that does not exist stops the command with one line naming the page, and exit code 1. The
archive's layout is in SushiCore's `docs/reference/DOCS_BUNDLE.md`.

The bare command was `sd doxygen` until 2026-10-05. The old word still runs it, hidden from the
help, and says so once on a terminal; it is removed after 2027-03-25.
`SD_NO_DEPRECATION_NOTICE=1` silences the notice.

## `sd check`

Runs `python -m sushicore.tools check .` from the checkout root: every shared checker of the
installed sushicore and the repository's own checker tests under `tools/tests/`. The
command exits with that check's exit code.

- `--report` / `-r`, runs each shared checker through its module with `--report` instead, so it
  prints issue counts without returning an error exit code.
- `--rule <name>`, runs only that rule, in the shared checkers whose rule table names it. A rule
  no shared checker names is an error.

## `sd host`

Builds the tree for the requested type, which does nothing when it is up to date, then
launches the `sushidsp_host_gui` standalone application of that type. It exits 1 when the
tree holds no host GUI (`SUSHIDSP_BUILD_GUI=OFF`) and 130 after Ctrl+C.

- `--type` / `-t debug | release | relwithdebinfo`, the configuration to build and launch.
  Default: `debug`.
- `--no-run`, builds and stops there.
- `-- <args>...`, everything after `--` reaches the host GUI unchanged.

## `sd run`

Runs an executable a build tree already holds, as `run` does on every Sushi CLI. It does not
build first; without the tree it names `sd build` and exits 1.

- `TARGET`, the executable's name. An exact match on the name or its stem wins; otherwise the
  first name containing `TARGET` runs. No match is one error line and exit code 1.
- `--type` / `-t`, whose tree to look in. Default: `debug`.
- `--pick`, lists the built examples with their description and prompts for one; with `--all` the
  list holds the test and benchmark programs too. `--sort` is the old spelling of `--pick`, removed after
  2027-03-25.
- `-- <args>...`, everything after `--` reaches the executable unchanged:
  `sd run sushidsp_tests -- --gtest_filter='Jmc80.*'`.

Until 2026-10-05 `sd run` launched the host GUI. With neither `TARGET` nor `--pick` it still
does what `sd host` does, `--type` included, and says so once on a terminal. `sd run -- <args>`
is the same old spelling: a first argument that starts with `-` cannot name an executable, so
it and what follows go to the host GUI. Both are removed after 2027-03-25; write
`sd host -- <args>`.

## `sd gear`

Writes and compiles the code that goes inside an amplifier or a pedal.
[Make your own gear](MAKE_YOUR_OWN_GEAR.md) says what to do with it.

- `sd gear new FILE.cpp`, writes a small working program whose class is named after the file. It refuses a file that
  is there, a folder that is not, and a name that is no C++ file.
- `sd gear build FILE.cpp`, compiles it into `FILE.wasm` beside the source.
  - `--output` / `-o PATH`, the module to write.

The compiler is the first clang++ that lists `wasm32` under `--print-targets`: the build's own, the one on `PATH`,
then those of the toolchains `sd` finds. The linker is `wasm-ld`, looked for beside that compiler first and then in
the same places. Without either the command says which one is missing and exits 1. No build tree is needed.

## `sd setup`

Provisions what `cli/sushistack.deps.toml` lists into the shared root, `~/.sushisystems` (or
`SUSHISYSTEMS_HOME`), writes the tool paths it found to `config.local.toml`, then prints the
doctor report.

- `--dry-run`, reports what is missing and what would be written, and changes nothing.
- `--yes`, skips the confirmation prompt before the intel/llvm download.
- `--accept-licences`, accepts the third-party licences setup names, for an unattended run.
- `--runs-on this-machine|any-machine`, sets up for a build of that kind.
- `--toolchain <name>`, also installs that toolchain. SushiDSP marks intel/llvm optional, so
  it downloads only with `--toolchain intel-llvm`. Repeatable.

## `sd doctor`

Reports whether this machine can build SushiDSP, one row per check, and exits non-zero when a
required check fails.

- `--for GROUP`, runs only that group's checks and counts its optional checks as required.

## `sd link`

Records this checkout in a SushiStack workspace's module registry.

- `--workspace <path>`, the workspace root to register this checkout in.

## `sd unlink`

Removes this checkout from the workspace's module registry.

- `--workspace <path>`, the workspace root to remove this checkout from.

## `sd backlog`, `sd design` and `sd map`

sushicore supplies these three. `sd backlog` reads and changes the list of open work,
`sd design` the design topics under `docs/design/`, and `sd map` shows which module depends on
which. Each prints its own subcommands with `--help`.

## Compiler resolution order

SushiDSP pins no toolchain by default. `Config.resolved_compiler()` (`cli/sushidsp/config.py`)
searches for a C++17 compiler in this order, and `sd config`'s "Compiler search:" line names
whichever step won:

1. **The compiler of the build above**, which `SUSHISTACK_CXX` names while SushiDSP is built as a
   package. Reported as `the build above (SUSHISTACK_CXX)`.
2. **An explicit `cxx`**: set as `cxx` in a `config.local.toml` or as the `SD_CXX` environment
   variable. Reported as `pinned (cxx)`.
3. **The intel/llvm `clang++` that `sd setup --toolchain intel-llvm` provisions.** `sd setup` writes the
   bundle's root to `llvm_root` in `config.local.toml`, or a workspace provides it in
   its `workspace.toml`. `Config.bundled_clang()` looks at `llvm_root` first,
   reported as `llvm_root (intel/llvm)`; then for `toolchains/llvm-sycl` under each provision
   root, where `sd setup` installs, and under `<workspace>/dependencies`; then for
   `toolchains/llvm-sycl-nightly` under the same folders. A bundle below a provision root is
   reported as `provision root <root> (intel/llvm)`, any other as
   `SushiStack workspace (intel/llvm)`.
4. **A `clang++` on `PATH`.** Reported as `PATH (clang++)`.
5. **CMake's platform default**: MSVC through the Visual Studio generator on Windows, the
   system compiler elsewhere, when none of the above resolved. Reported as
   `platform default (no clang++ found; `sd setup --toolchain intel-llvm` provisions one)`.

A compiler found in step 1–4 also decides the generator: `resolved_generator()` pairs it with
Ninja when a `ninja` binary is available. With no `ninja`, CMake's own default carries the compiler
where that is Makefiles; on Windows it is Visual Studio, which builds with MSVC whatever compiler it
is given, so `sd configure` and `sd build` stop there and name the compiler. They go on when a
`generator` is pinned, when the `CMAKE_GENERATOR` variable names one, or when the compiler is `cl`.
`sd config`'s "Generator:" line reports the generator a new tree gets, or `(CMake platform default)`
when neither `sd` nor `CMAKE_GENERATOR` names one.

A standalone checkout with no SushiStack workspace builds with a `clang++` on `PATH`, or with
CMake's own default when there is none. `sd setup --toolchain intel-llvm` provisions a bundle that
both kinds of checkout take from then on.

## Configuration precedence

`cli/config.toml` documents the layering `sd` resolves every value through, lowest to highest
precedence: built-in defaults, then `config.toml` (committed, shared defaults), then the
workspace's `workspace.toml` (the shared `config.local.toml` in a workspace no `hub` command has
upgraded), then a repo-local `config.local.toml`, then `SD_*` environment variables, then the compiler of a build above (`SUSHISTACK_CXX`), then CLI flags such as `--type` or `--define`. The path of a pinned compiler, CMake or CTest belongs in a gitignored
`config.local.toml` next to `cli/config.toml`, in the same `[tool]` section layout.
