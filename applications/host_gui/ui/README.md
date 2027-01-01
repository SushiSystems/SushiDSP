# `applications/host_gui/ui`: the host's widgets and views

Everything the host draws. The units that only do arithmetic (`cabinet_finish.hpp`, `cabinet_look.hpp`,
`cabinet_model.hpp`, `chain_layout.hpp`,
`clip_boxes.hpp`, `clip_gesture.hpp`, `furniture_model.hpp`, `gear_filter.hpp`,
`head_front.hpp`, `head_rear.hpp`, `knob_math.hpp`, `lane_editor.hpp`, `lane_layout.hpp`, `level_text.hpp`,
`mixer_model.hpp`, `musical_grid.hpp`, `number_text.hpp`, `room_drop.hpp`, `room_model.hpp`, `scene_camera.hpp`, `scene_interaction.hpp`,
`scene_solids.hpp`, `speaker_name.hpp`, `studio_flight.hpp`, `studio_plan.hpp`, `surface_layout.hpp`, `timeline_scale.hpp`, `tap_tempo.hpp`)
include no ImGui, so they can be tested without a window. [`../README.md`](../README.md) describes
the host as a whole. The source comments in this directory cite the sections below.

## The window

`Workspace` puts the parts of the window together: it owns them, hands each its interfaces, follows the
rig on show, and takes the keys and the dropped files. What the parts draw and keep is their own. The
design is
[`GUI_UX_REDESIGN`](../../../docs/design/GUI_UX_REDESIGN/README.md).

| Part of the window | Unit |
| --- | --- |
| The bar on top: preset name, step, save, open, look, settings | `TopBar`, `SettingsPanel`, `SettingsWindow` |
| The middle, the chain and the selector while a rig is worked on | `RigView` |
| The selected amplifier, rack unit or row of pedals | `draw_gear_view`, `gear_controls`, `gear_art`, `gear_bodies`, `panel_library`, `GearFronts` |
| The inside of a piece of gear | `WorkbenchPage`, `part_tile`, `BakeWindow` |
| The rooms, when a cabinet is selected | `StudioView` and its parts, `RoomInspector` |
| The responses of a cabinet | `CabinetPage`, `response_list`, `response_row`, `ResponseFiles`, `CabinetCurves`, `CaptureWindow` |
| The mixer | `mixer_groups`, `mixer_view` |
| The tuner | `tuner_view` |
| The recorder's tracks, over the whole middle | `TracksView` and the units under "The tracks page" |
| The chain | `lay_out_chain`, `chain_view` |
| The lists of gear, rooms, microphones and furniture | `RigLists`, `GearSelector`, `GearList`, `gear_filter.hpp`, `PackageList`, `RoomList`, `MicrophoneList`, `furniture_tiles.hpp`, `microphone_picture` |
| The bar below: levels, tuner, transport, tempo | `BottomBar` |

`Page` names which of the middle views is on show. A view reports the page it wants through the
`Page` it is handed, and changes the rig, the rooms, the mixer and the recorder through the narrow
interfaces [`../README.md`](../README.md) lists under "What a view may touch".

## `Canvas` and `Region`

Every view places its shapes in design units on a `Canvas`, which holds an origin and a scale and
knows the ImGui draw list. The scale comes from the window's size, so the whole window grows as one
piece. `press_area` turns a rectangle of a canvas into an ImGui item. `Region` opens an ImGui child
over a rectangle, for a part that clips or scrolls. `FieldFrame` fits one of ImGui's own fields,
where a person types, into a rectangle of a canvas.

## Themes and typefaces

`palette()` returns the colors of the active look by role and `set_theme` switches it.
`theme_light()` (`gear_lighting.hpp`) derives the active look's key light and shadow casts so
neutral white-light gear albedos shade with the theme automatically. `SettingsPanel`
keeps the look's name with the audio device in the host's settings file. `load_fonts` bakes each face at the sizes
the views use, times the window's scale, and `text` picks the nearest baked size. The reasons are in
[`LOOK`](../../../docs/design/GUI_UX_REDESIGN/LOOK.md).

## The tracks page

`TracksView` is the page of the recorder and `ArrangementView` its middle. `TracksDesks` names what the
page works on, each part through one of the interfaces of [`../README.md`](../README.md). The design is
[`RECORDER`](../../../docs/design/GUI_UX_REDESIGN/RECORDER.md).

