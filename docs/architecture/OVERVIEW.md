# Architecture overview

This page describes SushiDSP's layering as built, verified against the tree under
`modules/` and `applications/`. It is not the design spec: where a claim
comes from intent rather than code, it says so and cites
[`docs/design/SUSHIDSP/README.md`](../design/SUSHIDSP/README.md) by section instead of restating the intent
as fact.

## The four layers

```
applications/                 host, host_asio, host_gui, own AudioDevice, drive the rig graph
  ↓
modules/session/       rig_preset, gear_package, gear_runtime
  ↓
modules/catalog/       node_registry
  ↓
modules/nodes/         jmc80, jmc90, amp5051, mark2k, mark5k, hv4, rektifier, triple_krown,
                        tubedreamer, dt3, noise_gate, pitch_shifter, program_eq, fet_limiter,
                        blank_gear, cabinet, microphone, room, routing, capture, master
  ↓
modules/foundation/    core/     AudioNode, RigGraph, NodeDescriptor, BufferPool, AudioDevice,
                                 SpscRing, the portable graph plumbing
                       math/     Biquad, Fft, Resampler, Oversampler, dk/, the DSP kernels
                       circuits/ models/, stages/, networks/, amplifier/, reusable circuit blocks
```

`device/`, `io/` and `audio_format/` sit beside `core/` at the same tier: `device/` (
`AsioAudioDevice`, `Sdl2AudioDevice`) implements `modules/foundation/core/include/SushiDSP/foundation/core/audio_device.hpp`, and its `AsioBackend` is the port to the libraries that open ASIO drivers; `io/` (`ir.hpp`,
`ir_loader.hpp`, `wav_file.hpp`, `wav_writer.hpp`) and `audio_format/`
(`asio_sample_converter.hpp`, `channel_selection.hpp`) supply device- and cabinet-adjacent
utilities that products and hosts both use. Modules of this tier may depend on each other only along the
edges `cmake/SushiDSPLayers.cmake` lists: `core/` on `io/`, `log/` and `profile/`, `io/` on `math/` and
`log/`, `deconvolution/` on `io/`, `log/` and `math/`, `circuits/` on `core/`, `math/` and `log/`, and `device/` on `core/`, `audio_format/`, `log/` and
`profile/`. A lower tier never includes a higher one.

`log/` is the library's front over SushiLog: the `SD_LOG` macros and the `sushidsp` log project.
`profile/` is its front over SushiProfiler. Every host and every module above the
foundation may include them, and a foundation module where `cmake/SushiDSPLayers.cmake` lists the edge. The audio
thread never logs; [`modules/foundation/log/README.md`](../../modules/foundation/log/README.md) says what it does instead.

## Core interfaces (`modules/foundation/core/include/SushiDSP/foundation/core/`)

`audio_node.hpp` declares `prepare()`/`process()`/`ports()`/`reset()`, the one interface every
processing block in the tree implements, a product module or a routing
node. `rig_graph.hpp` holds a `std::vector` of nodes and topologically sorts and replays them
per block; `node_descriptor.hpp` is the POD factory contract (id, name, parameters, ports,
`make()`) a product exposes so a host can instantiate it without knowing its concrete type.
`audio_device.hpp` is the device seam `modules/foundation/device/include/SushiDSP/foundation/device/asio_audio_device.hpp` and
`modules/foundation/device/include/SushiDSP/foundation/device/sdl2_audio_device.hpp` implement. `buffer_pool.hpp`, `rt_graph_slot.hpp`, `rt_swap_slot.hpp`
and `spsc_ring.hpp` are the RT-safe plumbing underneath: block-sized buffer reuse, and the
control-thread-to-audio-thread handoff for a recompiled graph or a parameter change. This
matches the interfaces the design spec describes; the header contents above are what is
actually checked into `modules/foundation/core/include/SushiDSP/foundation/core/` today.

## Math and circuit kernels (`modules/foundation/math/include/SushiDSP/foundation/math/`, `modules/foundation/circuits/include/SushiDSP/foundation/circuits/`)

`math/` holds the portable numerical kernels, `Biquad`, `Fft`, `Oversampler`,
`PartitionedConvolution`, `Resampler`/`SincResampler`,
`SmoothedParameter`, and `math/dk/` holds the DK-method nonlinear-circuit core:
`DenseLu`, `DampedNewtonSolver`, `DkNetlist`, `DkCircuit<S, N, I, O>`. `circuits/` holds
the device laws in `models/` (`SiliconDiode`, `KorenTriode`, `PentodeEL34`), the tube stages in
`stages/`, the passive networks between them in `networks/` and the chain they make up in `amplifier/`. `math/` depends on the C++
standard library only, and `circuits/` on `math/`, `log/` and the node interfaces of `core/`. A product
module pulls kernels down from here, never the reverse.

