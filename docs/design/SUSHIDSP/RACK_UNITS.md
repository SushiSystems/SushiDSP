# Rack units

The two rack units the catalogue holds, and why their circuits are SushiDSP's own. Phase 17 of
[the SushiDSP design](README.md).

## Problem

A rig built like a current amplifier suite has a place for rack gear: an equalizer that shapes a whole
channel and a limiter that holds a level. Neither exists among the pedals and the amplifiers.

A model of one particular unit needs its schematic with component values. For both kinds the component
values that could be found stand in code under GPL-3.0. SushiDSP is under the Apache License 2.0, and
work derived from that code could not be.

## Solution

Each unit is a circuit designed here, on the principle its kind is known for, and solved like every
other circuit of the library.

| Unit | Principle | Solved as |
| --- | --- | --- |
| Program EQ | One passive network that only takes level away, and a clean amplifier that gives it back | `dk::DkCircuit` with five reactive elements and no nonlinear port |
| FET Limiter | A field-effect transistor as the lower half of a divider, opened by a rectifier that listens after it | One quadratic per sample, at four times the rate |

- The names are plain descriptions. Neither names a maker or a model.
- Every component value and every rating is derived on the module's README page, so a listener who
  wants another curve changes a number whose effect is written beside it.
- A rack unit is a role in the product catalogue (`NodeRole::RackUnit`), so the host places it wherever a
  pedal goes and lists it under a tab of its own without naming either product.

### The equalizer's two low controls

Boost and cut at one frequency are two capacitors under two tracks. When the cut's capacitor is a tenth
of the boost's, as its track is ten times the boost's, the two undo each other at every frequency and the
second control is worth nothing. The cut's capacitor is about a twentieth, so the cut reaches an octave
higher and both turned up leave a dip above the boost, the move this kind of equalizer is used for.

### The limiter's ratio

A feedback limiter has no ratio of its own: the slope falls as it turns down further. The ratio on the
switch is the slope at 10 dB of turn-down, a deep but usual setting, and the rectifier's bias follows
from it.

## What they do not do

- The equalizer's make-up amplifier is clean. No tube stage or transformer is modelled.
- The limiter has one channel. Two of them on a stereo path do not share a control voltage.
- Neither was compared with a real unit, since neither copies one.
