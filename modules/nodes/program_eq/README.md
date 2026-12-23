# `modules/nodes/program_eq`, Program EQ

One `AudioNode`, mono in and mono out, registered as `sushidsp.program_eq` in the role of a rack
unit. It models a passive program equalizer: one network of resistors, capacitors and a coil that
only ever takes level away, and a clean amplifier behind it that gives the loss back.

The circuit is SushiDSP's own. It follows the idea of the passive equalizers of the 1950s and copies
the schematic, the component values and the name of none of them.

## Parameters

| Parameter | Kind | Start | What it turns |
| --- | --- | --- | --- |
| `low_boost` | 0 to 1 | 0 | 10 kΩ audio track, up to +15.2 dB under the low frequency |
| `low_cut` | 0 to 1 | 0 | 100 kΩ audio track, down to -20.1 dB under it |
| `low_frequency` | Choice | 60 Hz | 20, 30, 60 or 100 Hz, for both low controls |
| `high_boost` | 0 to 1 | 0 | 10 kΩ track, up to +17.6 dB at the high frequency |
| `bandwidth` | 0 to 1 | 0.5 | 2.2 kΩ in series with the coil: sharp at 0, broad at 1 |
| `high_frequency` | Choice | 5 kHz | 3, 4, 5, 8, 10, 12 or 16 kHz, for the boost |
| `high_cut` | 0 to 1 | 0 | 1 kΩ track, a shelf over the cut's frequency |
| `high_cut_frequency` | Choice | 10 kHz | 5, 10 or 20 kHz, for the cut |
| `output` | dB | 0 | -24 to +24 dB after the network |

The names of the choices are in the parameter table (`ParameterDescriptor::choice_names`).

## The network

```
input ──[ 100k low cut ∥ C1 ]──┬──[ 10k high boost ]──┬── output
                               │        │wiper        │
                               │        └─470─[2.2k]─L─C2─┘
                                                      │
                                              [ 1k high cut ]──wiper── C3 ── ground
                                                      │
                                         [ 10k low boost ∥ C4 ]── ground
```

With every control at rest the low cut and the low boost are shorted, the high boost's branch is
shorted at the output end of its track and the high cut's capacitor hangs on the foot, which is then ground. What is left is
10 kΩ over 1 kΩ, a loss of 11, and `K_INSERTION_LOSS` gives it back. The unit is then flat.

| Place | C1, low cut | C4, low boost |
| --- | --- | --- |
| 20 Hz | 68 nF | 1.5 µF |
| 30 Hz | 47 nF | 1.0 µF |
| 60 Hz | 22 nF | 470 nF |
| 100 Hz | 15 nF | 330 nF |

At the frequency on the switch the full boost gives about 12 dB of its 15, and the full cut takes about
18 of its 20.

C1 is about a twentieth of C4 while its track is ten times the boost's, so the cut reaches an octave
higher than the boost. Turned up together, the two cancel at 0 Hz and leave a dip above it: 5.3 dB
at 160 Hz on the 60 Hz place. That dip is why the unit has both controls.

The coil and C2 each have a reactance of 3 kΩ at the high frequency, so the boost's width in octaves
is the same at every place of its switch. At the peak they cancel and the branch is a resistance:
470 Ω, plus up to 2.2 kΩ from the bandwidth control. C3 is 33, 18 or 8.2 nF. The full cut is 3 dB
down where C3 meets the 1 kΩ beside the 10 kΩ, at 5.3, 9.7 and 21.3 kHz.

## How it is solved

`program_eq::Network` stamps the network into a `dk::DkCircuit<5, 0, 1, 1>` of
`modules/foundation/math`: five reactive elements, no nonlinear port, one input and one output. There
is no Newton iteration and nothing to oversample, so the unit adds no latency.

The trapezoidal rule bends the frequency axis: at 48 kHz a peak meant for 16 kHz would sit at 12.4 kHz.
Each element that sets a corner in the treble is scaled so that its own frequency lands where the
circuit has it, the coil and C2 at the high frequency and C3 at its corner. The factor is `x / tan(x)`
with `x = π f / f_s`, and `f / f_s` stops at 0.45. The low elements sit where the axis is straight and
are left alone.

`ProgramEq` moves the tracks once a block, from smoothers with a time constant of 20 ms. A switch
changes capacitors, whose charges mean nothing in the new network, so the unit prepares a second
network at rest and cross-fades into it over 20 ms. A switch turned during a fade is followed when
the fade ends.

A network that has no solution at the host's rate makes `prepare()` log one `ERROR` under
`program_eq` and throw.

## Dependencies

`SushiDSP::sushi_dsp_core` for the node interface, `SushiDSP::sushi_dsp_math` for the solver and the
smoothers, `SushiDSP::sushi_dsp_circuits` for the audio taper and `SushiDSP::sushi_dsp_log`.

## Tests

`tests/nodes/program_eq/`. `test_program_eq_circuit.cpp` holds the response against gains worked out
on paper: the flat rest, both ends of both shelves, the dip, both widths of the peak at all seven
frequencies and the three corners of the cut. `test_program_eq.cpp` holds the node: the level, the
fade of a turned switch, the range of a control and the allocation rule.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
