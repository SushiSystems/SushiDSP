# Contributing to SushiDSP

Contributions from outside Sushi Systems are not accepted yet; a bug report or a design
discussion as an issue is the way in. SushiDSP is open source
under the Apache License 2.0 (see [`LICENSE`](../LICENSE)).

The rules this repository follows are the SushiSkills skills named in
[`AGENTS.md`](../AGENTS.md). This page holds what is particular to SushiDSP and does not
restate them.

## 1. Getting set up

[`getting_started/INTRODUCTION.md`](getting_started/INTRODUCTION.md) has the first-run
sequence. SushiDSP pins no toolchain: `sd` uses the compiler of the build above when it is built as a
package, else the one its configuration names, else an intel/llvm clang++ when `sd setup` has
provisioned one, else a `clang++` on `PATH`, else the platform compiler. `sd config` reports
which one it chose and `sd env` the environment it builds in. The regression snapshots hold
across compilers because `cmake/SushiDSPCompilerFlags.cmake` pins FMA contraction off for every
toolchain.

Every build, test and run goes through `sd`. `cmake` and `ctest` are not called by hand.

## 2. What a change must carry

A change is finished when these land in the same commit as the code:

| Changed | Also changes |
| --- | --- |
| A module's behaviour, classes, constants or stand-ins | That module's `README.md` |
| Anything a manual page states | That page |
| The phase a design document is in | Its status line and its row in [`design/README.md`](design/README.md) |
| Work opened or closed | `sd backlog add work`, `sd backlog close` |
| A defect measured and left open, or one closed | `sd backlog add issue`, `sd backlog close` |
| Anything at all | One line under `## Unreleased` in [`reference/CHANGELOG.md`](reference/CHANGELOG.md) |
| A golden file | A row in `modules/foundation/golden_compare/README.md` saying what changed |

Before a commit that touches `docs/`, both of these print nothing:

```bash
python -m sushicore.tools.documentation.check_docs_layout .
python -m sushicore.tools.documentation.check_changelog .
```

`python -m sushicore.tools check .` runs every shared checker of the sushicore package and the
repository's own checker tests. [`tools/README.md`](../tools/README.md) describes this repository's
side of them.

## 3. Before you start coding

- One logical change per commit. A refactor and a behaviour change together are hard to review
  and hard to revert.
- Keep the layer boundaries. The foundation tier under `modules/foundation/` depends on the
  C++17 standard library, SIMD intrinsics, SushiLog and SushiProfiler, plus the same-tier edges in
  `cmake/SushiDSPLayers.cmake`; an edge that table does not list fails to configure. `device/` also links SDL2
  and cwASIO. A module under `modules/nodes/` depends on the foundation and on no other node, device
  or host, with two exceptions: `room` depends on `microphone`, and `room_scenes`, which only tests
  and the benchmark link, on `room`.
  `sushicore.tools.layering.check_layering` checks the order of the four tiers under `modules/`.
- A decision that narrows scope is written down in the design document or the work folder's
  plan.

## 4. Code conventions

The `cpp-code-style`, `python-code-style` and `source-comments` skills are the rules. Where the
tree differs from them today, the difference is listed here and in
the backlog (`sd backlog list`); new code follows what the tree does
until the migration in
[`design/SUSHI_STANDARDS_MIGRATION/README.md`](design/SUSHI_STANDARDS_MIGRATION/README.md) phase 3 changes
both at once. The rules below are the tree today.

| Rule | In this tree |
| --- | --- |
| Language | C++17; no C++20 or C++23 feature |
| Braces | Allman |
| Names | Types `PascalCase`, functions and variables `snake_case`, members with a trailing underscore |
| Interfaces | No `I` prefix: `AudioNode`, `AudioDevice`, `CabinetHost`, `RoomHost` |
| Constants | `K_` and upper snake case, such as `RigGraph::K_MAX_CHANNELS` |
| Files | `snake_case`, named after the one primary symbol, `rig_graph.hpp` |
| License block | Written by `sushicore.tools.licensing.write_license_block`, never typed by hand |
| Comments | Doxygen, as `source-comments` states: what a thing does, never why |
| Real-time path | `AudioNode::process()` and everything it calls allocates nothing, locks nothing, makes no system call and throws nothing |