| Part of the page | Unit |
| --- | --- |
| The bar over the lanes: the menus File to Options, the project's name, undo, split, snap, follow, zoom | `project_bar` |
| What stands in a menu, the bar's and those of the right button | `tracks_menus` |
| The master strip at the left | `MasterPanel` |
| A header per lane with its strip, and the names of its takes | `TrackHeaders`, `strip_controls` |
| The windows a double click opens: the whole strip of a track, the level and fades of the clips | `TrackWindow`, `ClipWindow`, `ToolWindow` |
| The ruler with the marked stretch | `Ruler` |
| The lanes and their clips | `LaneCanvas`, `clip_painter`, `lane_layout` |
| The bar under the lanes | `scroll_bar` |
| The windows for projects and exports | `ProjectFiles`, `FileDialog` |

**What a drag does is decided without a window.** `lane_layout` says which lane and which take a height
belongs to, `clip_boxes` which rectangle a clip covers, `clip_gesture` which part of it a pointer holds,
`musical_grid` which line a frame snaps to and `LaneEditor` what an arrangement looks like while the drag
lasts. `LaneCanvas` only draws that state and hands the pointer on. An edit is committed when the button
is let go, so a drag is one step of undo however far it went.

**The grid follows the zoom.** `musical_grid` picks the finest of bars, beats and halves of a beat down
to a sixteenth, or their triplets, whose lines stand at least eleven units apart. Alt lifts the snap while it is held.

**One command, one place.** `Command` names what a key, a button or a menu asks for. `pressed_command()` reads
the keys and gives nothing while a person types or a popup is open; `carry_out()` does what the command says,
so the three cannot differ. `command.cpp` holds one row a command, with its name and its key, and
`tracks_commands.cpp` one with what it does and how it stands. Neither compiles while a command has none.
`name_of()` and `key_of()` give what a menu writes, `with_key()` a tip with the key in it, and `state_of()` whether the
command would do anything and whether it is on. The bar's menus hold every command, and
`test_tracks_menus.cpp` checks that. `works_everywhere()` lists the commands the other pages take as
well: play, record, rewind and save. `tracks_menus.cpp` holds a row for each menu: its title and what it lists. `TapeControls` holds the transport's part, since the bottom bar works
it too.

**The right button.** `LaneCanvas` and `TrackHeaders` report that a menu is wanted, and `ArrangementView` opens
it. Paste and Import chosen in the menu of an empty lane go to the frame under the pointer; from a key or the
bar they go to the playhead.

**The strip fits the header.** Record, mute, solo, pan and level always stand in it. The buttons to the rig appear when
the lanes are high enough, and `TrackWindow` holds all of it at any height.

**Takes.** A lane of more than one row shows how many in its header, and a click opens them under the
lane. A click on a take's name has it heard throughout, and a drag along its row over that stretch.

**Files.** `ProjectFiles` asks before unsaved work is lost: on New, on Open and when the window closes.
Each question is a popup that keeps what it stands in the way of and goes on with it after the answer.
`FileDialog` draws the list of `FileBrowser`, adds a missing extension to a new name and asks before it
replaces a file. Above a drive the browser lists every drive. `file_system_roots()` names them, in
`file_system_roots_windows.cpp` or `file_system_roots_linux.cpp`: `SUSHIDSP_PLATFORM` picks the file, so
another platform adds one.

A dropped file goes to the lane and the grid line under it. `TracksView` resolves a drop from Explorer
against the lanes the frame before drew, since it arrives outside the ImGui frame. A file only a decoder reads
goes to the import queue, and its clip appears on the frame the decoding finishes. Removing a track with clips
asks what to do with their files, because one of the answers cannot be undone. A track without clips goes at once.

A clip's name in ImGui is its `ClipPlacement::id`, which no edit changes and no other clip gets, so an
open menu stays with its clip.

## `rig_view.hpp`

`RigView` draws one rig: the gear, the studio, the mixer or the tuner above, the chain below and the
selector at the right. `RigView::Surroundings` names what it works on. `reset()` drops the kept slot ids
and pictures when another rig comes on show. A cabinet that is selected opens on the page it is built on.

## `settings_panel.hpp` and `settings_window.hpp`

