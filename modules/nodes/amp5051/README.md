# `modules/nodes/amp5051`, 5051

One `AudioNode`, mono in and mono out, registered as `sushidsp.amp5051` with fourteen parameters. It
plays both channels of the amplifier, Rhythm with its Bright and Crunch switches, and Lead.

The node is `SushiDSP::ChainedAmplifierNode` over `Amp5051Circuit`; the panel, the two halves of the loop, the
smoothing and the profiler regions are its own and are described in
[`modules/foundation/core/README.md`](../../foundation/core/README.md). The circuits come from
[`modules/foundation/circuits`](../../foundation/circuits/README.md).

## Panel

| Parameters | Range | What they are |
| --- | --- | --- |
| `pre_gain`, `post_gain` | 0 to 1; dB | The lead channel's two pots |
| `rhythm_pre_gain`, `rhythm_post_gain` | 0 to 1; dB | The rhythm channel's two pots |
| `low`, `mid`, `high` | 0 to 1 | The tone stack both channels share |
| `resonance`, `presence` | 0 to 1 | The two controls in the feedback |
| `channel` | Rhythm, Lead | Lead at rest |
| `bright`, `crunch` | off, on | The rhythm channel's switches |
| `input_trim`, `output` | dB | The host's level into and out of the circuit |

0 dB on a post gain is the pot at noon: 0.15 of the track, an audio taper's half way.

## Signal path

```
input -> V1A -> pre gain (one network per channel) -> V1B -> V2A, cold -> V2B -> V5B
      -> V5A inside its own feedback -> 470 kΩ -> tone stack -> post gain -> follower -> send
return -> V3A -> long-tailed pair -> two pairs of 6L6GC -> transformer
```

V2A stands on a bare 39 kΩ cathode resistor and clips one half of the wave. V5A has 1 MΩ into its grid
and 1 MΩ back from its plate, so it plays with a gain near one and a low output impedance. A 470 kΩ
resistor into 33 kΩ stands between it and the tone stack.

The lead channel's pot has 470 kΩ beside 2.2 nF ahead of it and 1 nF from its top to its wiper. The
rhythm channel has a network of its own in front of a pot of its own; `crunch` bypasses the 470 kΩ, and
`bright` closes the 2.2 MΩ in series with its capacitor. In Rhythm a relay also puts 220 kΩ to ground at
V2A's grid and 22 µF at V1B's cathode.

## Levels

The [schematic gains](../../foundation/circuits/README.md#schematic-gains), in decibels:

| Channel | 100 Hz | 250 Hz | 1 kHz | 3 kHz | 6 kHz |
| --- | --- | --- | --- | --- | --- |
| Lead | 27.75 | 33.11 | 41.04 | 38.84 | 28.26 |

The two parts that set the noise floor of this channel are the ones around V5A. Read as a divider, its
plate-to-grid 1 MΩ makes the channel 19.5 dB louder than the circuit; without the 470 kΩ in front of the
tone stack it is a further 17.9 dB louder.
`TheLeadChannelAmplifiesAsMuchAsItsSchematic` holds both.

A full-scale sample in the effects loop stands for 5 V at the send. `K_OUTPUT_UNITY_GAIN` brings a
-12 dBFS sine of 82 Hz at the default panel out at -6 dBFS.

## Modelling choices

These values are chosen and not read from a drawing.

| Value | Chosen | What would settle it |
| --- | --- | --- |
| The rest state of relay K1 | closed in Rhythm | A meter across the relay on either channel |
| The supply of every triode | 340 V | A voltmeter at the preamp's nodes |
| The inverter's low-pass | 25 kHz, from 100 pF and the output tubes' grids | The wiring's capacitance |
| The power amplifier's gain inside the loop | 20 | The gain with the loop opened |
| The transformer and the supply's sag | 60 Hz, 8 kHz, 0.2 | A sweep and a loaded voltage reading of an amplifier |
| The loudspeaker's impedance | A resonance of 3.5 at 100 Hz and a rise above 1.5 kHz | An impedance sweep of the cabinet in use |

The remaining values come from the factory schematic. No bench measurement is published.

## Not modelled

The low-gain input jack.

## Dependencies

`circuits`, `core`, `math` and `profile` of the foundation tier. No other node.

## Tests

`tests/nodes/amp5051/test_amp5051/` runs the contract every multi-channel amplifier keeps
(`tests/support/amplifier_contract.hpp`), the levels above, the profiler regions and the golden files
under `tests/nodes/amp5051/goldens/amp5051/`. `tests/nodes/amp5051/benchmark_amp5051.cpp` times a block.

## Parts and sockets

The amplifier implements `ModifiableGear`: it is built on an `AmplifierBench` and has the sockets listed on
[the circuits' page](../../foundation/circuits/README.md). `channel_1` is the Rhythm channel and
`channel_2` the Lead channel.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
