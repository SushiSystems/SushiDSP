# `modules/nodes/mark2k`, Mark IIK

One `AudioNode`, mono in and mono out, registered as `sushidsp.mark2k` with twenty-three parameters. It
plays both channels of the amplifier, Rhythm and Lead, with every pull switch, the five-band equalizer
and the power switch.

The node is `SushiDSP::ChainedAmplifierNode` over `Mark2kCircuit`; the panel, the two halves of the loop, the
smoothing and the profiler regions are its own and are described in
[`modules/foundation/core/README.md`](../../foundation/core/README.md). The circuits come from
[`modules/foundation/circuits`](../../foundation/circuits/README.md).

## Panel

| Parameters | Range | What they are |
| --- | --- | --- |
| `volume_1`, `treble`, `bass`, `middle` | 0 to 1, audio tapers | Volume 1 and the tone stack both channels share |
| `lead_drive`, `lead_master` | 0 to 1, audio tapers | The lead channel's two pots; Rhythm does not reach them |
| `master_1` | -60 to +12 dB | Master 1 after the effects loop; 0 dB is the pot at noon |
| `presence` | 0 to 1 | A 250 kΩ rheostat in the feedback |
| `eq_80`, `eq_240`, `eq_750`, `eq_2200`, `eq_6600` | -1 to +1 | The sliders |
| `channel` | Rhythm, Lead | The footswitch; Lead at rest |
| `bright`, `treble_shift`, `bass_shift`, `deep`, `lead_bright` | off, on | The pull switches |
| `eq_mode` | Out, In, Auto | Auto puts the equalizer in with the lead channel |
| `power` | 75 W, 15 W | Both output pairs, or the outer pair alone |
| `input_trim`, `output` | -24 to +24 dB, -60 to +12 dB | The host's level into and out of the circuit |

Rows are appended and never reordered, because a preset addresses them by index.

## Signal path

```
input -> V1A -> tone stack + Volume 1 -> V1B -+------------- 3.3 MΩ || 20 pF -------------+-> V2A -> send
                                              |                                           |
                                              +-> Lead Drive -> V3B -> 270k/68k/1n -> V4A +
return -> V2B -> Master 1 -> equalizer -> long-tailed pair -> two output pairs -> transformer
```

The tone stack hangs on V1A's plate and is solved together with Volume 1, V1B's Miller capacitance and
the two switches. `treble_shift` puts 750 pF beside the 250 pF treble capacitor, and the lead relay
closes it whatever the switch says. `bright` puts 180 pF across the upper part of Volume 1's track.
`bass_shift` gives V1A its full cathode capacitor, 15.47 µF for 0.47 µF, and `deep` does the same at
V2B. `lead_bright` takes the 22 kΩ out of V4A's cathode leg.

Rhythm plays the 3.3 MΩ bridge alone. Lead adds the V3B and V4A path to it at V2A's grid and closes the
switch of Lead Master, a 250 kΩ rheostat that shunts the send.

The equalizer is one linear circuit: five series traps on 50 kΩ sliders between a boost bus and a cut
bus. Its two buses hang from 3.3 kΩ resistors, so a slider's curve depends on the other four. The
transistor stage behind it clips at -14.4 V and +27.8 V about its rest.

The inner pair are 6L6GC in class AB and the outer pair EL34 strapped as triodes behind 150 kΩ stoppers.
The feedback runs from the transformer to the inverter's tail and is solved on the sample it leaves.

## Levels

The [schematic gains](../../foundation/circuits/README.md#schematic-gains), in decibels:

| Channel | 100 Hz | 250 Hz | 1 kHz | 3 kHz | 6 kHz |
| --- | --- | --- | --- | --- | --- |
| Lead | 18.77 | 17.14 | 21.10 | 18.95 | 11.28 |
| Rhythm | -2.65 | -5.00 | -8.51 | -0.50 | 0.57 |

A full-scale sample in the effects loop stands for 3.5 V at the send. `K_OUTPUT_UNITY_GAIN` brings a
-12 dBFS sine of 82 Hz at the default panel out at -6 dBFS, the level every amplifier of the library
rests at.

## Modelling choices

These values are chosen and not read from a drawing.

| Value | Chosen | What would settle it |
| --- | --- | --- |
| The 80 Hz trap's inductor | 1.0 H, which puts 3.3 µF at 88 Hz | A reading of the part |
| The coupling capacitors at V4A, V2A and V2B | 0.047 µF | A photograph of the board |
| Supply nodes C and D | 397 V and 382 V | A voltmeter at both nodes |
| The inverter's low-pass | 30 kHz | The wiring's capacitance |
| The two pairs' shares of the output | 0.6 and 0.4 | The output transformer's windings |
| The presence pot's taper | audio | A reading of the pot |
| The transformer and the supply's sag | 60 Hz, 8 kHz, 0.22 | A sweep and a loaded voltage reading of an amplifier |
| The loudspeaker's impedance | A resonance of 3.5 at 100 Hz and a rise above 1.5 kHz | An impedance sweep of the cabinet in use |

The remaining values come from the 1983 factory drawing and from jrb32's trace of a chassis. No bench
measurement of this amplifier is published, so the module is checked against the arithmetic of the
drawing and not against a recording.

## Not modelled

The spring reverb.

## Dependencies

`circuits`, `core`, `math` and `profile` of the foundation tier. No other node.

## Tests

`tests/nodes/mark2k/test_mark2k/` runs the contract every multi-channel amplifier keeps
(`tests/support/amplifier_contract.hpp`), the levels above, the profiler regions and the golden files
under `tests/nodes/mark2k/goldens/mark2k/`. `tests/nodes/mark2k/benchmark_mark2k.cpp` times a block.

## Parts and sockets

The amplifier implements `ModifiableGear`: it is built on an `AmplifierBench` and has the sockets listed on
[the circuits' page](../../foundation/circuits/README.md). `channel_1` is the Rhythm channel and
`channel_2` the Lead channel. `loop_return` takes the place of V2B, Master 1 and the equalizer together.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
