# Recorder

The tracks page: eight lanes, each with a rig of its own, that a guitarist records ideas onto,
corrects and exports. The model is `SessionTimeline` on `modules/nodes/capture`; the page is
`applications/host_gui/ui/tracks_view.cpp`. Phases 7 to 12 of the topic belong to this page.
[`applications/host_gui/README.md`](../../../applications/host_gui/README.md) records how the parts work.

## What a page for ideas needs

| Subject | Need | Reason |
| --- | --- | --- |
| Which lane | Record works without arming anything | The hands are on the guitar |
| Timing | A take lies where it was heard | The player hears a frame one output buffer late and the note arrives one input buffer after that: 10.7 ms at 256 frames and 48 kHz, plus the converters |
| Loop | Every pass is a take of its own | Passes behind each other on the lane cannot be compared |
| Overlap | A take over a clip is kept on top of it | A refused take is a lost one |
| Unsaved work | A question on the way out, and a copy after a crash | A session is hours of playing |
| Editing | Trim, split, copy, fade, change of lane and undo | An idea is a phrase cut out of a take |
| Sight | A waveform, while a take is recorded too | A phrase is found by eye |
| Keys | The transport and every edit | A hand on the neck leaves one for the keyboard |
| Files | Projects and exports chosen from a list | A typed path is a guess |
| Waiting | Files read off the window's thread | The window stands still while a long song is read |
| Load | A track costs a rig only while it sounds | Every sounding track is a whole amplifier model |
| Master | A strip a project holds and an export runs through | An export has to stand beside other songs |

## What the reference does

The reference suite's recorder shows eight lanes under the same top and bottom bars. At the left stands
an inspector of the selected track: its rig's switch, three tone knobs, pan, a fader with a meter, and
record, mute and solo. Beside it each lane has a short header with level, pan and the same three
switches. A clip fills its lane in the track's colour, with the waveform across it and the file's name
in a corner. The loop is a span with two handles on the ruler. Three tools stand over the lanes: follow
the playhead, cut and snap. The bottom bar adds a playback speed and a transpose.

A review praises that it is learnt in minutes and calls its editing basic. On the maker's forum one user
reports a level that is too low when it records and dropouts from the fourth track on. The gaps this design
fills are takes, a capture of what was played before Record, a track that costs nothing once it is frozen,
and a loudness reading.

## Phase 7: recording

- **Record needs no preparation.** It records onto the armed lane, or onto the selected one when none is
  armed.
- **A take lies where it was heard.** The device reports its input and output buffers, and the clip's
  start is moved back by both. A field in the settings window adds what a converter hides.
- **Count-in.** One or two bars of click before the tape rolls.
- **Takes.** A lane holds takes on top of each other. A new recording over a clip becomes the top take
  and the others stay under it. Each pass of a loop is a take of its own. A lane opens to show its takes, and a
  drag over a stretch of one makes that stretch heard. A clip that is dropped or moved stays on the row it
  lands on and cross-fades there; only a recording opens a new row.
- **Punch.** With a stretch marked on the ruler and punch on, the tape rolls from before the stretch and
  the clip shows what was played inside it. The files hold the whole roll, so its edges can be dragged out.
- **Capture.** The dry input of the last five minutes stays in memory, 58 MB at 48 kHz. One button puts what
  was just played onto the lane: where it was played when the tape rolled, or at the playhead.
- **Kept work.** The project is written beside the program every minute while it changes and offered
  again after a crash. Closing the window with unsaved work asks.

## Phase 8: editing

- A clip shows its waveform, from levels of smallest and largest samples that a worker computes once per
  file. A take that is being recorded grows on its lane.
- A click selects, Shift adds, a drag over empty lanes selects what it touches. An edge drag trims, a
  corner drag fades, and a drag moves a clip along and across lanes. Two clips that overlap cross-fade.
- Split, duplicate, copy, paste, delete and a level per clip.
- Undo and redo hold whole lane states. A lane is a short list of clips that names its files, so a step costs
  a few kilobytes, and no audio is copied or changed.
- The grid follows the zoom down to sixteenths and triplets. Alt lifts the snap while a drag lasts.

| Key | Does | Key | Does |
| --- | --- | --- | --- |
| Space | Play, stop | Ctrl+Z, Ctrl+Y | Undo, redo |
| R | Record | Ctrl+D | Duplicate |
| Home | To the start | Ctrl+X, Ctrl+C, Ctrl+V | Cut, copy, paste |
| L | Loop the selection | Ctrl+A, Delete | Select every clip, remove |
| S | Split at the playhead | Ctrl+N, Ctrl+O | New project, open |
| Ctrl+T | Add a track | Ctrl+S, Ctrl+Shift+S | Save, save as |

## Phase 9: the page

The page is drawn with the controls of the rest of the window: the master at the left, a header per lane, lanes
that fill the height, and the loop as a span on the ruler. Projects and exports are chosen from the list the
file browser already draws.

- **Menus.** The bar over the lanes holds File, Edit, View, Track, Transport and Options, in the order of other
  programs, and every command of the page stands in one of them with its key. Beside them stay the few buttons
  used while editing: undo, redo, split, snap, follow and zoom.
- **The right button** on a clip, on an empty lane and on a header opens the commands that apply there.
- **A track is worked in its header:** its name, switches, pan, level and meter, and in a high lane its rig. A
  double click on the header opens a window with the whole strip, and one on a clip opens its level and fades.
- **An empty track is removed at once.** One that holds clips asks what to do with their files.

## Phase 10: the master

A master strip follows the eight tracks: Program EQ, FET Limiter, a fader and a ceiling. The two units and
the ceiling can be switched off. The ceiling is a look-ahead limiter that keeps the true peak under a chosen
level, -1 dBTP at first. A meter reads the peak and the loudness that ITU-R BS.1770-5 defines, over the last
seconds and over the whole song. The strip is saved with the project and heard in the export. The Output slider
stays what it is, the loudness of the room, and touches no file.

**The ceiling and the meter are a module.** `modules/nodes/master` holds both, beside the capture module
and under the same rules: no allocation on the audio thread, and trap tests that say so. The plugin can use
them without the host. They are no `AudioNode`, because a rig has no place for a second end.

**The ceiling delays the guitar.** It has to know a peak before it arrives, which costs 1.15 ms on
everything the strip passes. Sound takes as long over 40 cm of air. The switch takes the delay out.

## Phase 11: speed

- Files are read by a worker. A clip appears at once and fills in.
- A track with nothing to play and nobody playing into it is skipped once its rig's tail has ended.
- A frozen track plays a file its rig was rendered into, and thaws when its rig or its clips change.
- Every file is converted to the session's rate as it is read.

## Phase 12: practice

A song played at half speed keeps its pitch, and a transpose of up to twelve semitones changes the pitch
and not the time. Both need a time-stretching kernel in `modules/foundation/math`. The varispeed of
today stays as a choice, because it is exact.