`SettingsPanel` holds the settings of the host over the window that shows them. `take_first_device()`
gives the device of the last run once, `draw()` returns the device a person asked for, and the caller
answers with `accept` or `refuse`, so the panel never opens a device. `keep()` writes the file when a
value in it changes.


`SettingsWindow` draws in its own window and does not block input to the windows behind it. It
chooses the driver, the channels and the hidden delay of the converters; the look is changed by a
button of the top bar. Connect leaves the window open when the device does not open, so the reason
stays on screen.

## `directory_listing.cpp`

`list_directory` returns an empty listing when the file system raises an error on the path. It
logs that as one `WARN` under `K_HOST_GUI_LOG_CATEGORY`, with the cause first and the path
last. A path long enough to be cut at the message limit then still shows why it failed.

`list_directory` reads through a `DirectorySource`. `FileSystemDirectorySource` is the default;
`InMemoryDirectorySource` serves named directories from memory and can refuse one with a given
error, so a test reaches the ordering, the extension filter and the refusal without a disk.

## `rig_lists.hpp` and `gear_selector.hpp`

`GearSelector` draws the column beside the rig: the search field, the tabs, and a row of buttons where a tab
has more than one list. It is handed `SelectorTab`s, each with its `SelectorList`s, and knows no kind of thing
it lists. `RigLists` names them: a tab for each kind of gear in the table `K_GEAR_TABS`, and beside the
cabinets the microphones, the rooms and the furniture. It marks in each list what the rig holds and carries
out what was chosen. A new list is a unit that draws it and one entry in `RigLists::tabs()`.

`GearList` lists the shipped gear of a kind under its headings; `gear_filter.hpp` groups it and narrows it by
the search text. Each entry shows the drawing the chain and the large view use. A double click places an entry
where `ChainEdits::add` decides. A drag carries a `GearDrag` to the chain. A rack unit is listed in the
Racks tab and goes wherever a pedal goes. The blank pedal and the blank amplifier are not listed
(`is_offered`); a package or a preset made from one still opens. `MicrophoneList` lists the microphones in the same
way, under the kind of their transducer, and `TileHeadings` draws the headings of both. `TileGrid`
(`selector_tile.hpp`) lays out the tiles of every list: the gear, the microphones, the rooms and the furniture.
A microphone and an entry of `draw_furniture_tiles()` are dragged as a `RoomLoad` onto the floor of a room, where
`room_drop` finds its place and keeps the whole of it inside the walls.

`PackageList` lists the packages of the shelf under the shipped gear, with the product each was made from. Its
cross deletes the file on the second click. `RoomList` does the same for the rooms: the shipped ones, then the
saved ones with a cross each. Both change nothing themselves and return a `PackageChoice` or a `RoomChoice`.

## `workbench_page.hpp`

`WorkbenchPage` shows the parts and the sockets of a `ModifiableGear` and edits a copy of the slot's
`GearDesign`. Every change goes through `GearDesk::set_gear_design()`; while a knob is held the edit waits for
the pointer, so one turn is one step of undo. The page keeps the path of each `.wasm` file only while the
window is open, for the button **Again**. `part_tile()` draws one part: a knob over the ratio to the drawing's
value, or a menu for a choice, with the value it comes to in words.

`BakeWindow` asks for the name, the author, the licence and the notes, and shows a line about the result. The
workbench and the cabinet page each own one and do the baking.

## `cabinet_page.hpp`

`CabinetPage` lays out the page that edits a cabinet's `CabinetDesign` through `CabinetDesk`: a row per response,
the settings of the whole, and the curves over them. `draw_response_list()` draws the rows and moves, copies and
removes them; a row is dragged by its name or moved by its two arrows, and `move_response()` holds the order's
arithmetic. `ResponseFiles` owns the file window that adds, replaces and exports. `CabinetCurves` computes the curves through `CabinetSound` when the recipe changes and
not every frame.

A row of a computed response names its microphone's place, and its menu holds the microphone's settings.

## `build_page.hpp` and `setting_knob.hpp`

`BuildPage` edits the `CabinetBuild` of the recipe: the layout from a list under one button, the covering, the cabinet in 3D, a menu on each speaker
and seven knobs. It holds an edit back until the mouse button is up, since `CabinetDesk::set_cabinet_design()` solves the box.
`turn_setting()` ties a knob and its number to one float of a recipe; the rows of the responses use it too.

## `cabinet_stage.hpp`, `cabinet_model.hpp` and `cabinet_picture.hpp`

