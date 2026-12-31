# Studio

The rooms of a rig, seen and edited in 3D. The view is `applications/host_gui/ui/studio_view.cpp`,
its floor plan `ui/studio_plan.cpp`, and the rooms are `sushidsp.room` nodes the applier owns. The
acoustics are the `ROOM` topic's.

## Who stands where

A cabinet stands in one room, and a room holds one cabinet or more. The topology keeps a room
number per cabinet lane (`RigTopology::cabinet_room`), and `TopologyApplier` builds one room node
per number in use, three at most.

| Arrangement | Rooms | What is heard |
| --- | --- | --- |
| All cabinets together | 1 | Every microphone hears every cabinet, and the listener hears all of them |
| Isolated | One per cabinet | A microphone hears the cabinets of its own room only |
| Mixed | 2 | Two cabinets share a room and the third stands alone |

Moving a cabinet takes along the microphones that stand closest to it. A new room opens as a copy
of the one the cabinet left, so the move alone changes nothing but the isolation. A room closes
with its last cabinet.

## The view

The rooms stand side by side on one floor, a gap apart, each with its near walls left out so that
the camera looks in. The camera is worked as in the Unity editor, and buttons centre it on one room or on all. A surface is drawn
in its material, a furnishing as its shape in its nominal box, and people stand in the club and the
hall.

- The left button selects and moves a cabinet, a microphone, the listener or a placed furnishing over the floor.
  Shift raises it. The arrow of the selected item turns it, and so does Ctrl. Its whole footprint stays inside the walls.
- The right button looks round, and a click with it opens the settings of what is under the pointer. The middle button
  pans, Alt and the left button orbit, the wheel zooms, and W, A, S, D, Q and E fly.
- A microphone's distance is counted from the nearer face of the cabinet, and under zero it stands behind it.
- A microphone or a piece of furniture is dragged from the selector onto the floor where it is to stand. The
  selector lists the microphones as it lists the gear, with a picture of each, and the one in the room has the body of its kind.
- A cabinet that stood on the floor stands on it again when it is exchanged for one of another
  height; one that was raised keeps its height over the floor.
- A cabinet dropped on another room's floor moves there. The Isolate button gives the cabinet on
  show a room of its own.
- A furnishing with no place absorbs evenly over the room, so the view stands it along a wall, and
  chairs and people in rows, as an illustration.

## Shipped rooms, saved rooms and free editing

A room is taken from a shelf of seven, edited by hand, or taken from the ones a person saved; all three write
the same `RoomScene`.

The seven are a living room, a garage, a bathroom, a rehearsal room, a studio, a club and a concert
hall. [Shipped rooms](../ROOM/SHIPPED_ROOMS.md) says what each is built of.

Taking a shipped room replaces the shell and keeps the cabinets, the microphones and the listener,
moved inside when the new room is smaller (`Room::move_into`). The inspector then edits everything:
each dimension, each surface's material and scattering, the openings and coverings, the furniture,
and the coordinates of whatever is selected. A room that still equals a shipped one shows that
one's name; the first edit makes it a room of its own.

A button beside the room's name saves it under a name, and a name that is taken asks to replace. A saved room
keeps the shell, the furniture, the listener and the place of the first cabinet. It holds no microphones, which
belong to the rig. The saved rooms stand under the shipped ones in the selector and in the room's menu, and a
cross deletes one on the second click. They are files of the folder `rooms` (`RoomShelf`).

## What it does not do

- Sound does not pass between rooms.
- A room is a shoebox. The hall's balcony and the club's bar are not modelled.
