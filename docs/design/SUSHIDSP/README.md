# SushiDSP design

**Status:** Open — phases 1-25 to be verified
**About:** The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
**Modules:** modules/foundation/core, modules/foundation/math, modules/foundation/circuits, modules/foundation/circuit_blocks, modules/foundation/io, modules/foundation/deconvolution, modules/foundation/device, modules/catalog/node_registry, modules/nodes/routing, modules/nodes/jmc80, modules/nodes/tubedreamer, modules/nodes/dt3, modules/nodes/program_eq, modules/nodes/fet_limiter, modules/nodes/hv4, modules/nodes/mark2k, modules/nodes/amp5051, modules/nodes/jmc90, modules/nodes/mark5k, modules/nodes/rektifier, modules/nodes/triple_krown, modules/nodes/noise_gate, modules/nodes/pitch_shifter, modules/nodes/cabinet, modules/nodes/capture, modules/nodes/microphone, modules/session/rig_preset

## Problem

SushiDSP is a **standalone amp and pedal simulation framework**: a portable C++ core (a graph of `AudioNode`s), a math library (FFT, convolution, filters, circuits solved whole by the DK method, oversampling), the products made of them, and a **rig**: a chain of pedals, amplifiers, cabinets and rooms that a person edits while it plays. It ships as a host application and as a CLAP plugin. There is no game-engine integration, no GPU offload, no spatializer and no synthesis.

### Why SushiDSP is standalone

SushiDSP has no consumer beyond its own host and its own plugin. The real-time code links nothing beyond the C++ standard library and the two Sushi libraries for logging and profiling, so the library builds and is tested without a device or a window. What the programs need besides, an audio device, a window, a plugin interface, an engine for a person's code, stands behind an interface of its own in one module each.

```
     ┌───────────────────────┐        ┌───────────────────────┐
     │  Host application     │        │  CLAP plugin          │
     └───────────┬───────────┘        └───────────┬───────────┘
                 └────────────────┬───────────────┘
                 ┌────────────────▼────────────────┐
                 │ session   presets, packages, the │
                 │           engine for programs    │
                 │ catalog   every product by id    │
                 │ nodes     amplifiers, pedals,    │
                 │           cabinets, rooms, ...   │
                 │ foundation graph, math, circuits │
                 └─────────────────────────────────┘
```

## Solution

**Repository decision (owner):** SushiDSP drops the SushiEngine/SushiRuntime layering entirely. It is an independent repository, and the only Sushi projects its code links are SushiLog and SushiProfiler. Every product (amplifier, pedal, cabinet, room) is a `NodeDescriptor` (see the rig graph), so the rig, the host and the plugin create and drive them all the same way. The host's window does name products: their panels and their place in the gear selector are written per product in `applications/host_gui/ui`.

### Goals and hard acceptance criteria

1. **Portable CPU core.** The DSP graph, all `AudioNode`s and the math library need a C++17 standard library, SushiLog and SushiProfiler. A headless unit test processes a graph to a float buffer on any toolchain.
2. **Real-time-safe processing.** `AudioNode::process()` performs no allocation, no lock, no syscall, no exception. The `*PerformsNoHeapAllocation` tests trap every allocation on the audio path; the bar is zero. Review holds the other three. No soak run of 30 minutes exists.
3. **One core, N products, freely rigged.** The same block graph + math substrate hosts any number of amp/pedal/cabinet products; the **rig** is a user-editable graph of `NodeDescriptor`-backed nodes connected in any series/parallel topology the user chooses, recompiled off the RT thread and swapped in atomically. No product-specific code in the rig or the plugin.
4. **JMC 80 fidelity.** The JMC 80's chain stage by stage on tube laws, at least 8× oversampling, the six front-panel controls. The cabinet is a node of its own. [The amplifiers](AMPLIFIERS.md) say what the model leaves out.
5. **Tube Dreamer fidelity.** White-box TD808/TD9 circuit (DK state-space) at 4× oversampling, Drive, Tone and Level.
6. **Plugin and host.** A thin plugin shell and a host both drive the rig with no reference to any other engine or runtime. The CLAP shell exists; a VST3 shell does not.
7. **SOLID + conventions.** the license block of the `source-comments` skill, Allman braces, interfaces without a prefix, Doxygen on every public function, trivially-copyable POD where it crosses a thread.