A class that will sit on the audio path gets a `ProcessPerformsNoHeapAllocation` case in its own
test file, armed with `SushiDSP::test::AllocationTrap` from `modules/foundation/allocation_trap`,
which replaces `operator new` and fails the case when the audio path reaches it. Every scratch buffer is sized in the constructor or in `prepare()`.

## 5. Tests

All tests build into one binary, `sushidsp_tests`, from `tests/CMakeLists.txt`.

| Folder | Holds |
| --- | --- |
| `tests/<tier>/<module>/`, `tests/applications/<app>/` | One `test_<snake_case_name>.cpp` per unit, at the path of the unit's header |
| `tests/<tier>/<module>/goldens/` | The pinned `.f32` renders, one folder per unit; the record of each regeneration is in `modules/foundation/golden_compare/README.md` |
| `tests/nodes/room/fixtures/built_room_loss/` | Reference data from measured rooms, each with its own README |
| `modules/foundation/{signal_measure,spice_reference,circuit_blocks,golden_compare,regression_test,allocation_trap,benchmark_harness,log_capture}/`, `modules/nodes/room_scenes/` | Shared test code, each an internal module: measurement, SPICE comparison, circuit blocks, golden comparison, the regression macro, the allocation trap, the benchmark harness, the log capture, the room scenes |
| `tests/` | `main.cpp`, the entry point of `sushidsp_tests`; `README.md` |
| `tests/benchmark_main.cpp`, `tests/<owner>/benchmark_<name>.cpp` | The benchmark program `sushidsp_bench`, run by `sd bench` and never by `sd test` |

- Every test carries one size, written as its suite-name prefix: `Small_` (one thread, no file
  outside the build tree, 1 s), `Medium_` (threads, a temporary folder, a fixture, a golden
  or a shipped asset, 10 s) or `Large_` (a real audio device, 120 s; none does today), as in
  `TEST(Small_Fft, ForwardAndInverseRoundTripPerformsNoHeapAllocation)`. `tests/CMakeLists.txt` turns the prefix into
  the CTest label and the timeout; `tests/main.cpp` refuses a suite with none. A flaky test is
  named in `SUSHIDSP_QUARANTINED_TESTS` with its backlog entry, and gains the
  `quarantined` label.
  `SUSHIDSP_REGRESSION_TEST`, from
  `modules/foundation/regression_test/include/SushiDSP/foundation/regression_test/regression_test.hpp`,
  names a case that keeps a fixed defect fixed; it carries a size like any other.
- A golden file is one second of mono float32 per node at 48 kHz and at 96 kHz, compared
  against a fresh render at −80 dB RMS residual. A deliberate behaviour change regenerates
  them with `SUSHIDSP_REGENERATE_GOLDEN=1 sd test --label medium`, which fails every golden
  test it rewrites, and a second run without the variable confirms the pins; a golden file is
  never regenerated to silence a failure whose cause is unknown.
- A numerical test compares against a value derived independently of the implementation.
- `sd test --label small` is the edit loop. Run `sd test --label small --label medium`, what a
  pull request runs, before every commit, and `sd test --all`, every size, before a change to
  the audio path lands.
- A change to the audio path is timed before and after with `sd bench --type release`, and
  the figures go in the commit message.
- CI runs the sizes by stage. A pull request runs `python -m sushicore.tools check .`, the build on
  Linux and Windows, `small` and `medium` tests on both, and `small` again under
  `--sanitize address`; `gate` is the check `main` requires. A push to `main` adds the
  ThreadSanitizer lane; one that changes only `docs/` and Markdown starts no run. `nightly.yml` adds `sd bench`, and `release.yml` publishes the
  archives of `sd ship` only after nightly passes. A size says what a test touches and not how long it takes:
  a long computation is cut into `Medium_` cases, so CI runs it. A `large` test would run on no runner,
  only before a release, with `sd test --label large --filter '*Large_*'` on a machine with the device. A change meant to cost nothing keeps the golden
  files bit-identical.

## 6. Commit messages

The `commits` skill is the rule. Name the design phase (`phase 1`, `phase 12 step 2`, `phase 14`) in the body when a
change belongs to one; the phases are listed in [`design/SUSHIDSP/README.md`](design/SUSHIDSP/README.md), under Phases.
