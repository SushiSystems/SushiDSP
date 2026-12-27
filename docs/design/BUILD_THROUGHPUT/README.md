# Build throughput

**Status:** Open — phases 1-4 to be verified
**About:** SushiBuild policy adoption, non-test LTO scoping, vcpkg dependency reuse, shared PCH and unity test batching
**Modules:** `cmake`

## Problem

SushiDSP is a pure-host C++17 repository (321 headers, 171 library `.cpp`, 349 test `.cpp`) with
zero SYCL offload. Existing `.ninja_log` recordings (summing latest recorded durations per edge
rather than one clean wall run) show 18.5 CPU-min across 817 compiles in `build/default-debug`
(test host compiles = 745.1 s across 385 units) and 33.4 CPU-min in `build/default-release` (test
host compiles = 1,345.3 s; `tests/sushidsp_tests.exe` link = 28.2 s). Four concrete build-system
gaps inflate both clean and incremental builds:

1. **Duplicated CMake policy instead of `include(SushiBuild)`.** `CMakeLists.txt` requires CMake
   3.20 and maintains hand-rolled `cmake/SushiDSPCompilerFlags.cmake` (ABI pinning,
   `-gline-tables-only`, manual Linux-only `ld.lld` probe) and `cmake/Sanitizers.cmake`, plus
   `sushidsp_find_sushicore_modules()` in `cmake/SushiDSPDependencies.cmake`. It does not set
   `CMAKE_LINKER_TYPE LLD` through `sushi_build_policy()`.
2. **Link-time optimisation enabled on test executables.** `sushidsp_apply_optimization_flags()` in
   `cmake/SushiDSPCompilerFlags.cmake` sets `INTERPROCEDURAL_OPTIMIZATION_RELEASE ON` on every
   target it touches, including `sushidsp_tests.exe`, causing the Release test binary to pay
   28.2 s of whole-program LTO linking on every edit.
3. **Unconditional `FetchContent` for third-party libraries.** `cmake/SushiDSPDependencies.cmake`
   always fetches and builds `SDL2`, `glfw` and `imgui` from source inside `_deps/` (and builds
   GoogleTest inside `_deps/googletest-build`, where `gtest-all.cc.obj` is the slowest Release test
   unit at 10.9 s), even on machines where vcpkg already supplies prebuilt packages.
4. **Zero PCH and zero unity test batching.** All 385 test translation units reparse the standard
   library, GoogleTest and DSP headers individually (12.4 CPU-min Debug; 22.4 CPU-min Release), and
   no `ccache` is active on the workstation.

## Solution

Adopt `include(SushiBuild)` from `sushicore`, restrict LTO to shipped release libraries and
products, resolve prebuilt vcpkg dependencies before falling back to `FetchContent`, and apply
reused precompiled headers and unity batching to test targets.

- Upgrade `CMakeLists.txt` to CMake 3.29 and call `include(SushiBuild)` (`sushi_vcpkg_disable_applocal()`,
  `sushi_toolchain_bootstrap()`, `sushi_build_policy()`, `sushi_pin_abi()`, `sushi_sanitizers()`,
  `sushi_vcpkg_deploy_runtime()`), leaving only SushiDSP's audio-specific `-ffp-contract=off`,
  AVX2 and LTO flags in `cmake/SushiDSPCompilerFlags.cmake`.
- Split LTO (`sushidsp_apply_lto()`) from the shared ISA/FP optimization helper so only shipped
  release libraries, applications, the CLAP plugin and `sushidsp_bench` enable IPO, while
  `sushidsp_tests` keeps `-ffp-contract=off` and AVX2 with LTO off.
- Check `find_package(..., CONFIG QUIET)` for `GTest`, `SDL2`, `glfw3` and `imgui` (verifying the
  GLFW and OpenGL 3 backend headers are present) first, keeping `FetchContent` strictly as a
  fallback when a machine lacks the vcpkg packages.