### Conventions

C++17 (no C++20/23), Allman braces (opening brace on its own line; trivial one-line accessors may stay compact), types `PascalCase`, functions and variables `snake_case`, members with a trailing underscore (`impl_`), constants `K_UPPER_SNAKE`, spelled-out names, the license block of the `source-comments` skill on every source file, a Doxygen `@brief`/`@param`/`@return` on every public function, and no comments unless the why is non-obvious. The developer CLI is `sd` (Python Typer, `cli/sushidsp/`, built on the shared `sushicore` presentation layer, see "CLI membership").

Every source file opens with the license block of the `source-comments` skill. `sushicore.tools.licensing.write_license_block` in SushiSkills writes it with the project line `SushiDSP - https://github.com/SushiSystems/SushiDSP`; nobody types it by hand. `tests/main.cpp` is a live example.

### Survey conclusions, what we adopt and why

| Source | What we take (math/structure only, no code, no dependency) |
|---|---|
| JUCE `dsp`, chowdsp | Oversampling (polyphase halfband cascade), partitioned-convolution structure. |
| Zölzer *DAFX*; Yeh/Pakarinen/Werner (WDF/tube papers) | Triode models (Koren/Norman), DK-method state-space, op-amp clipping stage modeling (Tube Dreamer). |
| pffft / KISS FFT (reference) | Reference for the correctness of the FFT, which is an implementation of our own. |

**Skip list:** vendor DSP libraries as hard dependencies (own the math for portability); neural amp/cabinet (white-box chosen, products and wrappers/repository and packaging; a neural node stays an OCP seam, unbuilt); any GPU/accelerator dependency; spatializer, synthesis framework, and aero/thermo generators (out of scope, this is an amp/pedal framework, not a general audio-DSP or game-audio library).

### SOLID

- **SRP:** every `AudioNode` does one DSP job; math kernels, device, and each product are separate.
- **OCP:** new products (amps, pedals, cabinets) and the deferred neural-amp path plug in behind existing interfaces; the rig never names concrete node types; a new product registers a `NodeDescriptor` in `modules/catalog/node_registry` without touching the rig or the plugin. Its panel is one entry in the host's panel library.
- **LSP:** every node honors "fill exactly `frames`, allocation-free"; any node is substitutable in any rig slot; any `NodeDescriptor` is hostable by the plugin.
- **ISP:** narrow interfaces, `AudioNode`, `AudioDevice`, and what only some nodes do in interfaces of their own: `LoopedAmplifier`, `ModifiableGear`, `CabinetHost`, `MeteredNode`.
- **DIP:** the core depends on abstractions; the platform device is injected.

### Dependencies

`NOTICE.md` lists every one with its version and licence. Each is linked by one module or one program.

| Library | Used by |
| --- | --- |
| SushiLog, SushiProfiler | `modules/foundation/log` and `modules/foundation/profile`, and through them every module |
| SDL2, cwASIO, the Steinberg ASIO SDK in a private build | `modules/foundation/device` |
| nlohmann/json | The preset, package and project files |
| Wasmtime | `modules/session/gear_runtime`, linked statically; see [gear packages](GEAR_PACKAGES.md) |
| GLFW, Dear ImGui, dr_libs, LAME | `applications/host_gui` |
| CLAP | `applications/plugin` |

### CLI membership (developer tooling only, not a code dependency)

SushiDSP is in SushiHub's catalog, cloned with `hub add sushidsp` or linked into a developer's workspace with `hub link sushidsp <path>`, like sushiruntime, sushiengine, sushiai and sushiblas. A checkout works the same without SushiHub. The membership buys two things, both developer-tooling-only:

