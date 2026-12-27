# tests/applications/host_gui/ui

## Helpers

Headers only the tests of this folder include, as `"applications/host_gui/ui/<name>.hpp"`.

| Helper | Does |
| --- | --- |
| `held_arrangement.hpp` | An in-memory `ArrangementDesk` that takes edits and keeps no steps |
| `recorded_project.hpp` | An in-memory `ProjectDesk` that notes what is asked of it and answers as a case says |
| `tracks_page.hpp` | The fixture with a session of two tracks on in-memory files and all the tracks page works on |
| `edited_rig.hpp` | The fixture with a rig, its editor and the starter gear, for the views that show one |
| `in_memory_screen.hpp` | Draws a view without a window: it holds an ImGui context, moves a pointer, presses keys, and answers which words and colors a frame put on it |
| `in_memory_slots.hpp` | An in-memory `SlotSettings`, for a view of one slot |

A view's test names a place by the view's own design units, works it through the pointer and reads what
the view's interface was told. It compares no picture: whether a page looks right is judged on screen.

## `test_panel_library.cpp`

### `K_FRONTS`

`/// @brief The front panels in the owner's manuals of the amplifiers.`

Each row lists the controls of one amplifier from left to right as the drawing in its maker's manual
shows them: the JCM800 2203, the JCM900 4100, the 6505 head, the Mark IIC+, the Mark Five, the
three-channel Dual Rectifier, the Triple Crown TC-100 and the VH4. The lists were read from those
drawings, never from the panels under test.

### `AnAmplifierHasAHeadDrawnByHand`

`// The registry says which products are amplifiers.`

The registry is what says which products are amplifiers, so adding one does not mean remembering
to name it here.

### `EveryParameterHasAControl`

`// Every parameter of every node has a control.`

A node with no hand-authored entry still has to reach every one of its parameters, or the
product ships a knob nobody can turn. Nothing here names a node type, so adding one is a module
and a registry line rather than a test to remember.
