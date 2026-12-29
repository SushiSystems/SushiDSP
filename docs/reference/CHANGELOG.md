# Changelog

## Unreleased

- 2026-12-30 — deps: Raised SDL from 2.30.0 to 2.32.10 (`cmake/SushiDSPDependencies.cmake`).
- 2026-12-30 — deps: Raised the `sushicore` that CI installs to 0.31.1 (`.github/constraints.txt`).
- 2026-12-27 — cli: Added `sd build --keep-going`, which goes on after an error with every step that does not need the failed one; it needs `sushicore` 0.31.1.
- 2026-12-27 — deps: Raised `sushicore` to 0.31.0, which reads both versions of a benchmark's results and leaves slowed rows out of a report (`cli/pyproject.toml`).
- 2026-12-27 — cmake: Fixed a new version compiling every file of the plug-in and the tests again; only `clap_plugin.cpp` is given the number (`applications/plugin/CMakeLists.txt`).
- 2026-12-27 — cmake: Removed `sushidsp_set_runtime_and_debug_info`, which nothing called (`cmake/SushiDSPCompilerFlags.cmake`).
- 2026-12-27 — deps: Raised `sushicore` to 0.30.0, whose commands know what a build is for (`cli/pyproject.toml`).
- 2026-12-27 — tubedreamer: Removed `AdaaDiodePairPort` and `RecordingDiodePairPort`, which no pedal used, and renamed the header of `StiffDiodePairPort` (breaking) (`stiff_diode_pair_port.hpp`).
- 2026-12-27 — math: Removed the `currents_for_update` hook of `DkCircuit` and the antiderivative functions of `SiliconDiode`, which only that port used (breaking) (`dk_circuit.hpp`).
- 2026-12-27 — docs: Corrected the design pages that described parts the code does not have, and the states of phases 7, 8 and 14 (`docs/design/SUSHIDSP`).
- 2026-12-27 — gear_runtime: Added the engine that runs people's programs, Wasmtime 52.0.1, with limits on their reach, time and memory (`modules/session/gear_runtime/source`).
- 2026-12-26 — host_gui: Fixed the file windows, which could not leave the drive they opened on, by listing the drives above it (`ui/file_browser.cpp`).
- 2026-12-26 — tests: Fixed nine test files of `device`, `golden_compare` and `core` that no build named, so their cases never ran (`tests/CMakeLists.txt`).
- 2026-12-26 — docs: Added a guide to changing gear, writing code for it and handing it on (`docs/guides/MAKE_YOUR_OWN_GEAR.md`).
- 2026-12-26 — cli: Added `sd gear new` and `sd gear build`, which start a program for a piece of gear and compile it to WebAssembly (`services/gear.py`).
- 2026-12-26 — host_gui: Added the Inside page, where the parts of an amplifier or a pedal are changed and code is loaded into it, and the bake into a `.sushidsp` file (`ui/workbench_page.cpp`, `ui/bake_window.cpp`).
- 2026-12-26 — host_gui: Added the shelf of packages in the gear list, filled from the folder `addons` and by dropping a file (`package_shelf.cpp`, `ui/package_list.cpp`).
- 2026-12-26 — host_gui: Added the Responses page of a cabinet with up to eight responses, their curves, Align and a WAV export (`ui/cabinet_page.cpp`).
- 2026-12-26 — host_gui: Changed the preset to format 5, which holds a cabinet's recipe and what was changed in a slot's gear; format 4 is read (`slot_codec.cpp`).
- 2026-12-26 — gear_runtime: Added the headers a program is written against, two examples and `program_runtime()`, the loader every rig shares (`modules/session/gear_runtime`).
- 2026-12-26 — gear_package: Added `.sushidsp` files, the JSON of changed gear and cabinets, and the check before a bake (`modules/session/gear_package`).
- 2026-12-26 — nodes: Added a blank pedal and a blank amplifier, whose circuit is a person's own code (`modules/nodes/blank_gear`).
- 2026-12-26 — nodes: Added parts and sockets to every amplifier and the Tube Dreamer, which implement `ModifiableGear`; unchanged gear renders as before (`gear_bench.hpp`, `modifiable_gear.hpp`).
- 2026-12-26 — core: Changed what a circuit owes `ChainedAmplifierNode` (breaking): a `Bench`, `K_LOOP_FULL_SCALE_VOLTS` and `make_chain(info, bench)` (`chained_amplifier_node.hpp`).
- 2026-12-26 — circuits: Added four more preamp tubes, four power tubes and three clipping diodes to choose from (`models/triode_kind.hpp`, `models/power_tube_kind.hpp`, `models/diode_kind.hpp`).
- 2026-12-26 — tubedreamer: Changed `DiodePairPort` to hold one `SiliconDiode` for each direction (breaking) (`tube_dreamer_circuits.hpp`).
- 2026-12-26 — cabinet: Added `CabinetDesign`, up to eight responses rendered into one, and a change of response that keeps the sound going (`cabinet_design.hpp`, `cabinet_convolver.hpp`).
- 2026-12-26 — circuits: Moved the grid solve `TriodeStage` and `PentodeStage` each had a copy of into `ConductingGrid`, and removed their grid probes (breaking) (`stages/conducting_grid.hpp`).
- 2026-12-26 — io: Added SHA-256 and Base64, and one `response_conditioning` for the loader and the cabinet (`sha256.hpp`, `base64.hpp`).
- 2026-12-26 — math: Removed `StreamingConvolution` (breaking); `CabinetConvolver` of the cabinet module streams a response (`streaming_convolution.hpp`).
- 2026-12-26 — math: Removed the WDF one-ports (breaking), which no circuit used (`wdf.hpp`).
- 2026-12-26 — circuits: Removed `GraphicEqualizer` (breaking); `SliderBusEqualizer` took its place (`graphic_equalizer.hpp`).
- 2026-12-26 — circuits: Removed `PowerAmpFeedback` (breaking); `SpeakerFeedbackLoop` took its place (`power_amp_feedback.hpp`).
- 2026-12-26 — cli: Added `--runs-on any-machine`, which builds what may be given away in `build/any-machine-<type>`, and `SUSHI_RUNS_ON` and the `runs_on` key (`build_trees.py`).
- 2026-12-26 — cli: Renamed `sd package` to `sd ship` (breaking); it archives `build/any-machine-release` unless told otherwise (`cli.py`).
- 2026-12-26 — cli: Removed `-D SUSHIDSP_DISTRIBUTION=ON` (breaking); `--runs-on any-machine` sets the variable (`configure.py`).
- 2026-12-26 — cli: Removed `sd setup --no-gpu` (breaking), which changed nothing: SushiDSP declares no GPU dependency (`docs/guides/COMMAND_LINE_INTERFACE.md`).
- 2026-12-26 — host_gui: Rebuilt every amplifier's, pedal's and rack unit's front with its controls placed as on the gear, with levers, buttons, jacks, lamps and pull collars (`ui/amplifier_panels.cpp`, `ui/control_faces.cpp`).
- 2026-12-26 — host_gui: Changed every selector knob to a drag that stops at each choice, in place of a click per choice (`ui/widgets.cpp`).
- 2026-12-26 — math: Fixed the `newton_iteration_cap` warnings of hard-driven tubes: `solve_joint` takes a `settled_step`, and the plate-feedback stage brackets its root (`newton_raphson_solver.hpp`, `plate_feedback_triode_stage.cpp`).
- 2026-12-26 — circuits: Cut the time of the tube stages by reading softplus from a table: the HV-4 from 4.19 to 2.82 us a sample, the JMC 80 from 2.64 to 2.01 (`models/tabulated_soft_transition.hpp`).
- 2026-12-26 — math: Cut the state update of `DkCircuit` by holding its matrices by columns: the Mark IIK from 5.85 to 5.28 us a sample (`dk_circuit.hpp`).
- 2026-12-26 — tests: Fixed `sd bench` judging no checks file, as the build did not name the tests folder (`tests/CMakeLists.txt`).
- 2026-12-26 — nodes: Added the Pitch Shifter pedal, up to an octave either way at 17 samples of latency (`modules/nodes/pitch_shifter`).
- 2026-12-26 — nodes: Added the Noise Gate pedal, which adds no latency (`modules/nodes/noise_gate`).
- 2026-12-26 — nodes: Added the Triple Krown with its three channels, an approximation (`modules/nodes/triple_krown`).
- 2026-12-26 — nodes: Added the JMC 90 with its channels A and B (`modules/nodes/jmc90`).
- 2026-12-26 — nodes: Added the Mark VK with its three channels and nine modes (`modules/nodes/mark5k`).
- 2026-12-26 — nodes: Added the Dual Rektifier and the Triple Rektifier with their three channels and eight modes (`modules/nodes/rektifier`).
- 2026-12-26 — hv4: Added channels 1, 2 and 4 and the channel selector; `Hv4::parameters()` has 28 rows for 10 (`modules/nodes/hv4`).
- 2026-12-26 — jmc80: Added the Low input; `Jmc80::parameters()` has 9 rows for 8 (`modules/nodes/jmc80`).
- 2026-12-26 — amp5051: Fixed the 5051's lead channel playing 37 dB louder than its schematic and added the Rhythm channel; removed `Amp5051ToneStack` and the setters of `Amp5051` (`modules/nodes/amp5051`).
- 2026-12-26 — mark2k: Rebuilt the Mark IIK from its schematic's networks and added Rhythm and every pull switch; removed `Mark2kToneStack` and the setters of `Mark2k` (`modules/nodes/mark2k`).
- 2026-12-26 — core: Added `ChainedAmplifierNode` and `ParameterBank`, the node of an amplifier with several channels (`chained_amplifier_node.hpp`, `parameter_bank.hpp`).
- 2026-12-26 — circuits: Added the networks, stages and chain that multi-channel amplifiers are built from (`networks/`, `stages/`, `amplifier/`).

