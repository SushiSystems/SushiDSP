# Changelog

## Unreleased

- 2026-12-25 — cli: Raised sushicore to 0.29.2, whose `sd config` names the variable of a build above that chose a setting (`cli/pyproject.toml`).
- 2026-12-25 — cli: Fixed `sd build` on Windows without ninja building with MSVC while `sd config` named the clang++ found; `sd configure` and `sd build` stop and say so (`services/project.py`).
- 2026-12-25 — cli: Fixed `sd build` and `sd test` ignoring the `build_jobs` config key, and raised sushicore to 0.29.0 (`services/project.py`).
- 2026-12-25 — cli: Raised sushicore to 0.28.0 and took its search for the intel/llvm bundle, which prefers `llvm-sycl` to `llvm-sycl-nightly`, the reverse of before (`cli/sushidsp/config.py`).
- 2026-12-25 — cli: Fixed a package of SushiDSP being built with its own compiler instead of the one `SUSHISTACK_CXX` names (`cli/sushidsp/config.py`).
- 2026-12-25 — cli: Fixed the build report missing a build when ninja had rewritten its log first (`cli/sushidsp/services/project.py`).

## v0.4.0 — 2026-12-24

- 2026-12-24 — core: Breaking change: Gave an output port nothing reads a null entry in `ProcessContext::port_outputs`, so a node leaves it out of its work (`audio_node.hpp`).
- 2026-12-24 — room: Made `RoomNode` render only the receivers whose port is read (`room_node.cpp`).
- 2026-12-24 — host_gui: Breaking change: Added a power beside the mute of every mixer channel, room and track that keeps it from being computed, saved in preset format 4 and project version 3 (`node_edges.hpp`).
- 2026-12-24 — host_gui: Made a new rig start with its room's listener and its direct path switched off in place of muted, so it computes no room until one is heard (`topology_applier.cpp`).