1. **`cli/sushistack.deps.toml`**: SushiDSP's dependency fragment, provisioned by `sd setup` into the shared root, `~/.sushisystems` (or `SUSHISYSTEMS_HOME`). SushiDSP has no `[module] depends_on` entry, it needs no other stack module's build output.
2. **`sushicore`**: the shared CLI presentation layer (themed console output, layered `config.toml`/`config.local.toml` loading, workspace-root discovery) that `sr`/`se`/`sa`/`sb` already build on. `cli/sushidsp/console.py` and `cli/sushidsp/config.py` are thin wrappers over `sushicore.build_console`/`sushicore.config_base.ToolConfig`, matching those CLIs' shape exactly (see any of them for the pattern). `cli/pyproject.toml` lists `sushicore` as an ordinary pip dependency, which `python -m pip install -e ./cli` resolves from PyPI.

None of this touches `sushi_dsp`'s C++ link graph. A checkout of this repo with no SushiStack workspace around it still configures and builds with plain `cmake`/`ctest`, `sd`'s commands (`configure`/`build`/`test`) are POSIX/Windows subprocess wrappers around those, and `sushicore`'s console degrades to an unthemed default (not a crash) when no `cli/config.toml` is reachable (see `console.py`'s lazy-build docstring).

## Literature review