`cabinet_object()` builds the 3D shape of a cabinet from its `CabinetGeometry`, its colors and a `CabinetDetail`: with or
without the cloth, with a head on it, with one speaker marked. The studio and the page draw it.
`CabinetStage` is the view on the page. It owns the camera, turns it under a drag, and returns the speaker that was
clicked. `draw_cabinet()` draws the flat front of the chain, the lists and the drag through
`draw_cabinet_body()` (`gear_bodies.hpp`), all at one scale.

`cabinet_finishes()` (`cabinet_finish.hpp`) lists the coverings; a new one is a row. `skin_of()` gives the amplifier's
colors for a recipe without one, and `look_of()` (`cabinet_look.hpp`) finds that amplifier in the rig.

## `question.hpp` and `cabinet_question.hpp`

`begin_question()` opens a window that waits for an answer. `draw_cabinet_question()` asks through `CabinetOffers`
whether the old cabinet stays or the new amplifier's own one comes; Escape keeps the old one.

## `capture_window.hpp`

`CaptureWindow` opens over the page with **Capture...**. It saves the test tone at
the length typed or dragged in it, 1 to 120 seconds, lists the recordings and runs `ResponseCapture`
on a thread of its own; `draw()` picks the result up. A file dropped while it is open becomes a
recording. **Write WAV** only writes the files; **Add to this cabinet** also hands them to the page,
which adds each as a response, and is off for a raw one.

## `number_text.hpp` and `number_entry.hpp`

Every number a control shows can be typed. `value_reading()` draws the number and opens a field on a double
click; the right button on a knob, a fader or a slider opens the same field. `NumberForm` says how a value is
written and read, `number_text` holds that arithmetic, and a text that is no number is refused in the field. A
double click on the knob itself still puts it back to its default.

## `gear_fronts.hpp` and `blank_panels.hpp`

`GearFronts` remembers what each slot looks like and what is inside it, until `GearDesk::gear_revision()`
moves. A front has the name a person gave the gear. Blank gear gets its panel from `blank_panel()`, with a
knob for each knob of its code: a pedal grows from two knobs to sixteen, and an amplifier is a head with one or
two rows.

## `panel_library.cpp`, `amplifier_panels.cpp`, `effect_panels.cpp`

`panel_table()` joins the fronts `amplifier_panels()` and `effect_panels()` draw by hand; a new product's
front is a function in one of the two. `control_extent()` says how much of the panel a control takes and
`control_reach()` how far under it its caption stands, which the drawing, the pointer and the tests share. An amplifier has a second panel, its rear, and
`rear_panel_for()` returns it. `GearSide` says which of the two is drawn, and a button at the left of the
amplifier turns it.

`HeadFront` (`head_front.hpp`) builds the front of an amplifier. It places its controls from the upper edge of
the plate, and the builder derives the captions. `HeadRear` (`head_rear.hpp`) builds the rear: the controls the
amplifier has there, between the host's own Trim and Level, which stand at the two ends on every head.
`place_row()`
(`panel_rows.hpp`) puts controls at equal steps along a line, for the pedals, the rack units and the
panels laid out from a product's parameters.

One parameter may have more than one control: the JMC 80's two jacks both set `input`, and each
channel's lamp sets `channel`. `ControlPlacement::step` is the step such a control stands for.

## `enum_table.hpp` and `gear_bodies.hpp`

Whatever differs from one kind to the next stands in one row a kind: the bodies of gear, the measures of a
control, the icons, the fixed boxes of the chain, the strips of the mixer, the menus, the furniture, the
microphones and the materials. `is_in_enum_order()` lets the compiler check such a table, so a kind without a
row is an error and not a wrong drawing.

`body_of()` returns the row of a `PanelShape`: what draws the body, which part of it switches the gear and
whether gear of that shape stands in a row with its neighbours.

## `control_faces.hpp` and `panel_switches.hpp`

`face_of()` returns the `ControlFace` of a `ControlKind`: `draw` paints it on any scale, and `work`
lets the pointer change it. A new kind of control is a new face and a row of measures in `panel_library.cpp`. `gear_art` and `gear_controls` ask
the face and know no kinds.

