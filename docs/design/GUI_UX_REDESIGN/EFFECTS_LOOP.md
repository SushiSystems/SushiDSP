# Effects loop

An amplifier's effects loop sits between its preamp and its power amplifier. A delay in front of a
distorting preamp repeats into the distortion; the same delay in the loop repeats the distorted
sound cleanly. The host has to run the loop's effects at that point.

## Two nodes, one slot

A rig graph has no cycles, so an amplifier with a send and a return on one node cannot be drawn in
it. An amplifier whose loop holds an effect therefore runs as two nodes of the same product, one
for each half. An amplifier with an empty loop runs as one node, as it always has, and sounds the
same to the last bit.

```
loop empty:   effects -> amplifier -> cabinet
loop in use:  effects -> preamp half -> loop effects -> power half -> cabinet
```

`SushiDSP::LoopedAmplifier` (`modules/foundation/core`) is the interface: `set_section()` chooses
the whole amplifier, the preamp or the power amplifier before `prepare()`. Both halves take every
parameter and each reads its own, so a host sends every change to both. Every amplifier
implements it, the blank one too. A product that does not runs as one node with the loop's effects behind it.

The rig keeps one slot for the amplifier. The loop is in the edges: the send is output port 1 of
that slot and the return its input port 1 (`effects_loop_ports.hpp`). `SlotGraph` splits a slot when
an edge enters its return. A preset therefore holds the amplifier once, and a rolled-back edit
restores the loop with the edges.

## Where each amplifier is cut

| Amplifier | Send | Return |
| --- | --- | --- |
| 5051 | The V3B cathode follower, after the post gain of either channel | The coupling capacitor in front of V3A |
| HV-4 | The V4A send buffer | The phase inverter's grid |
| Mark IIK | The divider behind V2A's plate | The loop return's coupling capacitor in front of V2B |
| JMC 80 | V2A's plate, ahead of the phase inverter | The phase inverter's grid |
| JMC 90 | The tone stack's output | The op-amp in front of V2A |
| Dual and Triple Rektifier | The master's wiper | The phase inverter's grid |
| Mark VK | The equalizer's output | The phase inverter's grid |
| Triple Krown | The follower behind the master | V5B's grid |

The original of the JMC 80 has no loop. The cut stands where technicians add one.

The Mark IIK's negative feedback runs from the output transformer to the phase inverter, so it
stays whole inside the power half.

## Level and latency

The send carries volts, and the loop's effects take samples where 1.0 is full scale. Each
amplifier names the voltage that stands for full scale at its cut (`K_LOOP_FULL_SCALE_VOLTS`); the
send divides by it and the return multiplies, so the pair is transparent. The value is chosen so
that a hard-played note at the default controls stays under full scale and above -26 dBFS.

Each half has its own oversampler, because the loop's effects run at the rig's rate. The
amplifier's latency doubles while its loop is in use, and the graph delays the other paths to
match. The send's down-sampling removes what lies above the rig's band, which the whole amplifier
hands to its power stage. `test_effects_loop.cpp` under
`tests/catalog/node_registry/test_node_registry/` holds the joined halves within -30 dB of the whole
amplifier on a quiet note.
