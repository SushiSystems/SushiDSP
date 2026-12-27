# `modules/nodes/rektifier`, Dual Rektifier and Triple Rektifier

One `AudioNode`, mono in and mono out, registered twice: `sushidsp.dual_rektifier` and
`sushidsp.triple_rektifier`. Both play the three channels and eight modes of the three-channel version of
the amplifier from one panel of thirty-one parameters. The Triple differs behind the inverter: its third
output pair and larger supply sag 25 % less and play 150 W for 100 W, 1.76 dB louder.

The node is `SushiDSP::ChainedAmplifierNode` over `RektifierCircuit`; the panel, the two halves of the loop, the
smoothing and the profiler regions are its own and are described in
[`modules/foundation/core/README.md`](../../foundation/core/README.md). The circuits come from
[`modules/foundation/circuits`](../../foundation/circuits/README.md).

## Panel

Channel `n` is 1, 2 or 3; each has its own nine controls.

| Parameters | Range | What they are |
| --- | --- | --- |
| `channel` | Channel 1, 2, 3 | Channel 3 at rest |
| `ch<n>_gain`, `ch<n>_treble`, `ch<n>_middle`, `ch<n>_bass`, `ch<n>_presence`, `ch<n>_master` | 0 to 1 | The channel's pots |
| `ch1_mode` | Clean, Pushed | |
| `ch2_mode`, `ch3_mode` | Raw, Vintage, Modern | |
| `ch<n>_rectifier` | Silicon, Tube | |
| `ch<n>_power` | Full, 50 W | Every pair of output tubes, or one |
| `power` | Bold, Spongy | The main supply |
| `input_trim`, `output` | dB | The host's level into and out of the circuit |

## Signal path

```
channel 1:    V1a -> tone stack + gain -> V2a -> 3.3 MΩ divider -> V1b -> presence, master
channels 2-3: V1a -> gain -> V2a -> V2b, cold -> V3a -> follower -> tone stack, presence, master
              -> long-tailed pair -> two or three pairs of 6L6GC -> transformer
```

Every mode is a voice of its own with the parts its relays leave in circuit, so changing a mode is a
crossfade between two circuits and not a jump of coefficients.

- Pushed puts 2 nF beside channel 1's treble capacitor and beside the 3.3 MΩ, and a pad behind V1b.
- Raw leaves the gain pot on 2.2 MΩ beside 82 pF. Vintage and Modern put 680 kΩ and 2 nF beside it.
- Vintage closes the 47 kΩ feedback loop and puts the presence pot in it. Modern opens the loop, on
  channel 2 and on channel 3.
- Channel 2 in Raw and channel 3 in Modern have their presence pot in a leg at the treble wiper instead.
  Channel 3 in Modern also has 680 pF for 500 pF at the treble pot.

Channel 2's presence pot is in the feedback in Modern while the loop is open, so there it does nothing.
The amplifier does the same.

## Levels

The [schematic gains](../../foundation/circuits/README.md#schematic-gains), in decibels:

| Voice | 100 Hz | 250 Hz | 1 kHz | 3 kHz | 6 kHz |
| --- | --- | --- | --- | --- | --- |
| Channel 1, Clean | -6.84 | -9.53 | -12.65 | -1.31 | 0.69 |
| Channel 1, Pushed | -2.21 | 1.17 | 0.24 | 4.64 | 5.27 |
| Channel 2, Raw | 11.61 | 13.82 | 11.70 | 13.04 | 7.84 |
| Channel 2, Vintage | 21.86 | 26.89 | 27.39 | 26.51 | 17.94 |
| Channel 3, Modern | 21.80 | 26.72 | 30.42 | 30.52 | 21.77 |

The original's loop stands behind the master, and so does the cut here: a full-scale sample stands for
20 V at the master's wiper. `K_OUTPUT_UNITY_GAIN` brings a -12 dBFS sine of 82 Hz at the Dual's default
panel out at -6 dBFS.

## Modelling choices

These values are chosen and not read from a drawing.

| Value | Chosen | What would settle it |
| --- | --- | --- |
| The four supplies' sag | 0.18, 0.26, 0.30 and 0.40 | The loaded supply voltage at each position |
| The Triple's share of that sag | 0.75 | The same on a Triple |
| An output pair's point | 472 V, -52 V, 4.2 kΩ, 35 mA at idle, 50 W | A bias and idle current reading |
| The power amplifier's gain inside the loop | 19 | The gain with the loop opened |
| The transformer | 60 Hz and 8 kHz | A sweep of the transformer |
| The loudspeaker's impedance | A resonance of 3.5 at 100 Hz and a rise above 1.5 kHz | An impedance sweep of the cabinet in use |

The remaining values come from the schematic of the three-channel Dual.

## Not modelled

The effects loop's own controls, the Solo level and the slave output.

## Dependencies

`circuits`, `core`, `math` and `profile` of the foundation tier. No other node.

## Tests

`tests/nodes/rektifier/test_rektifier/` runs the contract every multi-channel amplifier keeps
(`tests/support/amplifier_contract.hpp`), the levels above, the profiler regions and the golden files
under `tests/nodes/rektifier/goldens/rektifier/`. `tests/nodes/rektifier/benchmark_rektifier.cpp` times a block.

## Parts and sockets

Its parts and its sockets are those of [the Mark VK](../mark5k/README.md), with parts named after this drawing's own
tubes and networks.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
