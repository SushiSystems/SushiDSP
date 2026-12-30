# The Tube Dreamer overdrive

One `AudioNode` (`TubeDreamer`) that models the signal path of the TD808 and the TD9 by the DK method, at four
times the rate. Phase 4 of [the SushiDSP design](README.md).

```
in ─▶ input trim ─▶ │4×│ ─▶ clipping stage: op-amp with a diode pair in its feedback, Drive
                        ─▶ tone stage: passive network with one pot, Tone ─▶ │1×│ ─▶ Level ─▶ out
```

- **Clipping stage.** `ClipCircuit` is a `DkCircuit` whose nonlinear port is the antiparallel diode pair,
  one equation for the two diodes, because one voltage drives both. Drive is
  the rheostat in the feedback, 51 kΩ to 551 kΩ, so it sets the gain and with it the drive into the diodes.
- **Tone stage.** `ToneCircuit` is the passive network of the drawing, solved with the pot in it.
- **The input and output buffers** of the pedal are not modelled: they are linear and have a gain of one.
- **The rate** is four times the rig's; the amplifiers use eight.

Both blocks null against the SPICE references `td_clip` and `td_tone` under `docs/reference/spice/`.

Four parameters: Drive, Tone, Level and Input trim, the last two in decibels. Level is smoothed per sample, so its
time does not depend on the host's block; the others move once per block. `latency_samples()` reports the
oversampler alone, because the delay of the tone network is part of its tone.

The diode pair is solved without antiderivative antialiasing. That method averages the pair's current over a sample
inside the feedback loop, which moves the circuit itself. Built and measured at 192 kHz on a 15 kHz tone, it lowered
the folded 13th harmonic and still lay 14 dB further from the stage's converged solution than the plain pair: a
residual of -5.35 dB against -19.18 dB.

The sockets of the pedal are in [gear packages](GEAR_PACKAGES.md).
