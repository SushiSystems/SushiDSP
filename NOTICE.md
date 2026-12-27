# Notices

SushiDSP is Copyright (c) 2026-present Mustafa Garip & Sushi Systems and licensed under the Apache
License 2.0; see `LICENSE`. The material below keeps its own licence.

Every version of SushiDSP published under the PolyForm Noncommercial License 1.0.0 is also
licensed, from 2026-11-06 on, under the Apache License 2.0.

## Third-party components

Fetched by CMake `FetchContent` at configure time. None is tracked in this repository. Each
licence was read from the licence file in the fetched source.

| Component | Where | Source | Version | Licence |
| --- | --- | --- | --- | --- |
| SDL | fetched by `cmake/SushiDSPDependencies.cmake`; linked by `applications/host` and `applications/host_gui` | https://github.com/libsdl-org/SDL | release-2.30.0 | zlib, Copyright (C) 1997-2024 Sam Lantinga |
| nlohmann/json | found as an installed package by `cmake/SushiDSPDependencies.cmake` (declared in `cli/sushistack.deps.toml`), fetched when absent | https://github.com/nlohmann/json | v3.11.3 | MIT, Copyright (c) 2013-2022 Niels Lohmann |
| SushiLog | resolved by `sd` from `cli/sushistack.deps.toml`; linked by `modules/foundation/log` | https://github.com/SushiSystems/SushiLog | v0.5.3 | Apache License 2.0, which covers every SushiLog version, Copyright (c) 2026-present Mustafa Garip & Sushi Systems |
| SushiProfiler | resolved by `sd` from `cli/sushistack.deps.toml`; linked by `modules/foundation/profile` | https://github.com/SushiSystems/SushiProfiler | v0.5.2 | Apache License 2.0, Copyright (c) 2026-present Mustafa Garip & Sushi Systems |
| GLFW | fetched by `cmake/SushiDSPDependencies.cmake`; linked by `applications/host_gui` | https://github.com/glfw/glfw | 3.4 | zlib, Copyright (c) 2002-2006 Marcus Geelnard, Copyright (c) 2006-2019 Camilla Löwy |
| Dear ImGui | fetched by `cmake/SushiDSPDependencies.cmake`; linked by `applications/host_gui` | https://github.com/ocornut/imgui | v1.90.9 | MIT, Copyright (c) 2014-2024 Omar Cornut |
| GoogleTest | fetched by `tests/CMakeLists.txt` | https://github.com/google/googletest | v1.14.0 | BSD-3-Clause, Copyright 2008, Google Inc. |
| LAME | fetched by `cmake/SushiDSPLame.cmake`; built as `libmp3lame.dll` and linked dynamically by `applications/host_gui` | https://lame.sourceforge.io | 3.100 | LGPL-2.0-or-later, Copyright (c) 1999-2017 The LAME Project |
| cwASIO | fetched by `cmake/SushiDSPDependencies.cmake` on Windows; linked by `modules/foundation/device` | https://github.com/s13n/cwASIO | commit a7f1080f3b38df6cd750ffc042f883a24d17ad5d | MIT, Copyright (c) 2024 Stefan Heinzmann |
| Wasmtime | the C API archive, fetched by `cmake/SushiDSPDependencies.cmake`; linked statically by `modules/session/gear_runtime` | https://github.com/bytecodealliance/wasmtime | v52.0.1 | Apache License 2.0 with LLVM exception, from the `LICENSE` in the archive |
| CLAP | fetched by `cmake/SushiDSPDependencies.cmake`; headers used by `applications/plugin` | https://github.com/free-audio/clap | 1.2.2 | MIT, Copyright (c) 2021 Alexandre Bique |

GoogleTest is fetched for the test suite and is not part of a shipped build.

Vendored in the tree:

| Component | Where | Source | Version | Licence |
| --- | --- | --- | --- | --- |
| dr_libs (`dr_mp3.h`) | `third_party/dr_libs/` | https://github.com/mackron/dr_libs | mp3-0.7.3 | Unlicense or MIT No Attribution, Copyright 2023 David Reid; derived from minimp3 (https://github.com/lieff/minimp3), CC0; text in `third_party/dr_libs/LICENSE.txt` |

