# `modules/nodes/triple_krown`, Triple Krown

One `AudioNode`, mono in and mono out, registered as `sushidsp.triple_krown` with twenty-five parameters.
It plays the three channels of the amplifier, Clean, Lo and Hi, with the voicing switch of each.

**This model is an approximation.** The maker has published no schematic of the amplifier, and no trace
of one is public. The order of the stages follows the tube task chart in the maker's manual. The values
come from two of the maker's published schematics: the Mark V's first channel for Clean, and the
Stiletto Stage II for Lo and Hi, whose stages the chart matches one by one. What the manual says about a
control is modelled as the manual says it.

The node is `SushiDSP::ChainedAmplifierNode` over `TripleKrownCircuit`; the panel, the two halves of the loop, the
smoothing and the profiler regions are its own and are described in
[`modules/foundation/core/README.md`](../../foundation/core/README.md). The circuits come from
[`modules/foundation/circuits`](../../foundation/circuits/README.md).

## Panel

| Parameters | Range | What they are |
| --- | --- | --- |
| `channel` | Clean, Lo, Hi | Hi at rest |
| `ch<n>_gain`, `ch<n>_treble`, `ch<n>_middle`, `ch<n>_bass`, `ch<n>_presence`, `ch<n>_master` | 0 to 1 | Each channel's pots |
| `ch1_drive`, `ch2_tight`, `ch3_tight` | off, on | The voicing switches |
| `amp_output` | 0 to 1 | The pot behind the loop |
| `input_trim`, `output` | dB | The host's level into and out of the circuit |

## Signal path

```
Clean: V1A -> tone stack + gain -> V1B -> divider -> V2A -> presence leg, master
Lo:    V3A -> gain -> V3B -> V4A -> V4B -> follower -> tone stack, presence, master
Hi:    V3A -> gain -> V3B -> V4A, cold -> V4B -> follower -> tone stack, presence, master
       -> follower -> send;  return -> V5B -> output level -> long-tailed pair -> two pairs of EL34
```

Tight puts 1 nF for 20 nF ahead of the gain pot. Drive takes channel 1's 2.2 MΩ divider down to 475 kΩ and
lets it open above 700 Hz.

## Levels

A full-scale sample in the effects loop stands for 5 V at the send. `K_OUTPUT_UNITY_GAIN` brings a
-12 dBFS sine of 82 Hz at the default panel out at -6 dBFS. With no schematic there is nothing to hold
the gain of a channel to; the tests hold the order of the channels, what each control does, and the
output as it stands.

## What was assumed

| Part | Assumed | From |
| --- | --- | --- |
| Every resistor and capacitor of Lo and Hi | The Stiletto Stage II's | Its stages match the task chart |
| Every resistor and capacitor of Clean | The Mark V's channel 1 | The same tubes in the same order |
| A follower between V4B and the tone stack | present | The Stiletto has one; the chart does not say |
| Presence | a roll-off in the preamp | The manual calls it one |
| Tight and Drive | the values above | The manual describes the effect and no part |
| The 12AT7 inverter | the 12AX7's law on its own load line | The library has no 12AT7 |

A schematic or a trace of a chassis would settle all of them.

## Not modelled

The spring reverb, the Solo level and the power soak.

## Dependencies

`circuits`, `core`, `math` and `profile` of the foundation tier. No other node.

## Tests

`tests/nodes/triple_krown/test_triple_krown/` runs the contract every multi-channel amplifier keeps
(`tests/support/amplifier_contract.hpp`), the levels above, the profiler regions and the golden files
under `tests/nodes/triple_krown/goldens/triple_krown/`. `tests/nodes/triple_krown/benchmark_triple_krown.cpp` times a block.

## Parts and sockets

The amplifier implements `ModifiableGear`: it is built on an `AmplifierBench` and has the sockets listed on
[the circuits' page](../../foundation/circuits/README.md). `channel_1` is Clean, `channel_2` Lo and
`channel_3` Hi. A program's `gain`, `treble`, `middle`, `bass`, `presence` and `master` follow the channel in
use.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
