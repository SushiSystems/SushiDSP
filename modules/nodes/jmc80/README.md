# `modules/nodes/jmc80`, JMC 80

One `AudioNode`, mono in and mono out, registered as `sushidsp.jmc80` with nine parameters:
preamp, master, bass, middle, treble, presence, input trim, output and input. The input is the jack the
guitar is in, High or Low. `Jmc80` is a `ChainedAmplifierNode` over `Jmc80Circuit`: the preamp behind each
jack is a `WholePreamp`, and the power amplifier and the master section are the open-loop ones of
[`circuits`](../../foundation/circuits/README.md). Cabinet convolution is
not part of this node; a rig that wants one places the standalone `sushidsp.cabinet` node
after this one (see [`modules/nodes/cabinet/README.md`](../cabinet/README.md)).

Intent and the phase rulings live in
[`docs/design/SUSHIDSP/AMPLIFIERS.md`](../../../docs/design/SUSHIDSP/AMPLIFIERS.md); the plate-swing change this file
describes is specified in
the triode plate swing design spec in the version history.
The component values come from the `jmc_*` SPICE decks under
[`docs/reference/spice/`](../../../docs/reference/spice/). This file records what the code in this
directory does.

## Which amp

The JMC 80, the master-volume 100 W head: bright cap, V1a into the preamp pot, V1b as the cold
clipper, the FMV tone stack, V2a, a phase inverter, an EL34 pair, output transformer, supply
sag, presence. There is no design dossier for it. Its facts are the six `jmc_*` SPICE decks and
this module's own constants, so several blocks below are approximations rather than transcribed
networks, and each one says so.

## The two inputs

The amplifier has one channel behind two jacks. High plays V1a into the preamp pot. Low goes past V1a:
the signal enters behind its coupling capacitor and reaches the same pot through 470 kΩ beside 470 pF, so
the pot, V1b and everything after them are the same and one gain stage is missing. The model gives each jack
its own V1b, tone stack and V2a, of which one set runs, so changing the jack fades one preamp out and the
other in.

`Jmc80Parts::HighInput` is the path the rest of this file describes, and its golden files hold it to the
sample. `Jmc80Parts::LowInput` solves its network with the pot as a real divider, 1 nF from its top to its
wiper. It does not carry the ceiling of 1/16, `K_PREAMP_POT_MAX_ATTENUATION`, of the High path.

## The stages and their plate swings

Every triode runs on `TriodeStage`'s six-argument constructor. The bias and swing figures come
from the Koren 12AX7 model in `modules/foundation/circuits/include/SushiDSP/foundation/circuits/models/triode12_ax7.hpp` solved on each
block's own load line at B+ 360 V: the idle point from `Vk = Rk·Ia` with the grid at DC ground,
and the plate bottom from `Va = 360 − Ra·Ia` at `Vgk = 0` with the cathode held at its idle
voltage.

| Stage | Deck | Ra | Rk | Ia | Vk | Va | Va at Vgk = 0 | `PlateSwing` (supply, bottom) |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| V1a | `jmc_v1a` | 100 kΩ | 2.7 kΩ (bypassed) | 0.855584 mA | 2.310076 V | 274.441625 V | 120.747068 V | 85.558375 V, 153.694557 V |
| V1b cold clipper | `jmc_v1b_cold` | 100 kΩ | 10 kΩ (unbypassed) | 0.340132 mA | 3.401321 V | 325.986790 V | 121.553151 V | 34.013210 V, 204.433638 V |
| V2a | `jmc_cf` | 100 kΩ | 820 Ω (bypassed) | 1.519346 mA | 1.245863 V | 208.065440 V | 119.960758 V | 151.934560 V, 88.104683 V |
| Phase inverter | `jmc_ltp`, grid leaks to the tail junction | 82 kΩ | 470 Ω + 10 kΩ shared tail | 1.431927 mA | Vgk −1.346012 V (cathodes at 29.984558 V) | 242.581959 V | Vpk 212.597400 → 123.049256 V | 117.418041 V, 89.548144 V |

