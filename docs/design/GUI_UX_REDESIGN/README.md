# Host GUI/UX redesign

**Status:** Open — phases 1, 3-18 to be verified
**About:** The standalone host window: the device panel, the transport, the rig chain editor and the workspace.
**Modules:** applications/host_gui, modules/nodes/master

## Problem

A person who knows a current amplifier suite opens the host and finds a different instrument. The
chain is a list of boxes with one amplifier path, or a split whose branches hold anything in any
order. There is no place for an effects loop, for a cabinet's own effects or for the direct path. The gear
is drawn as a plate with knobs on a grid, captions and controls do not line up, and nothing on
screen says whose program it is.

The rooms are the part the reference suites lack: `modules/nodes/room` renders a real room with
its materials and furniture, and the host reached it through a pane beside the rig, one room for
every cabinet.

The owner's four requests set the scope:

1. The rig, its interface and the way it is worked are those of the reference suite.
2. SushiDSP has a look of its own.
3. The rooms fit into that interface in 3D, with shipped rooms and free editing, and a cabinet
   stands with the others or alone in a room of its own.
4. No product carries a real brand or model name.

## Solution

| Subject | Decision | Page |
| --- | --- | --- |
| Look | Dark and Light slate themes matching the Sushi Systems brand palette, one typeface, gear drawn as vector shapes, one set of controls | [LOOK](LOOK.md) |
| Rig and window | A chain of named stages, four chain types, one window laid out as the reference's | [RIG_MODEL](RIG_MODEL.md) |
| Rooms | Each cabinet stands in a room; rooms are edited in 3D in the place of the gear view | [STUDIO](STUDIO.md) |
| Effects loop | The amplifier runs as two nodes while its loop holds an effect | [EFFECTS_LOOP](EFFECTS_LOOP.md) |
| Recorder | Eight lanes to record, correct, master and export on; a speed that keeps the pitch is planned | [RECORDER](RECORDER.md) |
| Workshop | A cabinet mixed from its microphones, an amplifier opened, changed and baked into a file | [WORKSHOP](WORKSHOP.md) |

Decisions of the owner that bind every page:

- The dark theme is `Dark` and the light one `Light`, using the Sushi Systems slate palette and `#f0a500` accent.
- The product names are changed lightly, and the change covers ids, folders, classes and tests.
- The effects loop is a real one, between the preamp and the power amplifier.
- `sushidsp.cabinet` is the only cabinet path. No amplifier carries a cabinet of its own, so a rig
  that wants one places it.

## Literature review

- The reference suite's user manual, its chain, gear, mixer and cabinet pages. Taken: the stages of
  the chain and the slots each holds, the chain types, what a click, a drag and a right-click do,
  and the order of the mixer's strips.
- Reviews of the same suite in the music press, read for what its users praise and miss. Taken:
  the chain stays on screen while the gear above it changes, and a cabinet's room is a picture that
  nobody can walk through, which phase 5 answers.

## Design

### The window

```
+-----------------------------------------------------------------------+
| top bar: preset, step, save, open | SushiDSP | tracks, settings       |
+-----------------------------------------------------+-----------------+
| the selected gear, the studio, the mixer, the tuner | gear selector   |
+-----------------------------------------------------+                 |
| the chain, with the four chain types at its left    |                 |
+-----------------------------------------------------+-----------------+
| bottom bar: input, output, tuner, transport, tempo                    |
+-----------------------------------------------------------------------+
```

The chain never leaves the screen while a rig is worked on. What stands above it follows the
selection: an amplifier alone, a pedal among the pedals of its stage, or the studio when the
selection is a cabinet. The mixer and the tuner take the same place. The recorder's tracks replace
the gear and the chain together, since a take is arranged and not dialled in.

### What phase 1 left in place

- The device list comes from `SushiDSP::AsioDriverCatalogue` and SDL2.
- The transport, the metronome and the tap tempo keep their behaviour and stand in the bottom bar.

### What replaces phase 2

