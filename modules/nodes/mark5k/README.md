# `modules/nodes/mark5k`, Mark VK

One `AudioNode`, mono in and mono out, registered as `sushidsp.mark5k` with thirty-seven parameters. It
plays the three channels of the amplifier and all nine modes: Clean, Fat and Tweed; Edge, Crunch and
Mark IK; Mark IIK, Mark IVK and Extreme.

The node is `SushiDSP::ChainedAmplifierNode` over `Mark5kCircuit`; the panel, the two halves of the loop, the
smoothing and the profiler regions are its own and are described in
[`modules/foundation/core/README.md`](../../foundation/core/README.md). The circuits come from
[`modules/foundation/circuits`](../../foundation/circuits/README.md).

## Panel

| Parameters | Range | What they are |
| --- | --- | --- |
| `channel`, `ch<n>_mode` | three each | Channel 3 in Mark IIK at rest |
| `ch<n>_gain`, `ch<n>_treble`, `ch<n>_middle`, `ch<n>_bass`, `ch<n>_presence`, `ch<n>_master` | 0 to 1 | Each channel's pots |
| `ch<n>_equalizer` | off, on | Whether the sliders work on that channel |
| `ch<n>_power` | 90 W, 45 W, 10 W | Four tubes, the outer two, or one side in class A |
| `ch1_bold`, `ch3_bright` | off, on | The switches of those channels |
| `eq_80`, `eq_240`, `eq_750`, `eq_2200`, `eq_6600` | -1 to +1 | The five sliders |
| `input_trim`, `output` | dB | The host's level into and out of the circuit |

## Signal path

```
channel 1: V1A -> tone stack -> V1B -> V3A -> shunt master -> V3B -> pad
channel 2: V1A -> gain -> V2A -> tone stack -> V1B -> V3A -> master
channel 3: V1A -> tone stack -> V1B -+-> gain -> V5A -> V4B -+-> V3A -> pad -> V6A -> shunt master
                                     +--- 3.3 MΩ || 20 pF ---+
           -> equalizer -> long-tailed pair -> 6L6GC -> transformer
```

Every mode is a voice of its own. What its relays change is in the file of its channel:
`mark5k_first_channel.cpp`, `mark5k_second_channel.cpp` and `mark5k_third_channel.cpp`. Channel 3 is the
lead path of the Mark IIK with a stage and a pad behind it. The supply nodes move with the channel, from
334 V to 405 V at node E, and each channel is solved at its own.

The feedback has the presence pot of the sounding channel in series. Extreme puts 1 nF in that path, so
the loop closes above the mids alone and the low end plays open.

## Levels

The [schematic gains](../../foundation/circuits/README.md#schematic-gains), in decibels:

| Voice | 100 Hz | 250 Hz | 1 kHz | 3 kHz | 6 kHz |
| --- | --- | --- | --- | --- | --- |
| Channel 1, Clean | 10.26 | 9.01 | 8.19 | 20.90 | 26.05 |
| Channel 2, Crunch | 17.50 | 17.29 | 22.44 | 23.33 | 20.34 |
| Channel 3, Mark IIK | 31.38 | 41.34 | 55.72 | 58.51 | 52.12 |

The loop is cut at the equalizer's output, where a full-scale sample stands for 20 V.
`K_OUTPUT_UNITY_GAIN` brings a -12 dBFS sine of 82 Hz at the default panel out at -6 dBFS.

## Modelling choices

These values are chosen and not read from a drawing.

| Value | Chosen | What would settle it |
| --- | --- | --- |
| The presence pots | 100 kΩ; the sheet draws them without a value | A reading of a pot |
| V3A's cathode capacitor in each mode | Which FET conducts in which mode | A voltmeter at the FETs' gates |
| Extreme's feedback | 0.833 nF, 1 nF in series with 5 nF | A trace of the relay |
| The tubes' shares of the output | 0.62 and 0.38 together; 0.707 for the outer pair alone and 0.33 for one side, from the rated 45 and 10 W over 90 | The output power at each position |
| The inverter's low-pass | 10.5 kHz, and 19.5 kHz on channel 3 | A sweep of the inverter |
| The transformer and the supply's sag | 60 Hz, 8 kHz, 0.10 to 0.30 | A sweep and a loaded voltage reading of an amplifier |
| The loudspeaker's impedance | A resonance of 3.5 at 100 Hz and a rise above 1.5 kHz | An impedance sweep of the cabinet in use |

The remaining values come from the factory schematic.

## Not modelled

The spring reverb, the equalizer's preset depth, the Solo level and the variac switch.

## Dependencies

`circuits`, `core`, `math` and `profile` of the foundation tier. No other node.

## Tests

`tests/nodes/mark5k/test_mark5k/` runs the contract every multi-channel amplifier keeps
(`tests/support/amplifier_contract.hpp`), the levels above, the profiler regions and the golden files
under `tests/nodes/mark5k/goldens/mark5k/`. `tests/nodes/mark5k/benchmark_mark5k.cpp` times a block.

## Parts and sockets

The amplifier implements `ModifiableGear`: it is built on an `AmplifierBench` and has the sockets listed on
[the circuits' page](../../foundation/circuits/README.md), but for `loop_return`, since nothing stands
between its loop and the phase inverter. `channel_1` to `channel_3` each stand for a channel in all its modes.
A program's `gain`, `treble`, `middle`, `bass`, `presence` and `master` follow the channel in use.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
