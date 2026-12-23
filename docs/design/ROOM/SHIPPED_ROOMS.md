# Shipped rooms

Seven rooms a person takes from a shelf, and the bounds that let the largest of them stand. The
rooms are `modules/nodes/room/source/room_preset.cpp`; how the host shows them is
[the studio](../GUI_UX_REDESIGN/STUDIO.md).

## The rooms

A shipped room is an ordinary `RoomScene`, built by a function from the module's own material and
furniture rows, so every edit a person makes by hand applies to it. Nothing marks a scene as
shipped: `room_kind_of` compares the shell with each room, so an edited one carries no name.

| Room | Metres | Faces | Coverings and openings | Furnishings |
| --- | --- | --- | --- | --- |
| Living room | 6.0 x 4.0 x 2.6 | Painted plaster, parquet | Rug 12 m2, heavy curtain 4 m2, wooden door | Bed, desk, wardrobe, chair |
| Garage | 6.2 x 3.6 x 2.5 | Painted block, bare concrete | Wooden gate 5.4 m2, wooden door | Two bookcases, a bench |
| Bathroom | 2.7 x 2.0 x 2.4 | Glazed tile, plaster ceiling | Window 0.5 m2, light curtain 2 m2, wooden door | none |
| Rehearsal room | 5.2 x 4.2 x 2.6 | Painted block, carpet, gypsum ceiling | Heavy curtain 7 m2, wooden door | Sofa, three people |
| Studio | 7.2 x 5.4 x 3.1 | Wood panel, gypsum board, parquet | Heavy curtains 33 m2, carpet 16 m2 | Sofa, two chairs |
| Club | 15.0 x 9.5 x 4.2 | Painted block, plaster, parquet | Heavy curtains 38 m2 | 110 people, 24 chairs |
| Concert hall | 36.0 x 20.0 x 11.8 | Plaster, wooden stage end, parquet | Wood panel 120 m2, heavy curtain 160 m2 on the back wall | 700 seats, 600 people |

The living room is `starter_scene()`, the room a fresh room slot loads. The dimensions and the areas
are the author's choices for a typical room of the kind. No room is a copy of a real one, and none
has been compared with a measurement. `tests/nodes/room/test_room_preset.cpp` holds the concert hall
to the decay an occupied hall has and the hard rooms to a longer decay than the damped ones of their
size.

## The bounds

A hall needs a dimension over the former bound of 12 m. The image-source solver ends at a time the
shortest dimension sets, `(order + 1) x shortest / c`, because the tail takes over there. So the
shortest dimension keeps the 12 m bound, which sizes the reflections' delay rings, and the other two
go to 40 m. `stage_limits.hpp` asserts at compile time that the direct sound across the longest room
the bounds allow still fits the rings.

## Moving into a room

`Room::move_into` puts another shell round what is placed. The first cabinet and the listener take
the new room's own places, every other cabinet keeps its place beside the first, a microphone keeps
its place in front of its cabinet, and whatever would stand outside is moved inside. The host calls
it when a person takes a room from the shelf.

## Several rooms

The module renders one room per `RoomNode`. A rig with isolated cabinets holds several, up to three,
each with its own microphones and listener, and no sound passes between them.