- Add one donor PCH (`sushidsp_nodes_pch`) reused across the 13 node/catalog/session libraries,
  per-target PCH on `sushi_dsp_circuits`, `sushi_dsp_math`, `sushidsp_host_gui`, `sushidsp_clap`,
  `sushidsp_bench` and `sushidsp_tests` (`EXTRA <gtest/gtest.h>`, automatically skipping
  `compile_*.cpp` checks and sources with per-file `COMPILE_DEFINITIONS`). Unity batching on
  `sushidsp_tests` is deferred until compiler-backed cleanup resolves the 448 anonymous-namespace
  symbol collisions across its 385 files.

## Literature review

- **John Lakos, *Large-Scale C++ Software Design* (Addison-Wesley, 1996).** Separating third-party
  binary packages from in-tree source builds removes static build overhead on every clean configure.
- **CMake `target_precompile_headers` (`REUSE_FROM`) and `UNITY_BUILD`**
  ([cmake.org](https://cmake.org/cmake/help/latest/prop_tgt/UNITY_BUILD.html)). Taken: batching
  pure-host test files in groups of eight while fixing any anonymous-namespace symbol collisions.

## Design

### SOLID boundaries

- **Single Responsibility (`cmake/SushiDSPCompilerFlags.cmake`).** Separate three distinct concerns
  currently bundled in one file:
  1. Stack-wide build policy (`LLD`, `compile_commands.json`, `-gline-tables-only`, CRT/STL ABI
     pinning, sanitizers) -> delegated to `include(SushiBuild)`.
  2. Numeric determinism & ISA flags (`-ffp-contract=off`, AVX2/FMA) -> retained in
     `cmake/SushiDSPCompilerFlags.cmake` and applied to libraries, products and tests alike so test
     snapshots match shipped floating-point rounding.
  3. Interprocedural optimization (`INTERPROCEDURAL_OPTIMIZATION_RELEASE`) -> applied through a
     separate function called only on shipped release binaries and libraries, never on test
     executables.
- **Open/Closed (`cmake/SushiDSPDependencies.cmake`).** Mirror `sushidsp_provide_json()` across
  `GTest`, `SDL2`, `glfw3` and `imgui`: try `find_package(... QUIET)` first and fall back to
  `FetchContent` only when absent, preserving offline/standalone builds while eliminating hundreds
  of redundant third-party compiles on SushiHub workstations.
- **Uniform shape (`tests/CMakeLists.txt`).** Apply a shared PCH (`EXTRA <gtest/gtest.h>`) across
  `sushidsp_tests` while skipping `compile_*.cpp` self-sufficiency checks and files with per-source
  `COMPILE_DEFINITIONS`. Unity batching (`BATCH_SIZE 8`) remains deferred until anonymous-namespace
  symbol overlaps across the 385 test files are separated with compiler verification.

### Alternatives set aside

- **Disabling AVX2 or `-ffp-contract=off` on tests.** Rejected because `cmake/SushiDSPCompilerFlags.cmake`
  documents that changing FMA contraction moves Jmc80 and TubeDreamer regression snapshots past
  their `1e-5` tolerance; only LTO is dropped from tests.
- **Removing `FetchContent` completely.** Rejected because CI and standalone machines without every
  GUI vcpkg port rely on the fallback path.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | Adopt include(SushiBuild) on CMake 3.29 and remove duplicated ABI pinning, debug info and sanitizer files | built |
| 2 | Scope link-time optimisation to shipped release libraries and products only, leaving test executables un-LTOed | built |
| 3 | Prefer vcpkg packages for GoogleTest, SDL2, GLFW and ImGui before falling back to FetchContent | built |
| 4 | Enable reused precompiled headers, which the build has, and unity batching of the test units, which it does not | building |

## Open questions

- **Unity test batching collision cleanup.** 448 anonymous-namespace helper names overlap across the
  385 translation units linked into `sushidsp_tests`. Once compiler-backed runs are available, wrap
  colliding test helpers in file-scoped namespaces or apply targeted `SKIP` entries and enable
  `sushi_unity_tests(sushidsp_tests BATCH_SIZE 8)`.