Installed for the command line and the tools, not tracked and not linked into a build:

| Component | Where | Source | Version | Licence |
| --- | --- | --- | --- | --- |
| sushicore | dependency in `cli/pyproject.toml` | https://github.com/SushiSystems/SushiCore | 0.29.3 or later | Apache-2.0, Copyright (c) 2026-present Mustafa Garip & Sushi Systems |
| typer | dependency in `cli/pyproject.toml` | https://pypi.org/project/typer/ | 0.12 or later | MIT, from the package metadata |
| rich | dependency in `cli/pyproject.toml` | https://pypi.org/project/rich/ | 13.0 or later | MIT, from the package metadata |
| numpy | imported by `tools/dsp/` | https://pypi.org/project/numpy/ | not pinned | BSD-3-Clause AND 0BSD AND MIT AND Zlib AND CC0-1.0, from the package metadata |
| scipy | imported by `tools/dsp/` | https://pypi.org/project/scipy/ | not pinned | BSD-3-Clause, from the package metadata |
| pytest | runs `cli/tests/`; the `test` extra in `cli/pyproject.toml` | https://pypi.org/project/pytest/ | 8.0 or later | MIT, from the package metadata |
| pytest-timeout | the size timeouts of `cli/tests/`; the `test` extra in `cli/pyproject.toml` | https://pypi.org/project/pytest-timeout/ | 2.3 or later | MIT, from the package metadata |
| intel/llvm | optional compiler in `cli/sushistack.deps.toml` | https://github.com/intel/llvm | not pinned | unverified; the upstream licence file was not read |

## Steinberg ASIO SDK

The ASIO SDK is not tracked and not distributed with this repository; `.gitignore` excludes
`third_party/asio/`. A developer who places the SDK there (ASIO SDK 2.3, from
www.steinberg.net/en/company/developers.html) gets a Windows build that compiles three of its files
into the `sushi_dsp_asio` library, which `applications/host_asio` and `applications/host_gui` link.
`SUSHIDSP_BUILD_STEINBERG_ASIO=OFF` leaves them out. ASIO drivers open without the SDK too, through
cwASIO, which holds none of Steinberg's code.

The SDK is licensed by Steinberg Media Technologies GmbH under the proprietary Steinberg ASIO
License or, alternatively, the GNU General Public License version 3. A build with the SDK falls
under Steinberg's terms. No binary built with the SDK is distributed until a licence agreement
signed by Steinberg exists.

ASIO is a registered trademark of Steinberg Media Technologies GmbH. SushiDSP uses the name only to
say which drivers it works with; Steinberg has neither made nor endorsed it.

## Ported files

None recorded. No source file in the tree carries an upstream copyright line.

## Redistributed binaries

The repository tracks no executable and no library beside
`tests/session/gear_runtime/fixtures/rack_preamp/rack_preamp.wasm`, which `sd gear build` makes of a source in the
tree. The archive `sd package` makes holds these beside
SushiDSP's own programs, and the text of each licence under `licenses/`:

| Component | Where | Source | Version | Licence |
| --- | --- | --- | --- | --- |
| `libmp3lame.dll` | the Windows archive | LAME, unmodified; the table above names the source archive | 3.100 | LGPL-2.0-or-later; it is loaded dynamically, so another build of it can take its place |
| `sushilog.dll`, `lib/libsushilog.so` | the archive | SushiLog | v0.5.3 | Apache License 2.0 |
| `msvcp140.dll`, `vcruntime140.dll`, `vcruntime140_1.dll` | the Windows archive | the redist folder of the Visual Studio 2022 that built it | that of the toolchain | Microsoft Visual Studio Distributable Code terms |
| SDL, GLFW, Dear ImGui, nlohmann/json, dr_libs | linked into the host | the tables above | the tables above | the tables above |
| cwASIO | linked into the Windows host | the tables above | the tables above | the tables above |
| Wasmtime | linked into the host and the plugin | the table above | the table above | the table above |
| CLAP, nlohmann/json | compiled into the plugin | the tables above | the tables above | the tables above |

