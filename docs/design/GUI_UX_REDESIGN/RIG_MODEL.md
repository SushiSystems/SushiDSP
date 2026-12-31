# Rig model

The chain a rig holds and what a person does to it. The model is `RigTopology`
(`applications/host_gui/rig_topology.hpp`), the edits `RigEditor`, the wiring `wire_rig()`, and
the applier that turns both into a graph `TopologyApplier`.

## Stages

A slot stands in a stage, and a stage takes one kind of gear. A stage exists once, once per path,
or once per cabinet, which the lane of a `StageAddress` says.

| Stage | Takes | Single | 2-way | 3-way | Parallel |
| --- | --- | --- | --- | --- | --- |
| Input | effects | none | 6 | 6 | 6 per path |
| Shared | effects | none | 3 | 3 | none |
| Preamp | effects | 12 | 6 per path | 6 per path | 6 per path |
| Amplifier | an amplifier | 1 | 1 per path | 1 per path | 1 per path |
| Loop | effects | 4 | 4 per path | 4 per path | 4 per path |
| Cabinet | a cabinet | 2 cabinets | 1 per path | 1 per path | 1 per path |
| Cabinet effects | effects | 2 per cabinet | 2 per cabinet | 2 per cabinet | 2 per cabinet |
| Direct input | effects | 2 | 2 | none | 2 |
| Master | effects | 6 | 6 | 6 | 6 |

The table is one array, `K_RULES`. A stage that a chain type leaves out has no lanes.

## Chain types

| Type | Paths | Input |
| --- | --- | --- |
| Single | One amplifier into one or two cabinets | One channel |
| 2-way | Two amplifiers behind a split | One channel |
| 3-way | Three amplifiers behind a split | One channel |
| Parallel | Two separate rigs, the left and the right | One channel each |

The first path keeps its gear across every switch. A path that opens is filled with a copy of the
first, values included, so a split starts from the sound that was already heard. A path that
closes keeps its gear at rest: nothing of it sounds, and when a chain type opens the path again its gear
returns with its settings, and its cabinet to the place it stood, with the room it had to itself and that
room's microphones. A preset keeps what rests. A switch that has no place for the first path's effects is refused
with a sentence that counts them, and the rig stays as it was.

## The direct path

The direct path leaves at the rig's input, or after the first path's effects (`DiTap`). It passes
its own two effects and its strip and joins at the mixer. Three amplifiers leave no direct path, as
in the reference.

It starts switched off. A click on the DI box lets it be heard, switching it on if it is off, or mutes it,
the same mute the mixer's DI strip shows. The chain draws its cable only while it is heard. The box's
right button chooses where it leaves.

## Mute and power

Every channel of the mixer has a mute and a power, and they answer different questions. A mute drops a
channel from the mix and leaves it running, so it comes back at once and in the middle of its tail. A
power takes the channel out of the rig: it is not computed, and neither is what only it hears or feeds.
Switching it rebuilds the graph, as a bypass does. The cabinets have one power together and so has each
room, because a person who plays without a room wants to be rid of all of it with one press. The master
has none. A soloed channel that is off stays silent, as nothing of it is computed.

A new rig starts with each room's listener and the direct path off. It sounds the same as it would with
them muted, and it does not pay for a room nobody hears.

A track of the recorder has one switch for its rig, **Rig on** or **Rig off**, beside its mute. With the rig off
the track plays what was recorded, dry, and the rig is not computed. Silence is the mute's work.

## Edits

Every edit is one transaction. `TopologyApplier::edit` records what it changes, rewires, compiles
and publishes; when a step throws, the rig, the topology and the hidden slots are put back.
`OpenRig` holds the chain and the reason of a refusal. `ChainEditor`, `CabinetFitter`, `RoomEditor` and `MixerEditor`
each edit one part of it behind one interface, and `RigEditor` puts them together. They add what a person expects:

- Gear dropped on a stage goes in at the place shown. Gear dropped on a slot of its own kind takes
  that slot's place.
- Gear dragged out of the chain and let go over a clear place of it is removed. Over gear of another
  kind it goes back.
- An amplifier dropped on another keeps the rig around it.
- A copied slot's settings paste onto a slot of the same product.
- The slot that was placed is selected, so its large view opens.
- A chain with gear always has a selected slot: when the selected one is removed or its path
  closes, the first amplifier takes its place.

## Hidden slots

The strips, the buses, the rooms and the microphones are slots no stage shows (`HiddenSlots`). The
applier owns them and creates them with the first piece of gear. An empty rig is a cable, and a rig whose
every channel is off is silent.

## The mixer

How the strips and buses are wired is in `applications/host_gui/README.md`. The decisions behind it, of
2026-10-13:

- A microphone is a slot of its own and no part of a cabinet, so it can stand anywhere in a room.
- Mute and solo live on the bus. Only a bus sees every input, so only it can silence the neighbours of a
  soloed strip.
- A cabinet has a strip beside its microphones, because its impulse response is already a close
  microphone's capture. A new rig therefore sounds before a person has placed anything.
- A microphone marked far leaves its room's bus for the room sum, so a bus never has more than its eight
  inputs.
- The direct path takes no amplifier and no cabinet.

## Presets

A preset writes the stages and the hidden slots under `"shape"` and names every slot that is off. A build that
ignored that name would sound the channel, so format 4 came with it. Format 2 is read:
its paths go into stages by the kind of each slot, its pre and post stages into Input and Master,
its one room into room 0. `applications/host_gui/README.md` holds the schema.
