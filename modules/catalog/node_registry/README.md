# `modules/catalog/node_registry`, the product catalog

One function, `node_registry()`, returning the static list every `NodeDescriptor`-exposing
product is registered under, plus `make_node(id, info)`, the id-to-instance factory both hosts
and the plugin wrapper use to build a node without knowing its concrete type. Adding a product
to the rig means adding one entry to `node_registry.cpp`'s `node_registry()`, nothing else in
`applications/host_gui` or `applications/host_asio` changes, which is the contract
[`docs/design/SUSHIDSP/README.md`](../../../docs/design/SUSHIDSP/README.md) describes for `NodeDescriptor`, the
self-describing factory. This file records what the code in this directory does.

## What it owns

| Concern | Function |
| --- | --- |
| The catalog: descriptor, gear-panel category and role per product | `node_registry()` |
| Constructing a node by its `NodeDescriptor::id` | `make_node(id, info)` |

`NodeCategory` holds a label and a `NodeRole`. The label is a heading only a gear panel reads. The role
says what the product is to a rig, which decides the places that take it: a pedal, a rack unit, an
amplifier, a cabinet, or an internal element no one places by hand. The registry attaches both to each
entry, so no product module knows about grouping and no host names a product to place it.

## What is registered today

| Id | Category | Role | Product module |
| --- | --- | --- | --- |
| `sushidsp.tubedreamer` | Distortion | Pedal | `tubedreamer` |
| `sushidsp.jmc80` | Amp | Amplifier | `jmc80` |
| `sushidsp.amp5051` | Amp | Amplifier | `amp5051` |
| `sushidsp.mark2k` | Amp | Amplifier | `mark2k` |
| `sushidsp.hv4` | Amp | Amplifier | `hv4` |
| `sushidsp.jmc90` | Amp | Amplifier | `jmc90` |
| `sushidsp.mark5k` | Amp | Amplifier | `mark5k` |
| `sushidsp.dual_rektifier`, `sushidsp.triple_rektifier` | Amp | Amplifier | `rektifier` |
| `sushidsp.triple_krown` | Amp | Amplifier | `triple_krown` |
| `sushidsp.dt3` | Delay | Pedal | `dt3` |
| `sushidsp.noise_gate` | Dynamics | Pedal | `noise_gate` |
| `sushidsp.pitch_shifter` | Pitch | Pedal | `pitch_shifter` |
| `sushidsp.program_eq` | Equalizer | Rack unit | `program_eq` |
| `sushidsp.fet_limiter` | Dynamics | Rack unit | `fet_limiter` |
| `sushidsp.splitter`, `sushidsp.mixer`, `sushidsp.pan`, `sushidsp.channel_strip`, `sushidsp.stereo_strip`, `sushidsp.bus` | Routing | Internal | `routing` |
| `sushidsp.room` | Room | Internal | `room` |
| `sushidsp.microphone` | Room | Internal | `microphone` |
| `sushidsp.cabinet` | Cabinet | Cabinet | `cabinet` |

## Dependencies

`node_registry` links `SushiDSP::sushi_dsp` plus every product library of the table above
(`modules/catalog/node_registry/CMakeLists.txt`). It is the one place in the tree allowed to depend
on all of them at once; every product module itself depends only on `sushi_dsp`, so this module
is where that fan-in happens, and nowhere else in the codebase needs to list every product by
name.

## Failure mode

`make_node` returns `nullptr` for an id with no matching entry rather than throwing;
`modules/session/rig_preset`'s deserializer is the caller that turns a lookup miss into a diagnosed
error, since it has the JSON context needed to name the offending node.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