The two LTP halves share the tail. The JMC 80 returns both grid leaks to the junction of the 470 Ω
and the 10 kΩ, so each grid sits at the 10 kΩ's top and Vgk is the drop across the 470 Ω alone,
−2·Ia·470; the `jmc_ltp` deck grounds them (`Rg1 g1-0`, `Rg2 g2-0`), which had the pair
self-biasing against the whole 10.47 kΩ at 0.187584 mA, Vgk −3.928 V, and left its plate
15.38 V from the supply. Re-solved on the JMC 80's wiring the pair draws 1.432 mA per half and its
plate sits 117.4 V under the supply; the headroom toward the supply is `Ia·Ra`, the plate's own
travel to B+, and the 147.4 V the phase 11 diagnosis printed for this point was B+ − Vpk, which adds
the 30 V cathode to it. The cathode bias each stage carries replaces the single −1.5 V the module
used for all four before phase 10; that number matched no block's DC point.

## Derived factors that are not stage constants

- **The gains of `K_V1A`, `K_V1B` and `K_V2A`: 55.432497, 7.774305, 67.001549.** Each is the Koren
  Jacobian at the stage's own idle point above: `µ·R_a/(r_a + R_a)` for the two bypassed
  cathodes (V1a gm 1.5025 mA/V, r_a 58.465 kΩ, µ 87.84; V2a gm 2.2682 mA/V, r_a 41.923 kΩ,
  µ 95.09), and `µ·R_a/(r_a + R_a + (µ + 1)·R_k)` for V1b's unbypassed 10 kΩ (gm 0.6812 mA/V,
  r_a 115.768 kΩ, µ 78.86), the cold clipper's 17.8 dB against the 35.6 dB the module gave it
  until phase 11 part 2; `jmc_v1b_cold`'s own AC sweep reads +16.89 dB at 1 kHz. The Miller pole on
  each driven grid reads its stage's gain, so V1b's corner moves from 13.8 kHz to 60.0 kHz
  and V2a's to 12.5 kHz, the inverter's from 31.0 to 13.4 kHz.
- **The inverter's `input_degeneration`, 1.888775, divided into the inverter's input.** The inverter is
  a long-tailed pair, so its shared cathode follows the driven grid. The other triode's cathode
  presents `(r_a + R_a)/(µ + 1)` = 125055.615/95.443529 = 1310.2577 Ω in parallel with the tail,
  so the grid-to-cathode signal is the input over `1 + R_tail/(R_tail + that)` =
  1 + 10470/(10470 + 1310.2577). µ is 94.443529 = gm·r_a from the Koren Jacobian at the idle
  point above, with gm 2.193524 mA/V and r_a 43055.615 Ω. R_tail is the 10.47 kΩ both cathodes
  share, `jmc_ltp`'s 470 Ω and 10 kΩ in series to ground, both in the tail, so neither goes in
  the shunt branch. The undriven grid's return to the same junction is not in the factor; it
  keeps the plain form the 5051's pair uses.
- **`K_TRIODE12_AX7_INVERTER82K_PLATE.gain`, 61.927402.** One triode's full load-line gain,
  `µ·R_a/(r_a + R_a)` = 94.443529 × 82000/125055.615. It is the whole single-triode gain: the
  pair's split already lives in the degeneration factor, and halving it here would count that
  split twice. It was 22.426327 on the deck's grounded grid leaks and 40 in phase 7 step 1.
- **`K_TREBLE_PEAKER_DIVIDER`, 0.680272, with a 3.34635 dB shelf at 873.541 Hz.** The JMC 80 feeds
  V1b's grid through a 470 kΩ resistor bypassed by 470 pF, into a 1 MΩ grid leak
  (`jmc_v1b_cold`). At mid frequencies that is 1 M/(470 k + 1 M); the 470 pF puts a zero at
  1/(2π·470k·470p) = 720.484 Hz and the network's pole at 1.47 times that, 1059.112 Hz, so the
  divider returns to unity over the top end. The shelf's corner is the geometric mean of the two.
- **`K_TONE_STACK_INSERTION_LOSS`, 0.4030488.** The passive JMC 80 stack loses 7.8928 dB at 1 kHz with
  all three controls at 0.5, measured here on `FmvToneStack(K_JMC80_TONE_STACK)` and matching the
  −7.84 dB `jmc_fmv`'s own sweep reads. The loss belongs to the passive stack; `JmcToneStack`'s
  three biquads are unity at flat and do not carry it, so it is applied at the stack's output. It
  goes away when `FmvToneStack` replaces `JmcToneStack`.

## What is approximated rather than transcribed