## v0.4.2 — 2026-12-25

- 2026-12-25 — cli: Fixed `sd build` taking an older cmake from `/usr/bin` on Linux: the folder of a compiler that `PATH` finds stays in its place (`cli/sushidsp/env.py`).
- 2026-12-25 — cli: Raised sushicore to 0.29.3 with the other repositories of the stack (`cli/pyproject.toml`).
- 2026-12-25 — cli: Raised sushicore to 0.29.2, whose `sd config` names the variable of a build above that chose a setting (`cli/pyproject.toml`).
- 2026-12-25 — cli: Fixed `sd build` on Windows without ninja building with MSVC while `sd config` named the clang++ found; `sd configure` and `sd build` stop and say so (`services/project.py`).
- 2026-12-25 — cli: Fixed `sd build` and `sd test` ignoring the `build_jobs` config key, and raised sushicore to 0.29.0 (`services/project.py`).
- 2026-12-25 — cli: Raised sushicore to 0.28.0 and took its search for the intel/llvm bundle, which prefers `llvm-sycl` to `llvm-sycl-nightly`, the reverse of before (`cli/sushidsp/config.py`).
- 2026-12-25 — cli: Fixed a package of SushiDSP being built with its own compiler instead of the one `SUSHISTACK_CXX` names (`cli/sushidsp/config.py`).
- 2026-12-25 — cli: Fixed the build report missing a build when ninja had rewritten its log first (`cli/sushidsp/services/project.py`).
