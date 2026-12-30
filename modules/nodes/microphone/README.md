# `modules/nodes/microphone`, the microphone rig element

One `AudioNode`, mono in and mono out, registered as `sushidsp.microphone`. A room places a
microphone and computes what it hears; `MicrophoneNode` is the gear that signal passes through on
its way to a channel strip.

## What it holds

| Parameter | Kind | Default | Meaning |
| --- | --- | --- | --- |
| `pattern` | Choice, 0 to 3 | 1 | The capsule's polar pattern: omni, cardioid, supercardioid, figure-eight (`PolarPattern`) |
| `proximity` | Boolean | 1 | Whether the capsule's gradient share takes the proximity effect |
| `polarity` | Boolean | 0 | Inverts the signal |
| `room` | Boolean | 0 | Marks an overhead microphone, which a rig sums on its Room strip |

The node has no position. Where a microphone stands and faces belongs to the room's arrangement
(`modules/nodes/room`, `Room::Arrangement`), keyed by the identity of this rig element.

`polarity` is the only setting `process()` applies. `pattern` and `proximity` change what the room
computes at the microphone's place, so a host reads them here and writes them into the
microphone's entry in the arrangement. `room` changes routing, which is the host's.

## The polar patterns

`polar_pattern.hpp` is the one list of the patterns. A row of its table holds the name on screen, the word a
preset file writes and the pressure share *a* of `P(theta) = a + (1 - a) cos(theta)`. The `pattern`
parameter, the room's microphone model, the preset reader and the inspector all read it.

| Pattern | Word | *a* |
| --- | --- | --- |
| Omni | `omni` | 1 |
| Cardioid | `cardioid` | 0.5 |
| Supercardioid | `supercardioid` | 0.366 |
| Figure eight | `figure_eight` | 0 |

## Dependencies

`SushiDSP::sushi_dsp_core` only. The room links this module and not the other way round.

## Tests

`tests/nodes/microphone/test_microphone_node.cpp`: the pass-through, the inversion, each parameter
read back, and the port layout. `test_polar_pattern.cpp`: the table's shares, words and order.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
