# Channels and pedals

Every channel of the amplifiers the library models, five more amplifiers, a noise gate and a pitch
shifter. Phase 18 of [the SushiDSP design](README.md).

## Problem

Each amplifier played one channel. The Mark IIK and the 5051 also sounded wrong: too loud, too much
bass and too much noise. Both carried their losses as scalars between the stages, and a loss
that was read from the wrong part of the drawing stood there as a number no test could question.

| Amplifier | What was wrong | Worth |
| --- | --- | --- |
| 5051 | V5A's plate-to-grid resistor was taken as a series divider | 19.5 dB too loud |
| 5051 | The 470 kΩ in front of the tone stack was missing | 17.9 dB too loud |
| 5051 | The post gain's default was the pot wide open | the power stage saturated at rest |
| Mark IIK | The divider ahead of V4A was a shelf and not a loss of 0.2 with a low-pass at 2.9 kHz | a brighter, louder lead stage |
| Mark IIK | The lead output divider used 3.3 kΩ for 100 kΩ | the lead path was lost under the bridge |
| Mark IIK | The feedback was closed on the previous sample | the loop rang near its limit |

## Solution

### Networks, not scalars

The parts between two plates are one linear network with the component values of the drawing, solved whole.
A network needs two things from the stages beside it, the impedance of the plate that drives it and the
capacitance of the grid it drives, and each stage derives both from its own parts. A cathode bypassed for the
treble alone gives its plate a higher impedance in the bass than in the treble, so the impedance is a resistor
beside a capacitor. No level constant stands between stages.

A switch that moves a cathode capacitor moves both of those figures. The amplifier therefore holds one network
per switch position and chooses between them, and no network is derived on the audio thread.

The check is a solution of the same drawing that shares no code with the library: every part of a preamp in
one matrix, solved at five frequencies. The tests hold each amplifier's gain to it within 0.75 dB. A part read
wrongly, or left out, moves the gain by more.

### One node for every amplifier with channels

An amplifier is a list of channels, a loop return, a power amplifier and a panel. `AmplifierChain` and
`ChainedAmplifierNode` hold what is the same in all of them, so a new amplifier writes its channels and its
component values and no `process()`. The Rektifier's two models are one circuit with two sets of
supplies.

A mode is a channel. Each keeps its own state, one runs at a time, and the selector fades from one to the
next. That costs memory and saves every question of what a filter should do while its values jump.

### What keeps its sound

The JMC 80 and channel 3 of the HV-4 were right, so their arithmetic stays as it was, moved into a
`PanelStage` each and into the shared open-loop power amplifier, and their golden files hold them. The JMC 80 has one channel behind two inputs; the
Low input is the second way in.

Channel 3 of the HV-4 drives V3a 11.8 dB below its drawing. The other three channels carry the same offset,
so a change of channel changes the gain as it does in the amplifier; the module's README has the figures.

### The noise gate

A gate that opens on a level chatters, and one that closes slowly lets hiss through behind a palm mute. The
gate here hears the band of the string alone, takes the peak over a window longer than a low E's period, and
quickens its release by how much faster than a ringing string the note falls. No look-ahead: the
gate adds no latency.

### The pitch shifter

Four methods were built in Python and measured on synthetic guitar notes and chords, for the energy that
leaves the shifted partials and for the delay of a pick. A phase vocoder needs 85 ms to be clean on a chord;
a crossfade of two heads is quick and warbles. Splicing at the lag where the waveform repeats is as clean as
the slow method when it may look back 40 ms. That delay is only heard on an attack, so the shifter hears the
attack and jumps to the newest input within 2 ms.
[The module's README](../../../modules/nodes/pitch_shifter/README.md) has the figures.

Splitting the signal into bands and splicing each apart was measured too. It gained nothing.

## What it does not do

- The spring reverbs of the amplifiers that have one are not modelled.
- The Triple Krown is an approximation: no schematic of the original is published.
- The two-channel version of the JMC 80 is another amplifier with another preamp.
- No model was compared with a recording of the original.
