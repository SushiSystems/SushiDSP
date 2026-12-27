# `modules/foundation/circuits`

Circuit blocks: networks solved whole, tone stacks, the slider equaliser, the speaker feedback, the clamp,
the tube stages, the device models, the chain a multi-channel amplifier is built from, and the bench on which
a person's parts and programs take the place of the drawing's.

## Owns

- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/audio_taper_pot.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/circuits_log_category.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/diode_clipped_network.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/fmv_tone_stack.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/graphic_equalizer.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/linear_network.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/output_safety_clamp.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/power_amp_feedback.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/potentiometer_taper.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/slider_bus_equalizer.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/speaker_feedback_loop.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stepped_network.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/amplifier/amplifier_chain.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/amplifier/amplifier_inserts.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/amplifier/drawn_triode.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/amplifier/fitted_parts.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/amplifier/gear_bench.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/amplifier/panel_stage.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/amplifier/panel_stage_selector.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/amplifier/power_amplifier.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/amplifier/power_tube_change.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/amplifier/program_knobs.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/amplifier/program_slot.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/amplifier/program_stage.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/models/diode_kind.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/models/koren_triode.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/models/pentode_el34.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/models/power_tube_kind.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/models/silicon_diode.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/models/soft_transition.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/models/tabulated_soft_transition.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/models/triode12_ax7.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/models/triode_kind.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/networks/absent_parts.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/networks/coupled_divider.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/networks/first_order_impedance.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/networks/gain_control.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/networks/loaded_tone_stack.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/networks/master_control.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/networks/series_impedance.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/antiderivative_antialiaser.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/cathode_follower.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/conducting_grid.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/grid_conduction_law.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/long_tailed_pair.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/long_tailed_pair_circuit.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/miller_input_capacitance.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/output_transformer_stage.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/pentode_stage.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/phase_inverter_presets.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/plate_feedback_triode_stage.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/plate_swing.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/power_supply_sag_stage.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/power_tube_presets.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/resonance_control.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/triode_operating_point.hpp`
- `modules/foundation/circuits/include/SushiDSP/foundation/circuits/stages/triode_stage.hpp`

## Depends on

`core`, `math` and `log` (same tier). From `core` it takes the node descriptor, the counters and the types a
person's changes come in.

## Failures

`SteppedNetwork`, and with it every network built on it, and `FmvToneStack` derive their DK matrices
in the constructor. A derivation that
fails writes one `ERROR` under `K_CIRCUITS_LOG_CATEGORY` naming the rate and throws
`std::runtime_error`, in a release build as in a debug one.

## An amplifier with several channels

| Block | What it is |
| --- | --- |
| `PanelStage` | One channel, or whatever else the panel's switches exchange: knobs, switches, a block of samples |
| `PanelStageSelector` | Holds the stages a selector chooses between and fades from one to the next; only the sounding one runs |
| `PowerAmplifier` | The phase inverter, the output pairs, the transformer, the supply and the feedback around them |
| `AmplifierChain` | Selector, effects loop, selector and power amplifier in one oversampled region |

`ChainedAmplifierNode` in [`core`](../core/README.md) puts such a chain behind the node interface.

A channel is made of stages and of the networks between them. A stage (`BiasedTriodeStage`,
`PlateFeedbackTriodeStage`) takes its resistors and its supply, solves its own resting point on the Koren
law with `solve_triode_operating_point()` and gives the voltage of its unloaded plate. A network
(`GainControl`, `CoupledDivider`, `LoadedToneStack`, `MasterControl`) takes the impedance of the plate
that drives it (`FirstOrderImpedance`, higher below the corner of a cathode bypass than above it) and the
capacitance of the grid behind it, and is solved as one linear circuit by the DK method. That
capacitance follows the gain of the loaded stage, so `BiasedTriodeComponents` names what the plate drives.
Both figures depend on the cathode bypass: a stage whose bypass a switch moves needs one network per
position. The loss between two stages is that of the parts on the drawing, and no constant stands for it.
A part an amplifier leaves out is 0 in the network's component struct.

`LinearNetwork` solves a netlist without a nonlinear part, and `DiodeClippedNetwork` one with a string of
diodes in it. Both move their pots through `SteppedNetwork`.

`SpeakerFeedbackLoop` solves the feedback on the sample it leaves. The loop gain of a power amplifier is
several times one, and a loop closed on the previous sample rings at that gain.

## Parts and sockets

A product is built on a bench, which holds what a person changed. `GearBench` hands out parts and programs;
`AmplifierBench` adds the sockets every amplifier has. A constructor asks the bench for each stage and each
network by the name it has on the drawing:

```cpp
v1a_(bench.build<BiasedTriodeStage>("V1A", drawn))
```

`fitted()` passes every component of the struct over the bench, so the stage gets the drawing's value times
the person's ratio, and the bench notes the part under an id such as `v1a.plate_resistor`. What was asked for is
the list a workshop shows. A component that is 0 stands for a part the amplifier lacks and is not noted. An unchanged
part keeps the drawing's value to the last bit.

`GearBench::program()` returns the program in a socket, or nothing, and notes the socket. A `ProgramStage` is
a `PanelStage`, so a selector fades to it as to a stock channel; a `ProgramSlot` holds one where nothing
stands in the stock gear.

| Socket | Takes the place of | Receives, for the program's 1.0 | Returns, for the program's 1.0 |
| --- | --- | --- | --- |
| `input` | Nothing; in front of the preamp | One volt at the jack | One volt |
| `preamp` | Every channel | One volt at the jack | The loop's full scale |
| `channel_1`, `channel_2`, ... | One channel | One volt at the jack | The loop's full scale |
| `send` | Nothing; behind the preamp | The loop's full scale | The same |
| `loop_return` | What stands between the loop and the phase inverter | The loop's full scale | The same |
| `power_amp` | The power amplifier | The loop's full scale | `PowerAmplifier::K_FULL_CLIP_UNITS` |
| `output` | Nothing; behind the power amplifier | `K_FULL_CLIP_UNITS` | The same |

With a program in `preamp` the channels are not built, so their sockets and their parts are not offered.
`ProgramKnobs` turns the program's knobs with the panel's. A knob `gain` follows `ch2_gain` while the selector
stands on the second channel, or `gain` where the panel has no such row, over the range the program names. A
program that breaks off, or hands out a number that is not finite, is silent from then on and sets the flag
`GearBench::stopped()` hands out.

`DrawnTriode` serves a stage whose curve was measured and not solved. It scales the measured figures by what
the Koren law says of the changed circuit over the drawn one, so an unchanged stage is the measured one.

## The triodes

`triode_figures()` gives the figures of each `TriodeKind`. The current is

```
E1 = Vp / Kp * ln(1 + exp(Kp * (1 / mu + Vg / sqrt(Kvb + Vp^2))))
Ip = 2 * E1^Ex / Kg1        for E1 > 0
```

| Kind | mu | Ex | Kg1 | Kp | Kvb | Cgk, pF | Cgp, pF |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 12AX7 | 100 | 1.4 | 1060 | 600 | 300 | 1.6 | 1.7 |
| 5751 | 70 | 1.1 | 1406.4 | 500 | 3000 | 1.4 | 1.4 |
| 12AT7 | 66 | 1.1 | 382.13 | 300 | 3000 | 2.2 | 1.5 |
| 12AY7 | 40 | 1.4 | 2197.3 | 600 | 3000 | 1.3 | 1.3 |
| 12AU7 | 21.5 | 1.3 | 1180 | 84 | 300 | 1.6 | 1.5 |

The 12AX7 and the 12AU7 are Koren's own. The other three are fitted to the data sheets' operating points
below, and the tests hold every kind but the 12AX7 to them within 15 %. Koren's 12AX7 draws 0.79 of the sheet's
current at 250 V; it stays, since every amplifier here is matched with it.

| Kind | Plate, grid | Current | Transconductance | Plate resistance |
| --- | --- | --- | --- | --- |
| 12AX7 | 250 V, -2 V | 1.2 mA | 1.6 mA/V | 62.5 kΩ |
| 5751 | 250 V, -3 V | 1.0 mA | 1.2 mA/V | 58 kΩ |
| 5751 | 100 V, -1 V | 0.8 mA | 1.2 mA/V | 58 kΩ |
| 12AT7 | 250 V, -2 V | 10 mA | 5.5 mA/V | 10.9 kΩ |
| 12AT7 | 100 V, -1 V | 3.7 mA | 4.0 mA/V | 15 kΩ |
| 12AY7 | 250 V, -4 V | 3.0 mA | 1.75 mA/V | 22.8 kΩ |
| 12AU7 | 250 V, -8.5 V | 10.5 mA | 2.2 mA/V | 7.7 kΩ |
| 12AU7 | 100 V, 0 V | 11.8 mA | 3.1 mA/V | 6.25 kΩ |

## The power tubes

The output stages of this library are fitted to an amplifier with its own tubes in it. `with_power_tubes()`
keeps that fit and moves it by the ratio between two kinds of tube, which `power_tube_figures()` gives. Above
cut-off a pentode's current follows `I = P * (Vg1 + Vg2 / mu)^1.5`, and one row of a data sheet at 250 V on
plate and screen fixes `P`.

| Kind | Grid | Current | Screen mu |
| --- | --- | --- | --- |
| EL34 | -12.2 V | 100 mA | 11 |
| 6L6GC | -14 V | 72 mA | 8 |
| KT88 | -15 V | 140 mA | 8 |
| 6550 | -14 V | 140 mA | 8 |
| 6V6GT | -12.5 V | 45 mA | 9.8 |

The screen supply and the idle current of 35 mA stay the drawing's, as a technician biases a new pair. The
gain follows the transconductance at that point and the swing towards the supply follows the current the tube
can draw. The swing towards the bottom shrinks with a weaker tube and never grows, because the load line ends at
the knee. A bias ratio over 1 is a colder pair, and the coldest leaves half a volt of drive.

## The diodes

`DiodeKind` names what a clipper is fitted with; `diode_of()` returns the `SiliconDiode` of each.

| Kind | Is | n |
| --- | --- | --- |
| 1N914 | 2.52 nA | 1.752 |
| 1N4007 | 7.02767 nA | 1.80803 |
| 1N34A, germanium | 200 nA | 1.3 |
| Red LED | 9.3e-19 A | 1.9 |

## Schematic gains

The amplifiers drawn from a schematic are held to it by a table of gains in their README. The figures come
from a nodal solution of the whole preamp at once, with a small-signal 12AX7 on the Koren law, every coupling
capacitor, every pot at the panel's default and a 10 kΩ pickup. That solution shares no code with the node,
which cuts the circuit at each plate and solves the parts in turn. The gains are decibels from the input's
volts to the loop's samples, and the tests hold the node to them within 0.75 dB.

## Notes cited from the source

A comment in this module's files states one invariant and names this file. The reasoning
behind each invariant follows, under the name of the file that cites it.

### `modules/foundation/circuits/include/SushiDSP/foundation/circuits/models/pentode_el34.hpp`

`current_and_jacobian` clamps the screen voltage at `K_SCREEN_FLOOR_VOLTS` before dividing by it.
Below the floor the voltage the model sees does not vary with `v[1]`, so the whole Vg2k column
of the Jacobian is zero there. The clamp makes that column one-sided at exactly
`v[1] == K_SCREEN_FLOOR_VOLTS`: the derivative reported at that point is the right-hand one, the
unclamped column, while the left-hand one is zero. A 1 mV screen supply is nonphysical, so no
operating point sits on that seam. The clamp exists only to keep `vg1k / vg2k` finite for a solver
that wanders there.

The plate and screen laws raise E1 and z to `kx - 1`. Since `kx > 1`, both powers vanish
continuously as their arguments reach zero. The two `max(0, .)` clamps are therefore C1 and not
slope discontinuities, and the single guard on each power carries its whole branch, current and
derivative alike.

### `modules/foundation/circuits/include/SushiDSP/foundation/circuits/models/silicon_diode.hpp`

The defaults (Is = 2.52 nA, n = 1.752, Vt = 0.025864 V) match the 1N914 small-signal diode as
modelled in `docs/reference/spice/models/d1n914.sub`. `current()` and `jacobian()` implement

```
n*Vt  = ideality_factor * thermal_voltage_volts
i(v)  = Is * (exp(v / (n*Vt)) - 1)
di/dv = (Is / (n*Vt)) * exp(v / (n*Vt))
```

A Newton-Raphson solver can overshoot far past any physically meaningful diode voltage, and
`exp()` of a large argument overflows to `inf`. The exponent argument is clamped to +-40, which
puts `v_max = 40*n*Vt` near 1.81 V for the 1N914 defaults; no silicon diode in a guitar circuit
sits above that voltage. Clamping the exponent alone would break C^1 continuity at the knee, so
beyond either knee the model switches to the Shockley law's own tangent line there:
`i(v) = i(k) + jacobian(k) * (v - k)` with `jacobian(v) = jacobian(k)`, taking `k = +v_max` above
the upper knee and `k = -v_max` below the lower one. The result is C^1 everywhere, finite
everywhere, and identical to the Shockley law for `|v| <= v_max`.

The two tangents are not each other's mirror image, and must not be. The reverse tangent continues
a diode that is not conducting, so it carries -Is and a conductance of `(Is/(n*Vt))*exp(-40)`,
while the forward one carries hundreds of megamperes per volt. Mirroring the forward tangent put a
step from -2.5 nA to -593 MA at the lower knee (phase 7 step 3 C2).

A DK solver wants the current and its derivative at the same voltage, so `current_and_jacobian()`
carries the law and `current()` and `jacobian()` forward to it.

`current_and_antiderivative()` is piecewise with `current_and_jacobian()` by construction. The
Shockley branch integrates to `Is*(n*Vt*exp(v/(n*Vt)) - v)`, and beyond either knee the tangent
line integrates to the quadratic matched to it in value there, so the antiderivative is C^1
wherever the current is C^0. Its constant of integration is the Shockley branch's own and cancels
in any difference of two evaluations, which is the only way antiderivative antialiasing reads it
(`2026-08-26-aaa-audio-quality-design.md`,
Model corrections phase 7 step 3 C2). An antiparallel pair wants both quantities at both polarities, so
pairing them costs one exponential per side where separate calls would cost two, exactly as
`current_and_jacobian()` pairs the Newton quantities.

### `modules/foundation/circuits/include/SushiDSP/foundation/circuits/models/soft_transition.hpp`

`softplus_and_logistic` returns `t` itself for `t >= 30`. `ln(1 + exp(t)) - t` is 9.24e-14 at
`t = 30` and falls from there, so the linear branch is exact to double precision and keeps
`exp(t)` away from its overflow near 709.

### `modules/foundation/circuits/include/SushiDSP/foundation/circuits/models/tabulated_soft_transition.hpp`

The grid solves of the tube stages and the antialiaser read softplus from a table of quintics, eight to a
unit of the argument. Neighbours meet in value, slope and curvature, so the error is `h^6 / 46080` times the
largest sixth derivative, 2e-11 at a spacing of 1/8. The slope comes from the same polynomial, which keeps
Newton quadratic. The table is a compile-time constant, so no object depends on when it is built.

The closed form costs one `exp` and one `log1p` per call. With it `TriodeStage` took 72 to 84 ns a sample and
with the table 44 to 47 ns, medians of release builds on a Ryzen 7600X.

### `modules/foundation/circuits/source/fmv_tone_stack.cpp`

The treble pot's a-to-wiper section grows as the knob closes, so its DK position is one minus the
panel position. The bass and middle controls are rheostats: the wiper carries the section's
current, and the dead wiper-to-b section stamps nothing because its two terminals are one node.

### `modules/foundation/circuits/source/stages/conducting_grid.cpp`

`TriodeStage` and `PentodeStage` hold one `ConductingGrid` each and add the plate. With every branch current leaving the node and Vg referenced
to the cathode, Kirchhoff's current law reads

```
(Vg - Vk - Vin) / Rs + (Vg - Vk) / Rg + IG0 * softplus((Vg - VGAMMA) / VTG) = 0
```

The residual is convex and increasing in Vg, so Newton converges from either side. The two grid
bounds handed to the solver mark where the plate ceiling has already saturated.

A solve ends on a step of at most 1e-4 V. The residual's curvature is at most IG0 / (4 VTG²) and its
slope at least 1 / Rs, so the root is then nearer than Rs · IG0 · 1e-8 / (8 VTG²), 4e-8 V for a 12AX7 behind
670 kΩ, which is under the float spacing of the source voltage.

`root_stays_on_bound` skips the solve when the warm start sits on a bound and would stay there.
Newton's first step from a bound leaves the iterate on it whenever the residual there has the sign
that points past the bound. The conduction current is never negative, which settles the cutoff
bound from the linear part alone, and at the conduction bound softplus equals its argument.

### `modules/foundation/circuits/source/stages/plate_feedback_triode_stage.cpp`

The feedback adds the plate's tanh to the residual, so it rises steeply near rest and runs almost flat
towards both ends of the swing. A Newton step from one flat end lands on the other. The solve
therefore holds the bracket its trials have drawn, and halves that bracket when a step turns back
without being half as long as the one before. A step past a bound of the grid lands on the bound,
where the solve ends when the residual points further out.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