- **The stage gains are small-signal figures at the idle point.** Each is the Koren Jacobian
  on its load line, so a stage's gain does not move with its plate current as the real tube's
  does; phase 7 step 4 replaces them stage by stage with a DK solve. V1b's cathode is unbypassed, so its
  grid-to-cathode window is wider than |Vk| by the cathode's own signal, and the model, like the
  5051's V2A, does not widen it.
- **The phase inverter is one triode**, with the pair's tail degeneration divided into its input.
  A JMC 80's inverter is the long-tailed pair `jmc_ltp` describes; the plate swing above is the
  driven half's, and the second half's plate is not in the model at all.
- **The treble peaker's shelf is a Q 0.707 biquad** where the network has one zero and one pole
  1.47 apart. Over 3.34635 dB the shape error is small, but the transition is second-order where
  the circuit's is first.
- **The plate bottom is solved with the cathode pinned at its idle voltage.** For V1a, V2a and
  the inverter that is what the bypass capacitor or the tail does anyway. V1b is the exception:
  its 10 kΩ cathode is unbypassed, so the real cathode rises with the plate current and the true
  bottom sits above the 121.553151 V in the table.
- **The tone stack is three biquads.** `JmcToneStack` shapes with a low shelf, a peak and a high
  shelf, and its flat insertion loss is carried as the constant above rather than by the network.
  Its shape through the mids is not the FMV stack's: part 1's Task 4 measured it 6.35 / 8.68 /
  15.93 dB above `FmvToneStack` at MID 0.1 / 0.5 / 0.9.
- **The Miller grid poles use a common 100 kΩ source impedance** for all three driven grids. The
  section "The common plate load" below gives the real source impedance at each grid and the
  direction of the error.
- **The EL34 bias mismatch is an input-referred 0.24 V grid offset** on the second tube. It was
  0.03 V in the model volts of the bias-referenced `PentodeStage`, which could not express it
  as a cathode voltage; through the 0.125 grid scale that stage needed, that is 0.24 real volts,
  and the number was carried over rather than re-derived. The volt-true stage can express a bias
  difference directly, and the module still does not.

## Level staging

No scalar stands between the stages to keep a grid inside its solver bound. `K_PREAMP_POT_MAX_ATTENUATION` stays because it is the preamp pot,
and `transformer_units_per_plate_volt()` stays as the output trim from the EL34 plates to the
transformer's units: the pair's full swing, `K_EL34`'s two headrooms summed (305.778 V), lands at
the 2.0 the transformer stage received at full clip before phase 11 part 2 (2 × 20 model volts × 0.05),
so the transformer and the sag stage see the range they were calibrated for. What replaced the
staging is not staging: the inverter's `input_degeneration` is the pair's own tail feedback, derived
above.

## The EL34 pair

`K_EL34` (`jmc80_power.cpp`) is the Philips EL34
datasheet's operating point for the tube in the JMC 80's arrangement, and every one of its fields
is that row or the deck. The January 1969 sheet's page 3, "Class B, two tubes in push-pull",
first column: grid No. 2 series resistor 1000 Ω, Vg1 −38 V, Vb 425 V, Va 420 V, Ia 2 × 30 mA at
zero signal and 2 × 120 mA at full, Raa 3.4 kΩ, Vi 27 Vrms, Wo 55 W. That is the JMC 80's power
stage as `jmc_pp_ot_nfb` draws it, 1 kΩ screen stoppers off the plate supply, −38 V fixed bias,
220 kΩ grid leaks, 5.6 kΩ grid stoppers, a 3.4 kΩ primary, with the datasheet's supply in
place of the deck's 360 V, which the deck's README calls the phase 7 step 1 brief's figure.

