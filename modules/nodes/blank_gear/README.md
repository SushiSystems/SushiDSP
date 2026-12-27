# `modules/nodes/blank_gear`

Gear with nothing inside: a pedal and an amplifier whose whole circuit is a person's own code.

| Class | Registered as | Sockets |
| --- | --- | --- |
| `BlankPedal` | `sushidsp.blank_pedal` | `pedal` |
| `BlankAmplifier` | `sushidsp.blank_amplifier` | `preamp`, `power_amp`, with an effects loop between them |

An empty socket passes the signal on, so either one is a wire until code is put in.

## The knobs

The panel has sixteen parameters, `knob_1` to `knob_16`, all in [0, 1]. They stand for the knobs of the
programs in the order of the sockets, each over the range its program names. Two sockets whose programs name
the same knob share one place. `ProgramFrontedGear::program_knobs()` lists them, so a host shows each with its
own label and unit. `modify()` moves every knob to where its program starts it.

The ids are fixed, since a host addresses a parameter by its place and a plugin's automation outlives an edit
of the code.

## The rate

The gear runs at the largest `oversampling()` its programs ask for, 1, 4 or 8 times the rig's rate. At 1 it
adds no latency; above it, the latency of an `Oversampler` there and back. The two halves of an amplifier each
have an oversampler of their own when a loop is patched between them.

## Depends on

`circuits` for `ProgramSlot` and `GearBench`, `core` for the node interface, and `math` for the oversampler.

## Failures

A program that breaks off, or hands out a number that is not finite, is silent from then on, and
`has_stopped_program()` says so to any thread.

## Designs

<!-- designs:begin -->
<!-- designs:end -->