A split's branches held any gear in any order, and pre and post stages held the rest. The stages
of [RIG_MODEL](RIG_MODEL.md) replace both. The dragged dividers between the panes are gone from
the rig view: the window scales as one piece, so the gear keeps its proportions. The Pitch field
that was drawn disabled is not drawn, because the player has no pitch shift.

### What is kept between two runs

The host remembers the audio device that last opened and the look, in one `settings.json` beside the
executable, and opens that device at the start. A device that is gone brings up the settings window with
the reason. The rig itself is kept in presets and the recorder's work in projects, both written when a
person asks. Work in no file is asked about when the window closes, and a copy of it outlives a crash.

### What a view knows

A view is handed interfaces cut to what it shows, such as `MixerDesk` or `RoomEdits`, and never the rig,
the session or the device behind them. A view can then be tested with an in-memory rig and drawn without
a device. `Workspace` puts the concrete classes together and orders the frame. The settings, the rig's part
of the window and what works beside the session are units of their own.

### Units

`applications/host_gui/README.md` lists the units of the model and `ui/README.md` those of the
window. Arithmetic lives in units that include no ImGui, the chain's layout, the floor plan of the
rooms and the mixer's groups among them, and the tests read those.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | Audio-device panel, main window layout, splitter automation, transport bar, mini-DAW panel, cabinet node | built |
| 2 | Rig chain editor and workspace redesign: resizable workspace, chain types, gear browser grid. Phases 3 to 6 replace it | withdrawn |
| 3 | Look: the Dark and Light slate themes, the bundled typeface, drawn gear and one set of controls | built |
| 4 | Rig model and window: stages, chain types, gear selector, gear view, chain, mixer, tuner, presets | built |
| 5 | Studio: every cabinet in a room of its own or a shared one, edited in 3D, with shipped rooms | built |
| 6 | Effects loop: an amplifier runs as preamp and power amplifier with the loop's effects between them | built |
| 7 | Recorder, recording: the selected track, latency, count-in, takes, loop and punch, kept work | built |
| 8 | Recorder, editing: waveforms, a selection, trim, split, copy, fades, undo, keys | built |
| 9 | Recorder, page: inspector, track headers, a ruler with a loop, files chosen from a list | built |
| 10 | Recorder, master: equalizer, limiter, ceiling, loudness meter, in the project and the export | built |
| 11 | Recorder, speed: files read off the window's thread, frozen tracks, measured frame and block times | built |
| 12 | Recorder, practice: playback speed that keeps the pitch, and transpose | planned |
| 13 | Workshop, cabinets: the microphones page, import and export; needs SUSHIDSP phase 19 | built |
| 14 | Workshop, gear: the inside of an amplifier, the bake and the shelf of packages; needs SUSHIDSP phases 20 and 21 | built |
| 15 | Capturing a cabinet: a response made from a recorded sweep, or from one played and recorded in the window; see [the workshop](WORKSHOP.md) | building |
| 16 | Workshop, box: the page a cabinet is built on and the computed microphones on the responses page; needs SUSHIDSP phase 24; see [the workshop](WORKSHOP.md) | built |
| 17 | Workshop, cabinet in 3D: the view that is turned by hand, the coverings, the amplifiers' own cabinets, and the page a cabinet opens on; needs SUSHIDSP phase 25; see [the workshop](WORKSHOP.md) | built |
| 18 | Workshop, cabinet in the chain: the flat picture, an amplifier that brings its own cabinet or asks, the layouts in one list, the room worked as in the Unity editor, and microphones behind the cabinet; needs SUSHIDSP phase 25; see [the workshop](WORKSHOP.md) | built |

### Work

<!-- work:begin -->
No open work.
<!-- work:end -->

## Open questions

- The Parallel chain has no stage that both of its paths share, as the reference has none.
- Whether phase 12 of [RECORDER](RECORDER.md), time stretching that keeps the pitch, is built; the owner
  decides once the page has been used.