| Kind | A press |
| --- | --- |
| Knob, Selector, Fader | Drags; a parameter of steps moves one step at a time |
| Toggle | Goes over with two positions; goes to the position pressed, or follows the drag, with more |
| Rocker, Pull | Goes over |
| Button | Puts the switch on its step; pressed in and pressed again, one of two positions springs out |
| Jack, Lamp | Puts the switch on its step |

`panel_switches.hpp` paints the levers, buttons, jacks, lamps and collars, and holds the geometry of a
lever: `lever_tip()` places its tip at a step and `step_beside()` is the inverse.

## `chain_layout.hpp`

`lay_out_chain` places a rig from left to right in a strip 298 units high: the tuner, the stages in
signal order, the mixer and the output. A piece of gear keeps the proportions of its drawing, so a rack unit
lies wide beside a head. A slot let go over a clear place of the chain is removed. The lanes of a stage stand one above the other, and the
layout is symmetric about the strip's centre line. An empty amplifier or cabinet place is drawn as a
place to drop gear, and between two effects there is a gap that opens under a dragged one. A loop's
effects hang below their amplifier's cable. `node_at` and `gap_at` find what a pointer is over, so
the view and the tests read one geometry.

## `room_inspector.hpp`

`RoomInspector` edits one room by number, in the pane beside the 3D view. Its first part follows the
selection: a cabinet's box and pose, a microphone's capsule, pattern, proximity switch and place, the
listener's pose, or a furnishing's place, turn and quantity. A microphone's place is given against a
cone: the distance from the nearer face of the box, aside of the cone's axis and above it, each in
centimetres. A distance under zero stands behind the cabinet. `way_from_box` and `way_from_baffle` convert it,
and `microphone_on_cone` turns the three numbers into a pose that faces the box.

The second part is the room: the shipped rooms, the shoebox's dimensions, a material and a
scattering word per surface, the openings and coverings, and the furnishings with their quantities.
Under them sit the direct-delay choice, the Schroeder frequency the node split its last set at,
Weyl's estimate of the modes under it, and where the HRTF came from. A room of which nothing is heard
is not computed, and a note saying so stands in place of these three. Every edit writes the whole
arrangement through `RoomEdits::arrange_room`, and the rig paces a drag. A dimension that shrinks
under a cabinet, a microphone or the listener moves it inside (`keep_inside`).

## `scene_camera.hpp` and `scene_interaction.hpp`

`SceneCamera` looks at a target from a distance. It circles the target, looks round from where it
stands, moves and pans, and projects a
room point onto a screen rectangle in perspective. `unproject_onto_plane` is the inverse for one
horizontal plane, which is what turns a pointer into a place on the floor or at an item's own
height. An orbit keeps the elevation between 0.10 and 1.50 rad. Looking round may turn the view upward to
-1.40 rad, where a pointer over the horizon has no place on the floor and the call says so.

`scene_interaction.hpp` is the arithmetic of the scene's mouse: `pick_item` finds the marker
under the pointer, the nearer one when two share a pixel; `drag_across` moves an item over the
room at its own height; `drag_height` raises or lowers it by a vertical drag scaled by its depth;
`drag_turn` turns it by a sideways drag, and `turn_toward` turns it until its arrow, whose tip is
`turning_tip`, points at the pointer. Each keeps the whole footprint inside the walls, turned as the item stands. Neither file includes ImGui, so
`test_scene_camera.cpp` and `test_scene_interaction.cpp` in `tests/applications/host_gui/ui` check them
against hand-computed coordinates.

## `studio_view.hpp`

`StudioView` draws every room of the rig on one floor, side by side, or one of them alone.
`plan_studio` stands them along x with a gap between them, and `room_at` finds the room under a
point of the floor. The mouse and the keys are those of the Unity editor's scene view:

| Input | Does |
| --- | --- |
| Left button | Selects; a drag moves the item, with Shift its height, with Ctrl or on its arrow its turn |
| Alt and the left button | Orbits the target |
| Right button | A drag looks round; a click selects and opens the settings |
| Middle button | Pans |
| Wheel | Zooms |
| W, A, S, D, Q, E | Fly ahead, left, back, right, down and up at 3 m/s, three times as fast with Shift |

A furnishing stands on the floor and has no height to change. A cabinet let go over another room's floor moves
to that room. The keys work while the pointer is over the rooms and no text is being typed. The bar under the view
names the room the cabinet stands in, offers the others and isolates the cabinet in a room of its own.

