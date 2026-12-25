# Changelog

## Unreleased

- 2026-12-25 — cli: Fixed `sd build` taking an older cmake from `/usr/bin` on Linux: the folder of a compiler that `PATH` finds stays in its place (`cli/sushidsp/env.py`).
- 2026-12-25 — cli: Raised sushicore to 0.29.3 with the other repositories of the stack (`cli/pyproject.toml`).

## v0.4.1 — 2026-12-25

- 2026-12-25 — cli: Raised sushicore to 0.29.2, whose `sd config` names the variable of a build above that chose a setting (`cli/pyproject.toml`).
- 2026-12-25 — cli: Fixed `sd build` on Windows without ninja building with MSVC while `sd config` named the clang++ found; `sd configure` and `sd build` stop and say so (`services/project.py`).
- 2026-12-25 — cli: Fixed `sd build` and `sd test` ignoring the `build_jobs` config key, and raised sushicore to 0.29.0 (`services/project.py`).
- 2026-12-25 — cli: Raised sushicore to 0.28.0 and took its search for the intel/llvm bundle, which prefers `llvm-sycl` to `llvm-sycl-nightly`, the reverse of before (`cli/sushidsp/config.py`).
- 2026-12-25 — cli: Fixed a package of SushiDSP being built with its own compiler instead of the one `SUSHISTACK_CXX` names (`cli/sushidsp/config.py`).
- 2026-12-25 — cli: Fixed the build report missing a build when ninja had rewritten its log first (`cli/sushidsp/services/project.py`).