| Field | Value | From |
| --- | --- | --- |
| `cathode_bias_volts` | −38 V | the row's Vg1; the grid conducts 38 V above rest, and the row's 27 Vrms drive (38.2 V peak) says full output is reached exactly there |
| `plate_swing.headroom_to_supply_volts` | 25.5 V | Ia0·R_L = 30 mA × 850 Ω, the cut-off tube's travel; R_L is Raa/4, one tube's load with the other cut off |
| `plate_swing.headroom_to_bottom_volts` | 280.2777 V | √(2·Wo·Raa)/2 − 25.5 = 305.7777 − 25.5, the plate's peak swing at 55 W into 3.4 kΩ less the idle drop; the 359.7 mA peak this implies averages 114.5 mA over a half-sine, against the row's 2 × 120 mA at full signal |
| `gain` | 6.882361 | gm·(R_L ∥ Ri) at 30 mA: the quick-reference 12.5 mA/V at 100 mA scaled by (30/100)^⅓ = 8.3679 mA/V, Ri 17 kΩ at 100 mA scaled by (100/30)^⅓ = 25.4 kΩ; the class A point at 70 mA (11 mA/V, 20 kΩ) gives 6.830539 |
| `source_resistance_ohms` | 33831.9 Ω | (82 kΩ ∥ 43.056 kΩ) + 5.6 kΩ: the corrected inverter's plate impedance and the deck's grid stopper |
| `grid_leak_resistance_ohms` | 220 kΩ | the deck's grid leaks |
| `grid_conduction` | IG0 1 µA, VGAMMA 0.5 V, VTG 0.15 V | `el34_koren.sub` through `PentodeEL34`, the corpus's grid law |

The pair's composite, *a*(u) − *b*(−u), one EL34 per half, is odd in the drive while both grids are inside
their windows and reaches ±305.8 V: the conducting tube's 280 V and the cut-off tube's 25.5 V.
The cut-off side saturates at 25.5/6.88 = 3.7 V of grid drive, which is the class-AB handover; past
it one tube carries the signal alone. The repository's Koren EL34 fit reads gm 5.61 mA/V and
Ip 40.7 mA at this point, against the datasheet's 30 mA and the 8.37 mA/V scaled from its printed
transconductance, so the preset takes the datasheet and not the fit; the design's phase 7 step 2 section
already records that fit as running hot. The −20 V, gain 8, ceiling 20 preset the module carried
until phase 11 part 2 had been fitted to the golden files with no operating point behind it.

The V1b → V2a link is at unity, because neither the `jmc_*` decks nor the FMV sweep gives it a
divider. V1b's plate reaches V2a's grid through a coupling cap alone.

## Grid excursions at the default setting

Peak |Vg − Vk| per stage after 188 blocks of 256 at 48 kHz, default knobs, a −12 dBFS 82 Hz sine,
measured 2026-09-07. These are measurements, not assertions; no test pins them.

| Stage | Peak grid excursion |
| --- | --- |
| V1a | 0.2655 V |
| V1b | 0.2741 V |
| V2a | 0.8480 V |
| Phase inverter | 18.9606 V |

V1a, V1b and V2a stay below the 0.5 V knee of the Norman grid law `TriodeStage` carries since
Phase 11 (the grid knee antialiasing design spec in the version history §3), V2a because V1b
now drives it at the cold clipper's 7.77 rather than 60. The inverter's grid travels 19.0 V,
where it travelled 63.6 V against the deck-biased pair's 15.38 V plate ceiling: with 117.4 V of
headroom the pair's ceiling is reached at a fifth of the drive it took before, and the grid's
10 kΩ source still drives the 150 kΩ conducting slope of the law, so the grid follows the source
and the plate ceiling does the clipping. Nothing holds a grid short of its plate ceiling; the
4.136 V solver fence went with the Shockley knee.

At silence the amp is silent: 2 s of an all-zero input renders an output whose peak and DC mean
over the last 0.5 s are both exactly 0, at the default setting and at preamp 0.0 alike.

## Acceptance figures

Measured 2026-09-07, all at 48 kHz with a 256-frame block:

- **A clean end exists.** Preamp 0.01 (the first position that passes signal;
  at 0 the pot passes exactly nothing), −40 dBFS 1 kHz: THD 0.174 %.
- **THD does not fall as the knob rises.** At a 0.2 input: 6.113 % at preamp 0.02, 19.754 % at
  0.1, then 33.207, 38.318, 40.526, 41.596, 42.162, 42.483, 42.677, 42.800 and 42.881 % at 1.0.
  On the deck-biased inverter and V1b at 60 the same sweep read 16.2 % at 0.02 and 42.7 % at
  0.1: the knob now has a travel.
- **Default settings peak at −6.0000 dBFS** for a −12 dBFS 82 Hz sine.
- **The output tracks its input.** At preamp 0.02, a 0.01 input peaks at 0.007612 and a 0.251
  input at 0.123296, a factor of 16.2 where it was 5.95.