The archive holds no part of the Steinberg ASIO SDK: `sd package` refuses to archive a build that may have it.

## Third-party data

| Data | Where | Source | Version | Licence |
| --- | --- | --- | --- | --- |
| SADIE II head-related transfer functions, converted by `tools/dsp/convert_hrtf.py` | `assets/hrtf/sadie2_ku100_48k.hrtf` | https://www.york.ac.uk/sadie-project/database.html | subject D1 (Neumann KU100), 48 kHz, 256-tap SOFA | Apache-2.0, Copyright 2018, University of York; text in `third_party/licenses/Apache-2.0.txt`; notice and citation in `assets/hrtf/README.md` |
| Barlow and Barlow Condensed, the host's typeface | `assets/fonts/` | https://github.com/google/fonts, folders `ofl/barlow` and `ofl/barlowcondensed` | the three files whose SHA-256 `assets/fonts/README.md` lists, unmodified | OFL-1.1, Copyright 2017 The Barlow Project Authors (https://github.com/jpt/barlow); text in `assets/fonts/OFL.txt` |
| T30 figures computed from the Benchmark for Room Acoustical Simulation (BRAS), room CR2 | `tests/nodes/room/fixtures/built_room_loss/bras_cr2_reference.csv` | doi 10.14279/depositonce-6726.3 | version 3 of the deposit | CC-BY-SA-4.0, as `tests/nodes/room/fixtures/built_room_loss/bras_cr2_reference.README.md` states it |
| Decay figures computed from the Motus dataset | `tests/nodes/room/fixtures/built_room_loss/motus_reference.csv` | doi 10.5281/zenodo.4923187 | Zenodo record 4923187 | CC-BY-4.0, as `tests/nodes/room/fixtures/built_room_loss/motus_reference.README.md` states it |

The converted HRTF file, the fonts and the two fixtures stay under the licences in the table.

## Schematic sources

| Work | Where | Source | Licence of the source |
| --- | --- | --- | --- |
| TD808 tone and level stage, traced | `docs/reference/spice/td_tone/td_tone.asc` | ElectroSmash's tone and volume schematic; R.G. Keen's article on the circuit (geofex.com) | unverified |
| Mark IIK component values | `modules/nodes/mark2k/` | jrb32's trace of a chassis; a 1983 factory drawing | unverified |
| Dual and Triple Rektifier component values | `modules/nodes/rektifier/` | the factory schematic of the three-channel Dual, as el34world.com hosts it | unverified |
| Mark VK component values | `modules/nodes/mark5k/` | the factory schematic, as el34world.com hosts it | unverified |
| Triple Krown component values | `modules/nodes/triple_krown/` | the Stiletto Stage II's factory schematic, as el34world.com hosts it, and the Mark V's; the tube task chart of the TC-100 manual | unverified |
| JMC 90 component values | `modules/nodes/jmc90/` | the maker's sheets JMP52-02 issue 11 and 4100-60-02 issue 14, as drtube.com hosts them | unverified |
| JMC 80 Low input | `modules/nodes/jmc80/source/jmc80_low_input.cpp` | the maker's 2203 sheet, as drtube.com hosts it | unverified |
| 5051 component values | `modules/nodes/amp5051/` | the factory schematic, as thetubestore.com hosts it | unverified |
| HV-4 channels 1, 2 and 4 | `modules/nodes/hv4/` | an anonymous 2012 drawing of the preamp, as stremelguitars.com hosts it | unverified |

## Product names

SushiDSP models the behaviour of guitar amplifiers and effects. The product names in this
repository, in its source, its documentation and its user interface, are SushiDSP's own. None of
them claims that a manufacturer made, endorsed or sponsored a model, and no manufacturer is
affiliated with SushiDSP.