The view itself only joins its parts:

| Part | Does |
| --- | --- |
| `StudioStage` | Holds the rooms on show, where they stand and the camera over them |
| `StudioHand` | Picks, moves and turns what is under the pointer |
| `studio_flight.hpp` | Moves the camera by the pointer, the wheel and the keys |
| `studio_edits.hpp` | The edits the buttons and lists make: another shell, another capsule, one thing more |
| `studio_painter.hpp` | Draws the rooms, what stands in them, their names and the marks |
| `studio_tools.hpp`, `studio_bar.hpp` | The buttons over the view and the bar under it |
| `RoomSaving` | Asks for a name and puts the room on the `RoomShelf` under it |
| `StudioSelection` | The room and the item being worked on |

`room_objects` lists what stands in a room as `SceneObject`s, colored shapes free of ImGui, and
`paint_shell` (`shell_painter.hpp`) draws the floor and the walls the camera sees from inside. `surface_layout` places
the patches on a face, and each material has its own color and joints. `ScenePainter` cuts the shapes
to the view, lights them from one direction and draws them the farthest first. A shape that passes
through another can therefore show a wrong edge; the gear stands apart enough that it does not.

A furnishing without a place absorbs evenly over the room. `spread_out` finds places for those so
that they can be drawn: chairs and people in rows that face the first cabinet, everything else along
the walls. Their number on screen is bounded, and the acoustics never read these places.

## `scene_solids.hpp`

The scene's solid geometry, with no ImGui in it: `cabinet_box` runs a cabinet's box back from
its baffle, `cone_centre` and `cone_outline` place a cone on the baffle, `furnishing_box` stands
a furniture row's nominal box on the floor, `nearest_cone` says which cone a point is nearest
and where it stands to it, `microphone_on_cone` is its inverse, and `cone_label` names a cone
as someone facing the baffle sees it.
`tests/applications/host_gui/ui/test_scene_solids.cpp` checks each against hand-computed coordinates.

## `mixer_model.hpp` and `mixer_view.hpp`

`MixerView` reads the range of each control from the `NodeCatalogue` it is built with.

`mixer_groups` turns the topology and its `HiddenSlots` into the groups the mixer shows, in drawing
order: the cabinets, each room with its microphones, its far sum and its listener, the direct path
and the master. A strip names the slot that holds its level and where its mute and solo live, which
is one input of one bus: a cabinet's are on the cabinet bus, a microphone's on its room's bus or on
the far sum when it is marked far, and the listener's and the direct path's on the amp bus. A group
that has a bus of its own has a mute and a solo too. Every strip but the master's has a power, at the
strip's own slot; the cabinets have one at their bus and a room at its node, which takes its microphones
and its listener with it. The function is pure and `tests/applications/host_gui/ui/test_mixer_model.cpp`
checks it.

`mixer_view` draws each strip as a column: a level fader, pan and delay for a mono strip or
balance and width for a stereo one, power, mute, solo and polarity, and for a microphone its far switch and
a remove button. A strip that is off, by its own power or its group's, is drawn faded. Levels, pans and
flags are written through the rig as they change. The edits that change what the rig computes, a pressed
power, a changed far switch and a removed microphone, go through `MixerDesk` after the last strip is drawn.

Beside every fader stands the strip's level. `MixerDesk::take_strip_peak` reads the largest magnitude
the strip's node has played since the frame before, and a `FallingLevel` per strip jumps to it and falls
back slowly. A strip that plays nothing shows nothing, whatever its fader says.

## `top_bar.hpp`

`TopBar` works on the selected track's rig alone. The preset's name opens the list of the preset
folder, the arrows step through it, and Save writes the rig under the name typed. The SushiDSP mark
stands at the window's centre whatever the two sides hold. A load rebuilds the slot id space from
zero, so `Workspace` hands the rig to the editor again and no view keeps a `SlotId` across it.

## `bottom_bar.hpp`

`BottomBar` holds the input's and the output's level with their meters, the tuner's note, record,
capture, play, stop and rewind, the button of the Tracks page and one for each track, the loop switch, the
position, the metronome, the tempo, the time signature, TAP and the playback speed. The record button's menu holds the take's name, its folder and
the count-in, and the position shows the beats left while bars are counted. A tempo typed by hand ends
whatever tap run was in progress, so the next tap opens a run of its own and does not average across the
change.