## Known issue: the alias floor

No test holds the alias-floor bound while the issue is open. The amp measures −23.4 dB at preamp 1.0 and −12 dBFS, against
−43.4 dB before phase 10 removed the level staging. Every stage clips at the level its own circuit
puts it at, every stage's composite transfer is antialiased (phase 11 part 4, `AntialiasedTransfer`),
and what the 8× region still folds is the 19th harmonic the later stages make of the clipped
waveform they receive. The −33.8 dB bound stands and is not relaxed.

Measured through `measure::alias_floor()` at −12 dBFS, in the order the chain changed:

| Build | Preamp 0.5 | Preamp 1.0 | Preamp 0.02 |
| --- | --- | --- | --- |
| Shockley knee (phase 10) | −18.4 dB | −6.7 dB | −24.4 dB |
| Norman grid law (phase 11 part 1) | −11.2 dB | −15.1 dB | −24.6 dB |
| Volt-true EL34 pair, cold clipper at 7.77, inverter at its JMC 80 bias (phase 11 part 2) | −16.3 dB | −13.4 dB | −48.0 dB |
| Every stage antialiased (phase 11 part 4, ADAA alone) | −25.0 dB | −23.4 dB | −49.4 dB |
| `Biquad` in double alone (phase 11 part 4) | −16.3 dB | −13.4 dB | −78.0 dB |
| Both, as shipped (phase 11 part 4) | −24.9 dB | −23.4 dB | −78.4 dB |

Part 1 cost the default setting 7.2 dB because the inverter's 10 kΩ source barely loads the
Norman slope and the grid struck the deck-biased pair's 15.38 V ceiling. The corrected inverter
and V1b gain on their own, measured over the bias-referenced power stage, read −8.7 dB at the
default and −18.1 dB at preamp 1.0; the volt-true EL34 pair on top of them gives the −16.3 and
−13.4 dB shipped. Part 2 recovers 5.1 of the 7.2 dB at the default and does not close it.
Halving the transformer's drive and removing the pair's cut-off ceiling each move the figure by
under 0.5 dB, so what remains is the preamp's own fold at the drive the circuit delivers.
Part 4's two columns separate: the antialiaser buys 8.7 and 10.0 dB at the two hot settings and
nothing at preamp 0.02, the double biquad buys 30 dB at preamp 0.02 and nothing at the hot ones,
where the −48.0 dB had been the float biquads' rounding at 20 to 100 Hz and not a fold.

The two losses on this page each moved the phase 10 figure the wrong way:

| Build | Alias floor |
| --- | --- |
| Before the first-order coupling | −12.6 dB |
| First-order coupling only | −11.3 dB |
| + treble peaker only | −13.6 dB |
| + stack insertion loss only | −6.8 dB |
| Both losses | −3.0 dB |
| Both losses, corrected long-tailed pair (shipped) | −6.7 dB |

Attenuating ahead of V2a moves the later stages out of hard limiting into the region where they
generate more distinct harmonics to fold, and the fundamental shrinks with them.

## Calibration

`K_OUTPUT_UNITY_GAIN` of `jmc80.cpp` is 0.2500494, re-measured on 2026-09-07 on the transformer whose
secondary carries no mean (phase 11 part 3). It puts a −12 dBFS 82 Hz sine at default knobs out at
−6.000 dBFS, which is what `Jmc80DefaultSettingsPeakNearMinusSixDbfsForAMinusTwelveDbfsInput`
pins; 82 Hz is the frequency all four amplifiers pin at (phase 11 spec §6). It read 0.2534701 on the
volt-true EL34 pair and the corrected inverter, 0.3105599 on the Norman grid law alone, 0.3101991
on the Shockley knee and 3.5825659 in phase 6 step 2 against the staged chain.

## Filter shapes and their rates

| Filter | Shape | Corner | Rate |
| --- | --- | --- | --- |
| Bright cap | second-order high-pass, Q 0.707 | 60 Hz | host rate |
| V1a → V1b coupling cap | first-order high-pass | 120 Hz | 8 × host rate |
| V1b treble peaker | high shelf, Q 0.707 | 873.541 Hz | 8 × host rate |
| Three Miller grid poles | one-pole low-pass | 60.0 kHz (V1b), 12.5 kHz (V2a), 13.4 kHz (inverter) | 8 × host rate |
| Presence | high shelf, Q 0.707 | 3 kHz | host rate |

