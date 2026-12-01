# Agent instructions

Standard: sushiskills
Company layer: sushisystems

This repository holds SushiDSP, a C++17 library that models guitar amplifiers and pedals by
solving their circuits' nodal equations sample by sample, in real time.

Read `docs/CONTRIBUTING.md` first, then `docs/README.md`, the manual's index, and follow it into
what the task touches. `docs/design/SUSHIDSP/README.md` is the design spec: it records intent and
may describe work that does not exist yet, so read it before changing the subsystem it covers and
never take it for the tree as it stands. `build/docs/api-site/` is Doxygen output that `sd docs`
writes; it is never edited by hand.

The DSP core runs on the real-time audio thread. `AudioNode::process()`, and everything it calls,
allocates nothing, locks nothing, makes no system call and throws nothing. The
`*PerformsNoHeapAllocation` trap tests hold the allocation rule, each in the test file of the unit
it guards and counted by `modules/foundation/allocation_trap`; review holds the other three.

Build, test and run through `sd` only (`sd build`, `sd test`, `sd docs`, `sd check`); never call
CMake or CTest directly. `docs/guides/COMMAND_LINE_INTERFACE.md` describes the CLI.

Check before reporting work as finished:

```
python -m sushicore.tools check .
```

<!-- agent-block:begin -->
## Backlog and design

1. Session start, when the owner gave no task: `sd backlog next`. Take what it gives. A task
   from the owner comes first.
2. A defect or limitation turns up: `sd backlog add issue ...` or `sd backlog add work ...`
   at once.
3. Before changing a module: `sd design owner <path>`, and `sd backlog here <path>` for
   the open entries on it.
4. Finishing: `sd backlog close <ID>` in the same commit, and the changelog line it prints.
   The commit message ends with `Backlog: <ID>`, or `Backlog: none (<reason>)`; an open entry on a
   changed file is closed or named there.
5. Once per clone: `python -m sushicore.tools install-hooks .`.

State is read with these commands. It is never read from a markdown file or the git log.

## Skills

Load `sushiskills` and `sushisystems-specific` before any work. With each doctrine skill a task
loads, load the Sushi skill that `sushisystems-specific` names beside it.
<!-- agent-block:end -->
