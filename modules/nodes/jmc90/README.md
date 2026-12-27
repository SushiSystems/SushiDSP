# `modules/nodes/jmc90`, JMC 90

One `AudioNode`, mono in and mono out, registered as `sushidsp.jmc90` with twelve parameters. It plays
both channels of the dual-reverb version of the amplifier, A and B, and both positions of its power
switch.

The node is `SushiDSP::ChainedAmplifierNode` over `Jmc90Circuit`; the panel, the two halves of the loop, the
smoothing and the profiler regions are its own and are described in
[`modules/foundation/core/README.md`](../../foundation/core/README.md). The circuits come from
[`modules/foundation/circuits`](../../foundation/circuits/README.md).

## Panel

| Parameters | Range | What they are |
| --- | --- | --- |
| `channel` | A, B | B at rest |
| `preamp_volume` | 0 to 1 | Channel A's gain |
| `gain` | 0 to 1 | Channel B's gain |
| `treble`, `middle`, `bass`, `presence` | 0 to 1 | Shared by both channels |
| `master_a`, `master_b` | 0 to 1 | Each channel's master |
| `power` | High, Low | Pentode or triode output tubes |
| `input_trim`, `output` | dB | The host's level into and out of the circuit |

## Signal path

```
A: op-amp -> op-amp with two LEDs each way in its feedback ------------+
B: op-amp -> op-amp with the gain pot -> diode bridge -> op-amp filter +-> V1a -> V1b -> tone stack -> send
return -> op-amp -> V2a, presence -> V2b -> op-amp with the master -> long-tailed pair -> 5881
```

This is the version whose distortion comes from diodes. Channel A clips in the feedback of an op-amp and
channel B against ground, both solved by `DiodeClippedNetwork` as one circuit with their filters. The
valves behind them are V1, whose plate feeds its own grid through 220 kΩ from the follower, and V2 after
the loop. Every op-amp stops at 13.5 V.

In triode the screens stand on the plates. The model plays that as a second pair with 0.707 of the
output and 3.5 of gain for 5.0.

## Levels

The [schematic gains](../../foundation/circuits/README.md#schematic-gains), in decibels, the op-amps ideal:

| Channel | 100 Hz | 250 Hz | 1 kHz | 3 kHz | 6 kHz |
| --- | --- | --- | --- | --- | --- |
| A | -8.79 | -3.30 | -2.00 | 7.11 | 12.61 |
| A, Preamp Volume full | 10.71 | 18.61 | 22.00 | 26.15 | 26.50 |
| B | 10.85 | 16.49 | 22.19 | 25.84 | 20.94 |
| B, Gain at a tenth | -10.17 | -4.52 | 1.34 | 6.22 | 3.92 |
| B, Bass closed and Treble full | 2.64 | 12.92 | 25.52 | 29.83 | 25.19 |

A full-scale sample in the effects loop stands for 5 V at the send. `K_OUTPUT_UNITY_GAIN` brings a
-12 dBFS sine of 82 Hz at the default panel out at -6 dBFS.

## Modelling choices

These values are chosen and not read from a drawing.

| Value | Chosen | What would settle it |
| --- | --- | --- |
| The preamp valves' supply | 350 V | A voltmeter at the node |
| The inverter's supply | 400 V | The same |
| The LEDs | 1.7 V at 1 mA | A curve of the part |
| The op-amps' swing | 13.5 V | The clipping point of one of them |
| An output pair's point | 50 W into 3.4 kΩ at -50 V, 35 mA at idle | A bias and idle current reading |
| The triode position | 0.707 of the output and 3.5 of gain | The output power in that position |
| 47 kΩ beside 100 pF in the inverter | the 47 kΩ alone | Nothing; the pair's corner is 34 kHz |
| The transformer and the supply's sag | 60 Hz, 8 kHz, 0.2 | A sweep and a loaded voltage reading of an amplifier |
| The loudspeaker's impedance | A resonance of 3.5 at 100 Hz and a rise above 1.5 kHz | An impedance sweep of the cabinet in use |

The remaining values come from the maker's sheets for the 4100 and its preamp board. The 2100 models of
the same family have other preamps and are not this node.

## Not modelled

The spring reverb of either channel; its driver and return still load V2.

## Dependencies

`circuits`, `core`, `math` and `profile` of the foundation tier. No other node.

## Tests

`tests/nodes/jmc90/test_jmc90/` runs the contract every multi-channel amplifier keeps
(`tests/support/amplifier_contract.hpp`), the levels above, the profiler regions and the golden files
under `tests/nodes/jmc90/goldens/jmc90/`. `tests/nodes/jmc90/benchmark_jmc90.cpp` times a block.

## Parts and sockets

The amplifier implements `ModifiableGear`: it is built on an `AmplifierBench` and has the sockets listed on
[the circuits' page](../../foundation/circuits/README.md). `channel_1` is channel A and
`channel_2` channel B.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