The coupling capacitor is first-order because that is what a cap into a grid leak is, and because
`Biquad::set_high_pass` documents a floor of `cutoff_hz / sample_rate >= 1e-4`: 120 Hz against
8 × 192 kHz is 7.8e-5, under it. The bright cap is the module's one remaining second-order
high-pass; at the host rate its ratio is 1.25e-3 at 48 kHz and 1.56e-4 at 384 kHz, both above the
floor. It is a treble bypass across the pot rather than a coupling cap, so this round left its
shape alone.

## Signal path and rates

`prepare()` builds the bright cap and the presence shelf at the host rate. Everything from V1a
through the sag stage runs inside a single 8x oversampled region, so the coupling cap, the three
Miller poles, the tone stack, the output transformer and the sag stage are all derived at the
oversampled rate. The presence shelf and the master volume run after the decimator, where they
cost eight times less and generate nothing that could alias; cabinet convolution, if a rig adds
it, runs in the separate `sushidsp.cabinet` node downstream, so the amp hands its dry signal,
after presence and master, straight to the output.

## Implementation notes

### Component values

The component values are physically-motivated approximations for a 12AX7/EL34 JMC 80-style signal
path. They are not measured from a real amplifier: no reference unit or captures were available,
and spec section 8 records "Perceptual A/B validation... deferred".

### The common plate load

`K_PLATE_LOAD_OHMS` takes the driving impedance as a common 100 kOhm plate load for all three grids.
That is a deliberate simplification, not a per-node fact. V1b's grid is really fed from the
1 MOhm preamp pot's wiper, a Thevenin source of up to 250 kOhm; V2a's from the tone stack's
output impedance; and the phase inverter's from V2a's plate through its coupling cap. Every one
of those is higher than 100 kOhm over most of its range, so the errors all run in the same
direction: this model is brighter than the amp, never darker. None of them is available as a
single number until phase 7 step 4 gives each block a real source impedance.

### The treble peaker and the grid capacitance

V1b's grid sits behind the JMC 80's 470k/470p treble peaker, which this model carries as
`K_TREBLE_PEAKER_DIVIDER` and its shelf: the network's own loss and its return to unity above the
corner. What it does not carry is the peaker's interaction with the grid capacitance, where the
470 pF puts itself in series with the ~115 pF grid and the source drives the two together. The
Miller corner is computed from the plate load and the grid capacitance alone, so the real
circuit's sits higher than this one's.

### Miller poles

Without the Miller poles, the phase 7 step 1 single 8x region let V1a/V1b's full 192 kHz-wide harmonic
spectrum reach V2a, the phase inverter and the EL34 pair, whose own clipping turned it into
content past the 8x Nyquist that folded back into the audio band. A real JMC 80 has never had that
bandwidth to give away.

### The coefficient epsilon

`KnobTracker` holds the knob movement below which a recomputed tone-stack or presence
coefficient set would be numerically indistinguishable from the one already in place, so the
audio thread skips the rebuild. It only saves work: 1e-4 of a knob's 0..1
travel is far finer than the ~1e-3 step a 7-bit MIDI controller can even express.

### The preamp taper

`audio_taper_pot()` scales the signal because the JMC 80's preamp volume is a pot between V1a's plate and
V1b's grid, so the knob is an attenuator, not an input multiplier. Turning it up feeds V1b, and
everything after it, harder, which is what produces the cascaded-gain-stage distortion and not
just a louder clean signal. The knob follows the corpus audio taper. Its exponent is 1.5 and not
a plain square because the cascade's clean-to-saturated transition spans a wide range of
interstage level (a grid conducts once it reaches its cathode, and cuts off 4.14 V below), so a
steeper taper compresses too much of that transition into the top third of the knob's travel.
Measured at a 0.2 input: with a square taper the THD proxy is zero below preamp 0.5; with this
one it starts moving at 0.4 and climbs monotonically to 1.0.

### The coupling capacitor's rate