The sources of the deconvolver, with what was taken from each, are in [its page](DECONVOLVER.md#literature).
Those of the computed cabinets stand beside what each was used for in [theirs](COMPUTED_CABINETS.md).

## Design

The pages below hold the detail: [the studio path](STUDIO_PATH.md),
[the timeline path](TIMELINE_PATH.md), [the room path](../ROOM/PATH.md),
[the DSP math library](DSP_MATH_LIBRARY.md), [the amplifiers](AMPLIFIERS.md),
[the Tube Dreamer](TUBE_DREAMER.md), [the parallel tracks](PARALLEL_TRACKS.md),
[the rack units](RACK_UNITS.md), [channels and pedals](CHANNELS_AND_PEDALS.md),
[the cabinets](CABINETS.md), [the computed cabinets](COMPUTED_CABINETS.md), [the gear packages](GEAR_PACKAGES.md) and [the deconvolver](DECONVOLVER.md).

### The rig graph

A directed acyclic graph of `AudioNode`s, topologically sorted and **replayed per block**. Unlike a fixed per-product graph, the **rig** is a graph the user edits freely at runtime: any number of pedal/amp/cabinet nodes, connected in any series/parallel topology. The host's window offers four chain types over it; see [the rig model](../GUI_UX_REDESIGN/RIG_MODEL.md). The graph is a plain C++ object walked on the RT thread, a deterministic single-thread topological walk, zero handoff, zero scheduler.

```
 AudioNode rig graph (recompiled on edit, replayed per block):

   [DI in]─▶[Tube Dreamer]─▶[JMC 80]─▶[Cabinet]─▶[Room]─▶ out
                  (any product, any order, any count, user-edited)

 process(context) contract per node:  fill exactly context.frames of output,
   no alloc / no lock / no syscall / no throw.  All memory acquired in prepare().
```

#### Core interfaces

The headers in `modules/foundation/core/include/SushiDSP/foundation/core/` are the contract; this is what each is for.

| Interface | A node or a host |
| --- | --- |
| `AudioNode` | `prepare()` takes all memory, `process()` fills exactly the block it is given, `reset()` clears state, `ports()` says how wide it is. A knob is written by index on the audio thread and by id on the control thread. `latency_samples()` is what the graph balances paths with |
| `AudioDevice` | Starts and stops a callback that runs on the real-time thread. SDL2, ASIO and an in-memory one implement it |
| `NodeDescriptor` | The id, the name, the parameters, the ports and the factory of one product |
| `LoopedAmplifier` | Runs as a whole, as the preamp or as the power amplifier, for [the effects loop](../GUI_UX_REDESIGN/EFFECTS_LOOP.md) |
| `ModifiableGear` | Lists its parts and sockets and is built with a person's changes; see [gear packages](GEAR_PACKAGES.md) |
| `CabinetHost` | Takes a new response while it plays; see [the cabinets](CABINETS.md) |

#### Product contract, the `NodeDescriptor` (the rig-slot seam)

A product is packaged as a self-describing factory. Each product module exposes one descriptor through a free function, `rektifier` two for its two models, and `modules/catalog/node_registry` lists them all.

- **The plugin** reads `parameters` and declares them as the host's automation, calls `make()` per rig slot and forwards `process()` in rig order.
- **The host** builds and edits the rig from the same registry. A product without a panel of its own gets one laid out from `parameters`.
- **Rigs are portable presets:** a preset names every node by `descriptor.id` with its parameters by id, its cabinet's recipe and what a person changed in it. The plugin reads the presets the host writes.

#### Graph mechanics

- **Transient buffer pool**: block-sized float channel buffers with liveness-based reuse; a node's output frees back to the pool once its last consumer reads it.
- **Recompile off the RT thread**: the user editing the rig (add/remove/reorder a pedal or amp) recompiles the graph on a control thread; the new graph is swapped in via an atomic pointer flip, the old retired after a grace block. This is the **primary** way users interact with SushiDSP, not a rare structural event.

### Products, device backend and wrappers

A **product module** is a library with DSP of its own that exposes a `NodeDescriptor` (the rig graph). It never references a device or a host.

The DT-3 delay has no page of its own here; `modules/nodes/dt3/README.md` carries its block table, the three constants that are calibrations rather than component values, and what it leaves unmodelled. The SXP90 reverb is designed and not built.

Three programs and a plugin stand on these modules:

- **`AudioDevice`**: injected output backend. SDL2 and ASIO are built; WASAPI-exclusive, CoreAudio, ALSA and PipeWire can follow, each behind the same seam. [ASIO drivers](#asio-drivers) says how the second reaches a driver.
- **Host**: `applications/host_gui` opens an `AudioDevice`, edits a rig, records on eight lanes and exports; [the window's topic](../GUI_UX_REDESIGN/README.md) holds its design. `applications/host` and `applications/host_asio` play one fixed rig on SDL2 and on ASIO.
- **CLAP plugin**: `applications/plugin` hosts a whole rig and not one product. `RigAdapter` knows no plugin format, so a second format is a second shell over it. The plugin has no window: a rig comes from a preset of the host or from the DAW's saved session.
- **Command/param plumbing**: a lock-free SPSC ring carries parameter changes, rig-edit commands, and events from the control/UI thread to the RT thread; SushiDSP provides its own generic `SpscRing<T>`. `RigGraph` owns an `SpscRing<ParameterChange>`; `RigGraph::push_parameter_change` is the control-thread-facing producer (used by `RigController` in `applications/host_gui`), and `RigGraph::process` drains the ring at the top of every block before running any node, dispatching each change to the target node's `AudioNode::set_parameter_for_audio_thread(std::uint16_t, float)`. Nodes recompute derived coefficients on the audio thread only when their `SmoothedParameter` actually moved that block, so an idle knob costs nothing.

#### ASIO drivers

An ASIO driver comes with the audio interface; what a host needs is a library that finds, loads and calls it. Two exist. The Steinberg ASIO SDK may go into a distributed binary only under a signed agreement or the GPLv3. [cwASIO](https://github.com/s13n/cwASIO) is an independent implementation of the same driver interface under the MIT licence. Both therefore stand behind one port, `AsioBackend`, whose `AsioDriver` speaks no library's types, and `AsioAudioDevice` holds every decision above it.

cwASIO comes first and is the one a download carries. It is young: a handful of contributors and no releases, so a commit is pinned, and a fork takes its place by changing that pin. The Steinberg adapter stays for a developer who has the SDK, as the reference to compare against: a build with both lists each driver twice. The adapter uses cwASIO's native interface, not its imitation of the SDK's functions, whose names would clash with the SDK's in one program.

### Repository, modules and packaging

SushiDSP is a standalone repository with a developer CLI **`sd`** (`sd build`, `sd test`, `sd bench`, `sd host`, `sd gear`, `sd ship` and more; [the CLI's page](../../guides/COMMAND_LINE_INTERFACE.md) lists them). It is in SushiHub's catalog (`hub add sushidsp` / `hub link sushidsp <path>`, alias `sd`), which buys the shared CLI presentation layer (`sushicore`, CLI membership) and dependency-fragment aggregation (`cli/sushistack.deps.toml`), not a code dependency. Building and testing this repository outside a SushiStack workspace works unchanged.

#### Binary package

`sd ship`, sushicore's shared command, installs a built tree and archives it; `cmake/SushiDSPPackage.cmake` holds what goes in. The archive carries the host at its root, because the host reads its assets and keeps its files beside itself, and the plugin as one file, because a DAW does not search the plugin's folder for libraries. The libraries come from the link graph, so a new shared dependency ships without an edit.

An archive is for other people's machines, so only a Release tree built with `--runs-on any-machine` is archived, `build/<compiler>-release-any-machine`. The CLI turns `SUSHIDSP_DISTRIBUTION` on for it and refuses the variable as a `-D`, so the tree a person works in never becomes one that ships. The switch leaves out the Steinberg ASIO SDK, whose licence asks for a signed agreement first, and the profiler, which would tie the plugin to a second library, and it fetches the linked libraries, because an installed copy has neither the pinned version nor a licence text in the tree. `--no-archive` installs any tree for private use. The public archives come from `release.yml`, whose runners have no copy of that SDK.

#### Layout

```
sushidsp/
  modules/
    foundation/   the graph, math, circuits, devices, files, logging, profiling, and what tests measure with
    nodes/        the products, routing, capture, the master strip and the rooms
    catalog/      node_registry, every product by its id
    session/      rig_preset, gear_package, gear_runtime
  applications/
    host_gui/     the host with its window: rig, studio, workshop, recorder
    host/, host_asio/   the two small hosts without a window
    plugin/       the CLAP plugin
  tests/          one folder per module, in the same tiers
  cli/            the `sd` CLI
  tools/          the checkers' settings, filter design, the SPICE export
  assets/         a measured head and the fonts; no cabinet response ships
```

#### Targets and dependency rules

- A module depends on lower tiers and on the siblings `cmake/SushiDSPLayers.cmake` lists; anything else fails to configure. [The overview](../../architecture/OVERVIEW.md) draws the tiers.
- Each product is a library, `SushiDSP::<module>`, over `core` and `math`, and `circuits` where it has a circuit. None depends on another product, so one can move to a repository of its own.
- The tree is consumed as source. There are no rules that install the libraries for another project and no `SushiDSPConfig.cmake`; phase 8 has them.

#### Tests

- The math is held to closed forms and golden vectors, the products to their physics (rest, frequency response, distortion against the knob) and to golden files at −80 dB RMS residual. `modules/foundation/signal_measure` holds the measurements, so every test reads a figure the same way. `modules/foundation/golden_compare/README.md` says how a golden file is made and records why each one changed.
- `docs/reference/spice/` holds eight blocks as LTspice schematics with their simulated curves. The Tube Dreamer's two blocks, a triode stage and the tone stack are compared with them. CI reads the curves and never runs LTspice.
- No model has been compared with a recording of the original; there are none to compare with.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | Skeleton and math kernels: repo, `sd` CLI, `sushi_dsp` target, `AudioNode`, rig graph, `NodeDescriptor`, transient pool, FFT and filters with golden-vector tests | built |
| 2 | Device seam and standalone host: `AudioDevice` (SDL2), RT-safe callback, `SpscRing`, a generic host with a minimal rig editor | built |
| 3 | DK solver core: shared nonlinear-circuit infrastructure, partitioned convolution, oversampling | built |
| 4 | Tube Dreamer (`modules/nodes/tubedreamer`), chosen before the JMC 80 as the simpler single-nonlinear-stage circuit | built |
| 5 | JMC 80 (`modules/nodes/jmc80`): white-box chain and cabinet convolution | built |
| 6 | Rig recompile and presets: free-graph editing, atomic-swap recompile, portable rig-preset save and load | built |
| 7 | The plugin: `applications/plugin` hosts the rig in a DAW. The CLAP shell and its adapter exist and are tested; a VST3 shell, a window in the plugin and a run in a DAW are missing | building |
| 8 | Hardening and packaging. The binary archive exists (`sd ship`); rules that install the libraries with a `SushiDSPConfig.cmake`, and a comparison with recordings of the originals, are missing | building |
| 9 | High-gain amplifiers: `amp5051`, `mark2k` and `hv4` on shared stages; phase 18 rebuilt the first two | built |
| 10 | A plate that is bounded by its swing, `TriodeStage`; see [the amplifiers](AMPLIFIERS.md) | built |
| 11 | The grid knee, antialiasing and the volt-true power stage. All of it exists; the -33.8 dB alias bound is not met, see [the amplifiers](AMPLIFIERS.md) | building |
| 12 | Stereo, tracks and playback; see [the parallel tracks](PARALLEL_TRACKS.md) | built |
| 13 | The arrangement view | built |
| 14 | Room acoustics; the ray tracer of step 8 is not built, see [the parallel tracks](PARALLEL_TRACKS.md) | building |
| 15 | Delay and reverb. The DT-3 exists; the SXP90 of steps 3 and 4 does not | building |
| 16 | The stack profiler and the logging gaps: the `profile` front, zones and counters in the block path, a benchmark on a timeline with checks, a counter and a record for every place the audio thread fails silently, and the status enums of a refused cabinet or HRTF set. All of it is in the tree and tested; no run of the ASIO counters and zones on a driver is recorded | building |
| 17 | Rack units: a passive program equalizer and a feedback limiter with circuits of their own, and the role a product has in a rig; see [rack units](RACK_UNITS.md) | built |
| 18 | Every channel of the amplifiers, five more of them and two pedals: the shared chain in `circuits` and `core`, `rektifier`, `mark5k`, `jmc90`, `triple_krown`, `noise_gate` and `pitch_shifter`; see [channels and pedals](CHANNELS_AND_PEDALS.md) | built |
| 19 | Cabinets of several responses: the recipe, its rendering into one response, a swap that keeps the sound, preset format 5; see [cabinets](CABINETS.md) | built |
| 20 | Parts and sockets: what can be changed in each product, the tubes to choose from, a node built from changed parts, and where a person's code stands; see [gear packages](GEAR_PACKAGES.md) | built |
| 21 | Packages: the `.sushidsp` file, its reader and writer, the bake and its checks; see [gear packages](GEAR_PACKAGES.md) | built |
| 22 | Programs: a person's own code in a socket or in blank gear, as a WebAssembly module; the headers it is written against, `sd gear`, and the engine that runs it; see [gear packages](GEAR_PACKAGES.md) | built |
| 23 | The deconvolver: a sweep written as a file, a recording of it turned into an impulse response, drift and faults of the recording found, and a WAV any loader takes; see [the deconvolver](DECONVOLVER.md) | built |
| 24 | Computed cabinets: speakers, a box with a closed or an open back and microphones on either side compiled into one response, and the driven speaker ahead of it; see [computed cabinets](COMPUTED_CABINETS.md) | built |
| 25 | Cabinets of the amplifiers: the distance between the speakers, five more loudspeakers and the ready-made cabinets; see [computed cabinets](COMPUTED_CABINETS.md) | built |

A phase is `built` when its code and its tests exist. The owner confirms `verified`.

### Work

<!-- work:begin -->
- [2026_10_13_TRACK_RIGS_AND_PLUGIN](../../agent/2026_10_13_TRACK_RIGS_AND_PLUGIN/SPEC.md): 7
- [2026_10_26_PROFILER_AND_LOG_ADOPTION](../../agent/2026_10_26_PROFILER_AND_LOG_ADOPTION/SPEC.md): 16
<!-- work:end -->

## Open questions

- Whether the alias bound of phase 11 is worth a second-order antialiaser, or is relaxed for the settings that clip.
- What a block of the DT-3 costs. Its benchmark exists (`sd bench Dt3Delay`) and its budget is 0.15 ms; no figure is recorded.
- Whether one public function gives a rig's width from a device. `applications/host_asio/main.cpp` and
  `applications/host_gui/audio_engine.cpp` each compute it; the function is a public addition, so the
  owner decides.
- Whether `host_asio` plays right on a stereo driver. No run on one is recorded.
