# The amplifiers

How an amplifier is modelled, and what the JMC 80 and channel 3 of the HV-4 do on their own. Phases 5, 9, 10,
11 and 18 of [the SushiDSP design](README.md). [Channels and pedals](CHANNELS_AND_PEDALS.md) says how an
amplifier with several channels is put together, [gear packages](GEAR_PACKAGES.md) how a person changes one.

## The family

| Module | Models | Built from |
| --- | --- | --- |
| `jmc80` | One channel behind two inputs | `ChainedAmplifierNode`, stages with measured figures |
| `hv4` | Four channels | `ChainedAmplifierNode`; channel 3 has stages with measured figures, the others are drawn circuits |
| `amp5051` | Rhythm and Lead | `ChainedAmplifierNode`, drawn circuits |
| `mark2k` | Rhythm and Lead, the graphic equalizer | `ChainedAmplifierNode`, drawn circuits |
| `jmc90`, `mark5k`, `triple_krown` | Every channel of each | `ChainedAmplifierNode`, drawn circuits |
| `rektifier` | Every channel of the Dual and of the Triple | One circuit with two sets of supplies |

A drawn circuit takes the component values of its schematic; the stages solve their own resting points and the
networks between them are solved whole. Each module's README lists its sources and where the model departs from
them. The HV-4 and the Triple Krown are approximations, and their pages say which parts are not from a drawing.

No amplifier carries a cabinet. [The cabinets](CABINETS.md) are a node of their own behind it.

## One oversampled region

Every stage that can clip runs inside one region at eight times the rate, from the first grid to the supply sag.
What runs behind the decimator is linear. A second region would decimate and interpolate between two stages that
clip, and cost its delay twice. `Oversampler8x` delays by 65 samples at the rig's rate, and an amplifier reports
that. An amplifier whose effects loop is in use runs as two nodes with a region each; see
[the effects loop](../GUI_UX_REDESIGN/EFFECTS_LOOP.md).

## The tube stages

- **The grid** conducts on the Norman law, `Ig = IG0 · softplus((Vgk − VGAMMA) / VTG)`, with IG0 1 µA, VGAMMA
  0.5 V and VTG 0.15 V for a 12AX7. `TriodeStage` and the DK model read it from one place. It is referenced to the
  cathode, so the clean swing of a stage is its bias voltage. The plate of a stage depends on its input alone, so
  the grid and the plate are solved once, when the stage is made, into a table over the input.
- **The plate** is bounded by a `PlateSwing`: a tanh with one ceiling toward the supply and another toward the
  bottom of the load line, both in volts.
- **The Miller capacitance** of a driven grid follows from the gain of its stage. In a drawn circuit it is a
  capacitor of the network in front of the grid, in the JMC 80 a one-pole low-pass.
- **A coupling capacitor** is a first-order high-pass. The second-order one is unsafe at corners below a
  ten-thousandth of the rate.
- **Volts run through.** No constant stands between two stages to keep a grid inside a bound. A loss is that of
  the parts on the drawing.

`TriodeStage` and `PentodeStage` return the output of an `AntialiasedTransfer`: first-order antiderivative
antialiasing of the grid and the plate together, read from the integral that table holds. `Biquad` holds its state in
double, because in float its rounding was the noise floor of a clean setting.

## The power stage

The JMC 80 and the HV-4 were modelled without their global feedback. Theirs is an `OpenLoopPowerAmplifier`, one
triode for the inverter and a pair of tubes, with a `MasterSection` of shelves behind it in place of the
feedback's controls. The two are one class each, and the amplifiers give the component values.

`PowerAmplifier` holds what is the same in the other amplifiers: the phase inverter, the output pairs, the
transformer, the supply and the feedback around them, which `SpeakerFeedbackLoop` solves on the sample it leaves.

- The inverter is a `LongTailedPair` with two plates and a second grid for the feedback.
- A power tube is a `PentodeStage` in real volts on a row of its datasheet; `PowerTubePreset` names the law and the
  swing.
- `OutputTransformerStage` rolls off below its primary inductance and above its leakage and saturates in a tanh. A
  running mean is taken out after the tanh, because a secondary passes no direct voltage.
- `PowerSupplySagStage` follows the level and lowers the gain, with a recovery time.

## The JMC 80

```
in ─▶ input trim, bright cap ─▶ │8×│ ─▶ High: V1A, treble peaker, preamp pot, V1B's grid
                                        Low: past V1A into the same pot
   ─▶ V1B, the cold clipper ─▶ tone stack ─▶ V2A ─▶ (effects loop) ─▶ phase inverter ─▶ EL34 pair
   ─▶ output transformer ─▶ supply sag ─▶ │1×│ ─▶ presence, master, output ─▶ clamp ─▶ out
```

Nine parameters: preamp, master, bass, middle, treble, presence, input trim, output and input. Master, input trim
and output are in decibels. A sine at -12 dBFS leaves the default settings at -6 dBFS. The output is clamped at
full scale, and no limiter stands in front of the clamp.

The figures of its stages come from the Koren law on the load lines of the `jmc_*` SPICE decks. They are kept because
the owner found the amplifier's sound right; channel 3 of the HV-4 is kept for the same reason. What is simpler than
the circuit:

- The tone stack is three biquads (`JmcToneStack`) with the passive stack's loss as one constant. The passive
  network exists as `FmvToneStack` and is not used here.
- The phase inverter is one triode. The shared tail of the real pair about halves what its grid sees, and the
  model divides the input by that figure, 1.889.
- No feedback loop is closed around the power stage. Presence is a high shelf, and there is no resonance.
- A stage's gain does not move with its plate current.

A rebuild of this chain on `DkCircuit`, block by block against the SPICE decks, is designed and not built.

## The alias bound

The bound is -33.8 dB for a tone at -12 dBFS, read by `measure::alias_floor()`. It is not met, which keeps phase
11 open. The JMC 80 reads -24.9 dB at its default, -23.4 dB with the preamp at 1.0 and -78.4 dB at 0.02. What is left is
the fold a later stage makes of a waveform an earlier one has clipped, which a first-order antiderivative cannot
see. One stage alone is held to its bound by the tests of `TriodeStage` and `PentodeStage`. No figure is recorded
for the 5051 and the Mark IIK since phase 18 rebuilt them, nor for the five amplifiers it added, and no test holds
a whole amplifier to the bound.

A region at sixteen times the rate was measured before the antialiaser existed. It took 8.5 to 18.7 dB off the
floors of the hot settings for twice the CPU, and left all but one of them over the bound. It is not built.