The V1a-to-V1b coupling capacitor sits inside the oversampled region, so its coefficients must be
derived at the oversampled rate. Deriving them at the base rate would place the real corner 8x
higher, 960 Hz instead of 120 Hz, and gut the low end. It is a first-order high-pass because that
is what a coupling capacitor into a grid leak is; a Butterworth biquad would roll the low end off
at twice the rate the RC does. The first-order pole is also what keeps the filter stable at the
oversampled rate: 120 Hz against 8 x 192 kHz is a ratio of 7.8e-5, under `set_high_pass`'s 1e-4
floor.

### The Miller poles' rate and the inverter's pole

The Miller poles are part of the oversampled chain, so like the coupling capacitor they are
derived at the oversampled rate, each from the gain of the stage whose grid it is, through
`miller_corner_hz()`, which reads the gain constants and so tracks them. The phase inverter's
pole is a property of this model's inverter, which is a single triode at the gain of `K_TRIODE12_AX7_INVERTER82K_PLATE`.
A real JMC 80's inverter is a long-tailed pair, whose driven grid sees very little Miller
multiplication because that half runs as a grounded-grid stage with no inverting plate-to-grid
path. Phase 7 step 4 should not inherit this pole when it replaces the inverter with the LTP.

### The tone stack's rate

The tone stack sits inside the single oversampled region (spec phase 7 step 1 §3: one region per node), so
its coefficients are derived at the oversampled rate. It is passive and linear today and gains
nothing from the higher rate. It is inside because collapsing the two regions into one halves the
node's latency, and because phase 7 step 4 turns it into a DK-method block whose solver does belong at 8x.

### Knob smoothing

Every knob is smoothed at the base rate by `ChainedAmplifierNode`, which holds the panel still for 32
frames at a time. `prepare()` is a discontinuity anyway, with the whole chain built anew, so the values
snap and do not ramp from a stale one, and the first part of the first block derives every filter.
The presence and the master, behind the decimator, take the values of the block's last 32 frames.

### The transformer and the sag stage

The output transformer and the sag stage run inside the oversampled region, so both are built at
the oversampled rate: their filter corners and the sag recovery time constant are all derived
from the rate they are stepped at. They stay inside that region, as spec section 5's diagram
places them, because the transformer's core saturation is a genuine tanh nonlinearity and the sag
stage's gain is signal-dependent. Running either after the decimator would fold their generated
harmonics back below Nyquist.

### Control changes on the audio thread

Control changes that reach `process()` are only ever targets; the audio thread is where they take
effect. The advance is a single closed-form step, and the coefficient rebuilds are
plain arithmetic on stack values: no allocation, no lock, no syscall.

### Presence and master after the decimator

The presence shelf and the master volume are linear, so they generate nothing to alias and cost
8x less on the host-rate side of the decimator.

### The effects loop

The node is a `SushiDSP::LoopedAmplifier`. The cut is at V2a's plate, ahead of the phase inverter.
The original has no loop; this is where technicians add one. A full-scale sample in the loop stands
for 100 V there (`K_LOOP_FULL_SCALE_VOLTS`). The preamp half carries the input trim, the bright cap,
the gain and the tone controls. The power half carries the phase inverter, the EL34 pair, the
transformer, the sag stage, presence, master and the output gain.

Each half has its own oversampler, so the two together are one oversampler's latency later than the
whole amplifier.
[`EFFECTS_LOOP`](../../../docs/design/GUI_UX_REDESIGN/EFFECTS_LOOP.md) holds the design.

### The output clamp

Nothing upstream of the output is normalized to the DAC's range: every stage is bounded only by
its own tube's conduction window, so a hot combination of preamp, master and output can still
land outside [-1, 1]. The clamp is what makes that safe. It is deliberately not a soft-knee
limiter: a waveshaper there would need its own oversampled region to avoid aliasing its own
harmonics back down, and the amp's saturation character already comes from the tube and
transformer stages that model it.

## Profiler regions and counters

The node records its regions under the group `jmc80` and its clamp as a per-block
counter; the names, the cost of a zone and why no stage inside the oversampled loop carries one are in
[`modules/foundation/profile/README.md`](../../foundation/profile/README.md).

## Parts and sockets

The amplifier implements `ModifiableGear`: it is built on an `AmplifierBench` and has the sockets listed on
[the circuits' page](../../foundation/circuits/README.md), but for the channels' and `loop_return`: both
jacks end in the same parts. The master and Presence stay with the amplifier, also behind a program in
`power_amp`. A changed part scales the measured stage by what the Koren law says of the change, so with no
change the amplifier is the measured one.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