## Products (`modules/`)

Each amplifier, pedal and rack unit is a library that composes `math`/`circuits` kernels behind one
`AudioNode` implementation and exposes one `NodeDescriptor`; `rektifier` exposes two, for its two
models, and `blank_gear` two, for a pedal and an amplifier. An amplifier with a drawing is a `ChainedAmplifierNode` over an `AmplifierChain`, or over an `OpenLoopAmplifierChain` where it
is modelled without its feedback. The amplifiers and the
Tube Dreamer are built on a bench (`GearBench`), where a person's parts and programs take the place of the
drawing's; a host reaches that through `ModifiableGear`, and `blank_gear` has no drawing at all. `cabinet` is the impulse-response convolution, a node of its
own that follows the amplifier. `routing` supplies the rig graph's own
`SplitterNode`/`MixerNode`/`PanNode` as ordinary products rather than `RigGraph` special
cases; `capture` and `room` (phases 12 and 14) are phase modules the same way. `master` holds what a
stereo mix ends in and registers no node. `node_registry` is the one
module allowed to depend on every product at once, `node_registry()` and `make_node()` are
the id-to-instance catalog the host GUI and the plugin build a rig from. Adding a product
adds one entry there; the host GUI still names products by their descriptors, for their fronts in
`applications/host_gui/ui/amplifier_panels.cpp`, `effect_panels.cpp` and `blank_panels.cpp`, and for their role in
`applications/host_gui/gear_kind.cpp`, `rig_editor.cpp`, `master_strip.cpp` and `topology_applier.cpp`. The plugin in `applications/plugin`
draws from the same catalog through the host's `RigController`. `rig_preset` serializes
a rig (descriptor id plus parameter values) to and from JSON, and `gear_package` does the same for what a person changed
in a piece of gear, in a preset or in a `.sushidsp` file. `gear_runtime` makes their code run. This is the dependency rule
the design spec states for `modules/`; what is verified here is that `modules/catalog/node_registry/`
and `modules/session/rig_preset/` exist in the tree and match that description, alongside the
product modules and `cabinet`/`routing`/`capture`/`master`/`room` under `modules/nodes/`.

## Hosts (`applications/`)

`applications/host` is a minimal SDL2-backed standalone host; `applications/host_asio` is the ASIO-backed
counterpart; `applications/host_gui` is the full rig-editing GUI, with its own audio import, resampling
and MP3-decode support classes alongside `RigController`, the chain model `RigTopology` and the UI
tree under `applications/host_gui/ui/`. All three sit above `modules/`: they own an `AudioDevice`,
build a `RigGraph` and drive `process()` per audio callback. The GUI builds its nodes from
`node_registry()`; the other two name the Tube Dreamer and the JMC 80 in their `main.cpp`.
`applications/plugin` is the fourth: a CLAP plugin that owns no device and renders one rig for a
DAW, through `RigAdapter`, which knows no plugin format, and a CLAP shell around it.

## Where a model's constants come from

Every constant in a model comes from somewhere, and each module's README says where. A figure read
off a schematic is marked as read; a figure derived from it shows the arithmetic; a figure nobody
has published is listed in that module's stand-in table, with what would settle it.
`modules/nodes/triple_krown/README.md` has the longest such table: no schematic of that amplifier is
published, so the page says for every part which other circuit its value was taken from.

## How the models are held in place

The suite holds golden files: one second of mono float32 per node per sample rate, compared
against a pinned render, failing when the RMS residual rises above -80 dB.
`modules/foundation/golden_compare/README.md` records every regeneration and what justified it.

The real-time path allocates nothing, locks nothing, makes no system call and throws nothing.
The `*PerformsNoHeapAllocation` tests, each beside the other tests of the unit it guards, enforce
the first of those four through `modules/foundation/allocation_trap`, which counts every heap
allocation the audio path makes; the other three are held by review.

## What is designed and not built

[`docs/design/SUSHIDSP/README.md`](../design/SUSHIDSP/README.md) describes these as intent, and the tree does not
hold them:

- A VST3 shell and a window in the plugin; the CLAP shell exists.
- Rules that install the libraries for another project, with a `SushiDSPConfig.cmake`. `sd ship` archives the host
  and the plugin.
- The SXP90 reverb, the ray tracer of the rooms, and a playback speed that keeps the pitch.
