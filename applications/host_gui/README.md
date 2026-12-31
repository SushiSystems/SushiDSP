# `applications/host_gui`, the standalone host

`sushidsp_host_gui` is the application the amplifier models are heard through: it opens an audio
device, builds a rig out of the products in `node_registry()`, draws their front panels, and
records and plays back takes against a timeline. It holds no DSP of its own, and the plugin builds on its
rig. `sd host` launches it. This file records what the
code in this directory does.

## What it owns

| Concern | Brick |
| --- | --- |
| The rig's slots and edges as plain data, and the edits on them | `SlotStore` |
| Turning slots and edges into a graph the audio thread runs, without what is switched off | `RigGraphBuilder`, `node_edges.hpp`, `SilentNode` |
| The recipes of a rig's cabinets, their files and the response each comes to | `SlotCabinets`, `ResponseLibrary` |
| Building a product with a person's parts and code, looking into it and checking it | `GearMaker` |
| The folder of packages, and putting one into the chain | `PackageShelf`, `place_package()` |
| The folder of saved rooms | `RoomShelf` |
| The arrangements of a rig's rooms and the pace they reach their nodes at | `SlotRooms` |
| One rig's edits and the publishing of what they make, over the four above | `SlotGraph` |
| The lanes, the transport, the tempo and the player the audio callback drives | `SessionTimeline` |
| What every lane plays, as data, and every edit of it as a function | `Arrangement`, `arrangement_edits.hpp` |
| The steps back and forth | `ArrangementHistory` |
| Which stretch of which clip a lane sounds | `sounding_clips()` in `lane_composition.hpp` |
| One take and one picture per file, read by a worker | `TakeStore`, `TakeReader`, `WavePeaks` |
| Recording: the count-in, the take, the punch, the capture of what was played | `SessionRecorder`, `TakeRecorder`, `InputCapture`, `takes_of()` |
| Bringing a dropped file in: the drop, the decoding on a worker, the kept copy | `FileDropQueue`, `AudioImportQueue`, `AudioImportCache`, `audio_formats.hpp` |
| Making responses from recordings of a test tone | `ResponseCapture`, `CaptureWorker` |
| The end of the mix | `MasterStrip` |
| Rendering a track into a file and playing that file | `TrackFreezer` |
| The colours of a track | `track_palette.hpp` |
| Reading and writing a rig as a preset | `RigPersistence`: `preset_writer.hpp`, `preset_reader.hpp`, and one codec per part, `slot_codec`, `room_codec`, `rig_shape_codec` |
| The single handle one rig is reached through | `RigController` |
| The tracks: up to eight, each a lane of the timeline with a rig and a strip of its own | `Session` |
| One block of the session, for the device and for the export alike | `SessionRenderer` |
| The project file, a new project, and one track's rig preset | `session_file.hpp`, `project_format.hpp`, `timeline_codec.hpp`, `master_codec.hpp` |
| Which file a project is in, whether it changed, and the copy of unsaved work | `ProjectKeeper` |
| Reading takes, recording into a file and deleting a lane's files | `AudioFiles`: `DiskAudioFiles`, `GuardedAudioFiles`, `InMemoryAudioFiles` |
| Reading and writing the project and preset text files | `TextFiles`: `DiskTextFiles`, `InMemoryTextFiles` |
| The mix rendered offline into a WAV or an MP3 | `SessionBounce`, `Mp3Encoder` |
| The chain: its type, the gear in each stage and the room of each cabinet | `RigTopology` |
| Every edge of a rig, as data | `wire_rig()` in `rig_wiring.hpp` |
| Turning a chain into slots and edges | `TopologyApplier` |
| The record of an edit, which puts the rig back when a step throws | `RigTransaction` |
| Where the cabinets and the microphones stand after an edit | `room_arranger.hpp` |
| Keeping the gear of a path that closes and bringing it back | `path_rest.hpp`, `RestingStage` |
| Turning a format 1 preset's room into a room of the rig | `legacy_room_migration.hpp` |
| The rig that is open for edits, its chain and why the last edit was refused | `OpenRig` |
| The edits of the chain's gear, the selected slot and the copied settings | `ChainEditor` |
| The recipes and the boxes of the chain's cabinets, and an amplifier's own one | `CabinetFitter` |
| The edits of the rooms, and of the mixer's strips | `RoomEditor`, `MixerEditor` |
| The editors of one rig, put together | `RigEditor` |
| The gear that can be placed | `gear_catalogue()`, `GearKind` |
| The folder of rig presets, and the preset of the selected track | `PresetLibrary`, `SessionPresets` |
| The project's file and its export, for the Tracks page | `SessionProject` |
| What works beside the session on show, and the hand-over from one device's session to the next | `SessionCaretaker` |
| The device and the look of the last run | `RememberedSettings`, `host_settings.hpp` |
| The device, the session it plays and the levels between them | `AudioEngine`, `audio_devices.hpp`, `GainRamp` |
| The tuner's tap on the input and its pitch search | `InputTap`, `detect_pitch`, `Tuner` |
| The window, ImGui and the dropped files | `HostWindow` |
| Drawing frames until the window closes | `main.cpp` |
| Every widget, panel, browser and view | `ui/` |

`RigController` is a facade and nothing else: it forwards to the slot graph and the preset codec. It
knows neither the timeline nor the session, so the plugin, which plays one rig, compiles none of the
recorder. A caller that wants only the graph includes `slot_graph.hpp` and links nothing extra.

## What a view may touch

A view of `ui/` takes the narrowest interface that serves it and never the class behind it.

| Interface | What it reaches | Implemented by |
| --- | --- | --- |
| `SlotSettings` | The values, the bypass and the level of a slot | `RigController` |
| `CabinetSound` | What a cabinet's recipe sounds like | `RigController` |
| `CabinetDesk` | A cabinet's recipe, its files, its sound and its export | `RigController` |
| `GearDesk` | The parts and the code of a slot, its stock sound and its check | `RigController` |
| `ChainEdits` | The chain, its selection and the edits of its gear | `ChainEditor` |
| `CabinetOffers` | The question whether a new amplifier takes its own cabinet | `CabinetFitter` |
| `RoomEdits` | The rooms of the rig and what stands in them | `RoomEditor` |
| `MixerDesk` | The strips, their powers, the edits of their wiring and their peaks | `MixerEditor` |
| `AudioLevels` | The input's and the output's gain and peak | `AudioEngine` |
| `ClipLanes` | The names, the colours and the arming of the lanes, and a file or a take put on one | `SessionTimeline` |
| `ArrangementDesk` | What every lane plays, its edits, undo and redo, and the picture of a file | `SessionTimeline` |
| `TapeDeck` | The transport, the tempo, the click and the marked stretch | `SessionTimeline` |
| `TakeDesk` | Recording | `SessionRecorder` |
| `MasterDesk` | The master strip and its meter | `MasterStrip` |
| `FreezeDesk` | The frozen tracks | `TrackFreezer` |
| `TrackList` | The tracks and their strips | `Session` |
| `RigPresets` | The preset of the rig on show | `SessionPresets` |
| `ProjectDesk` | The project file and the export | `SessionProject` |

`Workspace` puts the concrete objects together and hands each view its interfaces, and a view's test
hands it an in-memory one. `SessionCaretaker` holds the project, the presets and the freezer of the
session on show and hands them out as the last interfaces above. Before another device takes the
session apart, `let_go()` drops them; `take_over()` gives the next session its HRTF set, its take folder
and its count-in, and settles the project again when nothing in it was unsaved.

`sd backlog here applications/host_gui` lists the open work.

## Tracks and their rigs

A session is up to eight tracks and starts with one. A track is a lane of the one
`SessionTimeline`, a `RigController` of its own, and a `TrackStrip`:
level, balance, mute, solo and the switch of its rig. Eight tracks are eight live rigs. The window shows the
selected track's rig, and `Session::rig_revision()` moves whenever that rig is another one, so
`Workspace` hands it to `RigEditor::open` and drops every slot id it held.

`SessionRenderer::render` is the one place a block is rendered. For each track it takes the
lane's clips through `TrackPlayer::process_lane`, adds the live input when the track is the
selected one, runs the result through the track's rig unless the rig is off or empty,
scales it by the strip's two gains and adds it to the mix. Then the recorder takes the block, the
master strip works on it, the click is added and the transport advances. While bars are counted in, the
block is rendered in two runs, and the tape rolls from the sample on which the count ends.

A rig that no clip and no guitar feeds keeps running until its output has stayed under -120 dBFS for two
seconds, longer than the gap between two repeats of any delay, and then rests until it is fed again. A
stopped session costs one rig, and a track costs one only around its clips.

A track whose rig is off (`TrackStrip::rig_bypassed`) plays what it is fed as it is, and the rig is not
computed. Its mute is another flag. `set_strip()` publishes the rig again when it is switched on, so it starts
silent and not with the tail it held.

The audio thread reads the tracks through `Session::audio()`, eight entries of atomics. A
removed track's rig is taken out of that table at once and freed two blocks later.

A take is recorded dry onto the armed track, or onto the selected one when none is armed. Arming a track
selects it, so what is played is heard through the rig that will render the take.

Two things are saved. A rig is saved as a preset, from the
top bar: `save_track_rig` and `load_track_rig` write and read the selected track's rig alone,
through `RigController::save_rig_to_json` and `load_rig_from_json`, and leave every lane, the
loop and the tempo as they are. The whole session is saved as a project, described under "The project
document". `new_project` empties the session to one track with an empty rig.

`SessionBounce` renders the mix on a thread of its own. It builds a session of its own from
`session_to_json`'s text, so the device keeps playing the live one, renders from frame zero
to the end of the last clip, and stops when the output has stayed under -90 dBFS for half a
second or ten seconds after the last clip. The master strip holds the mix back by a few frames, and the
file begins after them, on the song's first sample. The export writes a 16-bit or a 32-bit float WAV, or
an MP3
through `Mp3Encoder`, the one class that touches LAME. LAME is LGPL and is linked as a DLL that
sits beside the executable; `cmake/SushiDSPLame.cmake` builds it, on Windows only. `SessionBounce::can_write`
knows what the build has, and the export window lists no MP3 where there is no LAME.

## What a lane plays

An `Arrangement` is plain data: for each lane its clips and the stretches a person chose. Every edit in
`arrangement_edits.hpp` takes one and returns another, and `SessionTimeline::commit` shows the result
and notes the state before it. A state names files and holds no sound, so `ArrangementHistory` keeps 200
of them whole.

A clip names its file, the frame it starts at, the stretch of the file it plays, a level, two fades and
a `layer`, its row. A recording over a clip goes on a row of its own above it and the clip stays where it
was. `sounding_clips()` works out what is heard: at each frame the row a person chose there, or else the
topmost with a clip, and on one row the clip that starts last. Two rows are faded across each other over
480 frames, 10 ms at 48 kHz, where the heard one changes, and two clips dragged over each other on one row fade across all they
share. The result is handed to `SushiDSP::TrackTimeline`, which takes neither a clip inside another nor
three at one frame; a stretch between two joints gives each of them half of itself, so neither occurs.

`with_clip`, which a dropped file goes through, puts the clip on the topmost row it touches.
`with_takes` puts each take of a recording on a new row. `in_order` closes the rows an edit left empty.

`TakeStore` keeps one take and one picture per file, however many clips play it, and lets a file go
when neither the arrangement nor a neighbouring step of the history names it. The host reads files on a
worker (`make_background_take_reader`). A clip appears at once, silent and named, and sounds when its
file is there; `SessionTimeline::reclaim` takes the finished files in once per frame. An export and a
test read on the spot (`make_immediate_take_reader`).

Every file is converted to the session's rate as it is read, by the sinc resampler of the core, and the
length of a clip counts frames of that rate. A project notes the rate it was written at, and its frames
are scaled when it opens at another.

A clip whose `length_frames` is 0 plays all its file holds. That is what a preset row naming only a file
means, and what a freshly dropped file means until it is read.

`WavePeaks` holds the lowest and the highest sample of every 64 frames, and of stretches eight times as
long, level by level, so a drawing reads a few entries whatever the zoom.

## Recording

`SessionRecorder` records onto `ClipLanes::landing_track()`, the armed lane or else the selected one,
and is the only class that turns a recording into clips. The audio thread hands it every block through
`write()`; the recorder never waits for a disk and counts a block it lost.

- **Two files.** `TakeRecorder` writes what was played as `<name>-dry.wav`, which becomes the clip, and
  the mix as `<name>-processed.wav`. A name that is taken gets a number, "-2" and on, so no take replaces
  another. The mix is written before the master strip.
- **Where a take lies.** `SushiDSP::RollLog` notes which timeline frame each frame of the recording ran
  past. `takes_of()` makes a clip of each run, so every pass of a loop is a take of its own. A pass after
  the first counts from half a second on.
- **The delay.** A player hears the tape one output buffer late and the guitar comes in one input buffer
  late. `AudioEngine` tells the recorder the sum, plus what a person set under "Hidden delay" for the
  converters, and a take is moved back by it. The click is mixed in behind the master strip and is
  not held back by it, so the tracks sound up to `MasterDesk::latency_frames()` after the click: 55 frames
  with the ceiling alone at 48 kHz.
- **The count-in.** One or two bars, or none. The tape stands still while they are clicked, and the take
  begins with the tape.
- **The punch.** With the marked stretch set to record only inside it, the whole roll is written to the
  files and the clip shows what lies inside the stretch. Its edges can be dragged out again.
- **The capture.** `InputCapture` keeps the last five minutes of the input in memory, 58 MB at 48 kHz.
  Capture takes the memory from a quarter of a second before its first sound and puts it on the lane: where
  it was played when the tape rolled, or at the playhead when it stood still.

`AudioEngine::prepare` reserves the memory. A session a test builds remembers no input.

## The master

`MasterStrip` is what the mix of the tracks runs through: Program EQ, FET Limiter, a fader and the ceiling
of [`modules/nodes/master`](../../modules/nodes/master/README.md). The first two are the rack units of the
rig, run once a side. Each stage has a switch that fades it in or out over 10 ms, and a stage that is out
does not run.

A new project has the ceiling in at -1 dBTP and the two units out. The ceiling costs 55 frames at
48 kHz, 1.15 ms, on everything the strip passes, the live guitar among it; switched out it costs none.

The loudness meter listens behind the ceiling. The reading of the whole song starts over whenever
the tape starts and rests while the tape stands still; "Measure anew" starts it over by hand.

The strip belongs to the session, so a project holds it and an export runs through it. The recorder
writes its two files before it. The Output slider of the bottom bar is the loudness of the room: it
works in `AudioEngine`, behind the session, and reaches no file.

## Frozen tracks

`TrackFreezer` renders one track at a time with `SessionBounce`, its fader at rest and the master out, into
a 32-bit float WAV under `cache/frozen_tracks/` beside the executable, and has
`SessionTimeline::set_rendered_file` play that file in place of the clips. `TrackPlayer` answers
`LaneSound::Rendered` for such a lane, so the renderer sends it past the rig. The strip stays live.

A frozen track costs a copy out of memory in place of a rig, and 115 MB for five minutes at 48 kHz.

A track thaws by itself when its clips change, when its rig is switched on or off, or when its rig changes.
The rig is compared as its preset text four times a second, and for the selected track alone, since no
other rig can be turned. The guitar still plays through the rig of a frozen track. A project does not hold
a frozen state: it opens with every track live. The files are deleted when a track thaws and when the
session ends.

## The audio thread's boundary

The GUI thread never touches a graph the callback is rendering. Each track's `RigController` publishes a
compiled `RigGraph` into an `RtGraphSlot`, and the callback acquires from that slot once per
block. Every edit, adding a slot, connecting an edge, loading a preset, rebuilds a graph on the
GUI thread and publishes it; the callback picks it up at the next block boundary or keeps
rendering the previous one. Parameter edits do not go that way: a knob writes through
`set_parameter_for_audio_thread()` by index, which is a subscript into the node's own
`ParameterTable`.

## Panels

A node's front panel comes from `ui/panel_library.hpp`. `ui::panel_for()` returns a hand-authored layout
for a node type when one exists: the panel's shape and colors, and a list of controls, each with its
kind, centre and caption line in the panel's own units, placed as on the gear it is drawn after. A
product without one gets a panel laid out
from its parameters. A product that registers in `node_registry()` therefore draws something the day
it registers, and gains a designed panel later by adding one function to `ui/amplifier_panels.cpp` or
`ui/effect_panels.cpp`. `ui/gear_art.cpp` draws
whichever of the two it is handed; it knows no node types.

## Node catalogue

`SlotGraph`, `RigPersistence` and `RigController` resolve a slot's descriptor id through a
`SushiDSP::NodeCatalogue`, which each takes in its constructor. The default is
`registry_node_catalogue()`, so the app behaves as it did when it read `node_registry()` directly;
a test passes an `InMemoryNodeCatalogue` that lists only the products it names. The catalogue
supplies the descriptor, whose `make()` builds the node, so no second port is needed. It must
outlive the rig that reads it.

`Session` takes the same catalogue in its constructor and builds every track's rig on
it. `BounceRequest::catalogue` carries one into the export's own session; null reads the node
registry.

## Dropped files

A WAV dropped on the window becomes a clip at once and is read by the session's worker. Any other song
is decoded first. `FileDropQueue` carries GLFW's paths
into the frame, `AudioImportQueue` runs the decode on a worker, `decode_mp3()` and
`resample_channels()` turn the file into the rig's own rate with the channels it has, and
`AudioImportCache` keeps the result as a WAV beside the executable so the same drop decodes once.
The frame loop collects finished imports and places them as clips. A `.sushidsp` file is copied onto the shelf.

## Assets

`host_folders()` names the folders beside the executable: `assets/ir/default_4x12.wav`,
`assets/hrtf/`, `assets/fonts/`, the presets, the recordings, the projects, the import cache, the frozen
tracks, the packages in `addons`, the saved rooms in `rooms` and the copy of unsaved work. `CMakeLists.txt`
copies the three asset folders next to the binary after a build, and `cmake/SushiDSPPackage.cmake`
installs them beside it in a package. Without the bundled impulse response a
new 4x12 plays its computed response, as every other new cabinet does, without an HRTF set the room keeps
the spherical-head response it builds for itself, and without the fonts the window uses ImGui's own. Each folder's `README.md` says what
belongs in it.

## How it is built

`CMakeLists.txt` lists every source once, in three static libraries and the program over them.

| Target | Holds | Linked by |
| --- | --- | --- |
| `sushidsp_host_rig` | The rig: slots, graph, gear and preset files | The plugin and the library below |
| `sushidsp_host_model` | The session with its files, and what the views compute without drawing | The tests, and the library below |
| `sushidsp_host_views` | The views; needs ImGui | The program, the tests and the benchmarks |
| `sushidsp_host_gui` | `main.cpp`, the window and the audio devices | Nothing |

The first two are built in every configuration, the other two when `SUSHIDSP_BUILD_GUI` and
`SUSHIDSP_BUILD_SDL2` are on.

## Dependencies

Links `SushiDSP::sushi_dsp`, `SushiDSP::node_registry`, the product libraries it draws panels for
(`tubedreamer`, `jmc80`, `program_eq`, `fet_limiter`, `microphone`, `capture`, `master`, `room`),
`SushiDSP::rig_preset`, `SushiDSP::gear_package`, `SushiDSP::gear_runtime`, `SushiDSP::sushi_dsp_sdl2`, `SushiDSP::sushi_dsp_asio`, Dear ImGui, `nlohmann_json` and
`OpenGL::GL`. A build without an ASIO backend lists no ASIO driver and offers the system's output
alone; [the device module](../../modules/foundation/device/README.md) says which backends a build has.

## Notes by file

The source comments in this directory cite the sections below. [`ui/README.md`](ui/README.md)
holds the same for `ui/`.

### `main.cpp`

`main()` logs through SushiLog, which writes each record to stderr from its own thread and
delivers what is queued when the process exits. The host logs under `K_HOST_GUI_LOG_CATEGORY`,
declared in `host_gui_log_category.hpp`. A missing bundled HRTF set, a bundled impulse response
that fails to load, a missing font and a device that fails to open each write one record there; they
are fallbacks and failures, not answers to a command. When `SD_PROFILE_CONFIG` names a profiler
configuration the host runs a session for its whole life.

`main()` sets the C runtime's locale to UTF-8 before it opens a file. ImGui and GLFW hand paths over in
UTF-8 and every port of files takes a path as such text, so a folder named in Turkish opens on a Windows
of any language.

The window's close button does not end the program. It asks `Workspace::ask_to_close()`, and the frames
go on until `is_finished()`.

### `audio_engine.cpp`

`AudioEngine` owns the device, the session and every buffer the callback touches. The members are
declared so that the device is destroyed first: the callback reads the session, the buffers, the
probes and the tuner's tap until the device has stopped, and the destructor stops it before any of
them goes. `connect()` lets the old device go before it opens the next, because
an open ASIO driver and SDL2 both hold process-wide state. The buffers are sized
once per connection, off the audio thread. What opens a device and what builds a session are handed to the
constructor; `main.cpp` gives it the real ones, and a test a device in memory and a session without a
worker.

A session's rate and block size come from the device, so another device needs another session.
`connect()` writes the one on show as project text and reads it back into the new one. The text is kept
while no device opens, so the work outlives a driver that refuses.

The callback takes the guitar's channel, applies the input's `GainRamp`, feeds the meter and the
tuner, renders the session, applies the output's ramp and spreads the rig's channels over the
device's. It counts a block longer than the buffers and outputs silence for it. `poll()` runs once
per frame: it reads the counters of the device, the renderer, the track player, the rooms and the
recorder, and writes one `WARN` per five seconds for the group that moved.

The rig has two input channels, because the Parallel chain takes one per path. A device with one
input repeats it. The rig's output is as wide as the device can take, up to
`RigGraph::K_MAX_CHANNELS`, and `RigGraph` adapts a mono terminal node to that width itself.

A rig holding nothing and a rig whose every slot is bypassed are both a cable; a rig whose every channel
is switched off is silent. The metronome's click is added to the output after both recorder legs are
written and behind the master strip, so it reaches no recorded file and no loudness reading.

### `host_window.cpp`

GLFW delivers an Explorer drop outside the ImGui frame. `HostWindow` keeps the paths until
`take_drops()`, and `TracksView` resolves each one against the lanes as the previous frame drew them.

### `audio_formats.hpp`

`K_FORMATS` in `audio_formats.cpp` holds a row for each kind of file a track takes, with what decodes it. The
file windows, the drop onto a lane and `AudioImportCache` read it, so another kind is one more row.

### `audio_import_cache.hpp`

`import()` writes a partial file first and renames it into place, so a run that dies mid-decode
leaves nothing that could be mistaken for a finished entry.

The entry name reads the source's size and write time through the `SourceStatReader` port of
`source_stat.hpp`. The cache reads the filesystem unless it is given a reader, and a test gives it an
`InMemorySourceStatReader`.

### `response_capture.hpp`

`ResponseCapture` reads a tone and its recordings through `AudioFiles`, computes a response for each channel with
`capture_responses()` and writes it beside its recording as `<recording> IR.wav`, or as
`<recording> ch 1 IR.wav` and on when the recording has several channels. A ready response has 24 bits, a
raw one 32-bit floats. A name that is taken gets a number, so no file is replaced. `CaptureWorker`
(`capture_worker.hpp`) runs it on a thread of its own and hands the result over once.

### `audio_files.hpp`, `hrtf_files.hpp` and `text_files.hpp`

`AudioFiles` is the port to the session's audio files: `read` returns a take, `writer_opener` hands a
recorder or the export the opener of a 16-bit, a 24-bit or a 32-bit float WAV, `exists` answers whether a file
is there, and `remove` deletes one.
`SessionTimeline` and `Session` take it as a reference that outlives them, and `SessionBounce` takes
it through `BounceRequest::files`, which an export and a freeze fill with the session's own; each defaults to `disk_audio_files()`, a `GuardedAudioFiles` in front of `DiskAudioFiles`, which wraps `Take::load`,
`WavWriter` and the filesystem. `InMemoryAudioFiles` keeps the files in memory, writes the 16-bit
or 24-bit value a WAV file of that encoding stores, and is what a test gives a session so that
`place_clip`, the recorders and the export touch no file. `SlotGraph` takes the port in its
constructor too, and `RigController` passes it on; `SlotCabinets` reads the
responses through it and writes the exported ones.

`GuardedAudioFiles` opens, lists, writes and deletes nothing on another computer until `allow()` is given a path
there. Windows signs in to a computer as soon as a path to it is opened, so a preset or a project from a stranger
could collect a sign-in. `allow()` takes what a person chose: a response, a take put on a track, the folder for
takes, an export, or the project or preset file itself, whose computer then serves the files it names. It lasts
until the program ends. A path a document names is never passed to it: such a response is looked for by its hash in the
library, such a take stays on its track silent, and takes go to the host's own folder. A preset's `"ir_folder"`
on another computer is dropped. A drive letter counts as this computer. The plug-in has no way to choose a file, so a
response on another computer does not play in it.

`TextFiles` is the port to the project file and a track's preset file. `read_text_file`,
`write_text_file`, `load_track_rig` and `save_track_rig` take it as a last argument that defaults to
`DiskTextFiles`; `InMemoryTextFiles` is the adapter a test gives them. The refusal is logged by the
free function, so both adapters report it the same way.

`HrtfFiles` is the port to the HRTF asset, a sibling of `AudioFiles` because the asset is not a WAV:
`read` returns its bytes, and `SlotGraph::set_hrtf_path` decodes them with `HrtfSetLoader::decode`.
`SlotGraph` takes it after the audio port and `RigController` passes it on; each defaults to
`DiskHrtfFiles`, and `InMemoryHrtfFiles` is what a test gives a rig. A file that cannot be read is
logged at ERROR under `host_gui` by `set_hrtf_path`, and the live rooms fall back to the spherical
head as they do for a set that does not decode.

### `audio_import_queue.hpp`

The queue runs any `AudioImporter` on its worker. `AudioImportCache` is the one that decodes; a test
gives the queue an `InMemoryAudioImporter` and calls `wait_until_idle()` in place of polling.

### `mp3_decoder.cpp`

A path reaches the decoder narrow from the file browser and UTF-8 from the window's drop
callback. `open_mp3` tries the path as given first; the wide retry is what opens the second
kind.

### `SessionTimeline::place_clip`

`place_clip` shares the take of a file with every clip that already plays it. A file that is known not
to be readable is refused with a message in `error_out` and the lane left as it was. One that a worker is
still to read is placed, and its clip says so when the reading fails.

A lane converts a clip only through a sized reader, so the constructor prepares the player
and no caller can set a speed on an unprepared one.

### `timeline_codec.cpp`

These follow the arrangement view design spec in the version history §8.

A document written before the timeline existed names one file per track row, and the loader reads
that as one clip at frame 0. Such a document carries no tempo either, which meant 120 BPM in 4/4
with the click off; the loader applies those values when the `tempo` object is absent.

The playback speed is part of `"tempo"`. A document without it plays at 1.0.

### `session_file.cpp`

`session_from_json` keeps the session as text before it replaces it, and puts it back when any part of the
document is refused. Half a project on show could be saved over the file it came from.

### `preset_reader.cpp`

`ScratchRig` builds a preset's nodes apart from the rig on show, to read the values each node ends
up with. It sizes its buffer pool from the preset's own node count plus one buffer, and
`RigGraph::compile()` grows the pool when the graph needs more.

### `rig_topology.cpp`

`K_RULES` holds how many lanes a stage has and how many slots each takes, a row per chain type. Lane
0 is the main path. It exists under every chain type and keeps its gear across every switch.

### `slot_snapshot.hpp` and `slot_store.cpp`

`SlotState` holds what a person gave a slot, and both `SlotStore::Slot` and `SlotSnapshot` are built on it. What
is added there is kept when a slot is taken out and put back, and `slot_codec.cpp` says what of it a file holds.
`plays_stock` is no part of it: it is how the gear is heard while two states are compared.

`detach()` finds a slot's one upstream and one downstream neighbor before it erases the slot's
edges, and reconnects them around the gap, port to port. A removal from the middle of a chain never
leaves the two slots that were adjacent to it disconnected.

### `rig_graph_builder.cpp`

An amplifier's effects loop is two edges on its slot: the send leaves by output port 1 and the
return enters input port 1 (`effects_loop_ports.hpp`). The builder makes two nodes for a slot
whose return port an edge enters, the preamp half and the power half, provided its product is a
`SushiDSP::LoopedAmplifier`. A parameter goes to both. `nodes_of(slot)` names the nodes a slot
became. A product without that interface keeps one node, and the loop's effects follow it.
[`EFFECTS_LOOP`](../../docs/design/GUI_UX_REDESIGN/EFFECTS_LOOP.md) says where each amplifier is
cut.

A slot whose descriptor the catalogue does not know builds no node. The builder bridges around it as
it does around a bypassed slot, so audio passes through, in the save's unbypassed build too.

The signal ends at a slot that is switched off. `idle_nodes()` (`node_edges.hpp`) finds what need not run
because of it: the slot, what only it feeds and what only it hears. The graph holds no resting node. Where
it fed a node that runs, a `SilentNode` takes its place, so a bus's inputs keep their order and its mutes
stay with their feeders. A rig in which every node rests is one `SilentNode`, since an empty graph would
pass the guitar through. Switching a slot publishes a new graph, as a bypass does.

### `slot_cabinets.cpp` and `slot_rooms.cpp`

A bypassed slot has no live node. `install()` keeps the recipe, and the node built next is given its sound. A
recipe stays whatever can be read of it: a file that is not there is looked for in the library by the hash of
its sound, and is left out when it is not there either, with one `WARN` naming it. A file is read once for as
long as a slot uses it. `SlotCabinets` owns the `CabinetCompiler` that makes the computed responses. A stored room scene the fresh node refuses is dropped for the node's own scene.

### `stock_cabinets.cpp`

`stock_cabinets()` lists the ready-made cabinets: three plain boxes and those the shipped amplifiers belong to, whose
sources are in [the design](../../docs/design/SUSHIDSP/COMPUTED_CABINETS.md). `cabinet_of_amplifier()` names the
cabinet of an amplifier. `CabinetFitter` brings it to a path without a cabinet when the amplifier is placed or changed.
Where another cabinet stands, the amplifier changes at once and `CabinetOffers` (`cabinet_offer.hpp`) holds the
question open; taking the amplifier's own replaces the recipe and the box in the same slot. `nearest_stock()` finds
the entry a box in a rig came from.

### `cabinet_shape.cpp`

`geometry_of()` turns the build of a recipe into the box a room places. `SlotGraph::set_cabinet_design()` puts that
box into every room the cabinet stands in when its measures or its back change; a room that refuses it keeps the
old one, with one `WARN`.

### `gear_maker.cpp`

`GearMaker` makes every node of a rig, from the catalogue and the slot's `GearDesign`. A program its
`ProgramLoader` refuses leaves the socket stock, with one `WARN`. `open()` builds a node beside the rig and
prepares it, since the lists of parts and sockets exist only on a built node; the window asks for them when
`gear_revision()` changes. A design that cannot be built is refused with the reason and the slot keeps what it
has.

### `slot_graph.cpp`

`restore()` writes a snapshot's values over the defaults `add_node()` already seeded, the way a
preset's values layer over a fresh slot's defaults.

`publish()` keeps a slot whose descriptor the catalogue does not know. The slot stays in the order
with its descriptor id and stored values. `publish()` logs one `WARN` naming the descriptor id the first time it finds the slot
unknown. `RigPersistence` writes the slot back where it sits in the order, with its values, and reads
it back from a preset of format 2 or later; the gear view shows its id in place of a panel. A format 1
preset that names an unlisted type is still refused.

### `TopologyApplier`

`RigTransaction::roll_back` publishes the rig again after every rollback. The model it
publishes compiled once before the edit, so a failure there leaves the old graph playing;
`roll_back` logs it as one `WARN` and returns.

`switch_chain_type` fills a path that opens with a copy of the main path's gear, parameter
values included, so a split starts from what was already being heard and not from silence. A path
that closes is recorded first (`rest_stage`) and its slots leave the rig; the same path opened again
gets its own gear back (`wake_stage`).
[`RIG_MODEL`](../../docs/design/GUI_UX_REDESIGN/RIG_MODEL.md) records the behaviour.

## The wiring of a rig

`wire_rig()` returns every edge of a rig with its ports, in connect order, every slot that reads the
rig's input, and what feeds each input of each bus. It is a pure function of the topology, the
hidden slots and the microphones marked far. `TopologyApplier` creates the hidden slots, connects
the edges and moves each bus's mute and solo flags to the input their feeder now holds
(`remap_flags`), because a bus keeps those flags by input index and an added or removed feeder
shifts the indexes.

```
input -> Input stage -> Shared stage -+-> path 1: Preamp -> Amplifier (Loop) -+-> cabinet lane 1
                                      +-> path 2: ...                         +-> cabinet lane 2

cabinet lane k: Cabinet -> Cabinet effects -+-> cabinet strip k -> cabinet bus
                                            +-> the room the cabinet stands in

room r: port 0      listener      -> listener strip r
        port 1 + m  microphone m  -> microphone -> its strip -+-> room bus r
                                     marked far -> room sum r -> room strip r -+

direct path: input, or path 1 after its Preamp stage -> Direct input stage -> DI strip

cabinet bus + room buses + listener strips + DI strip -> amp bus -> Master stage -> master strip
```

- **Cabinet lanes.** A single path feeds both of its cabinets; every other chain type has one
  cabinet per path. A lane is routed when it holds gear, and always on a path of its own. A
  cabinet's impulse response is already a close microphone's capture, so its strip is a signal in
  its own right: a new rig starts with the cabinets on and the listener and the direct path switched
  off, and sounds as its cabinets do until one of them is switched on. The room is not computed until
  its listener is switched on or a microphone stands in it.
- **Rooms.** `RigTopology::cabinet_room` says which room a lane's cabinet stands in, and the applier
  keeps one `sushidsp.room` slot per room in use, three at most. A cabinet that moves takes along
  the microphones standing closer to it than to any other cabinet of its room. A room closes when
  its last cabinet leaves.
- **A microphone** is two slots the applier owns: a `sushidsp.microphone`, which carries the
  pattern, the proximity switch, the polarity and the far flag, and a `sushidsp.channel_strip`.
  `add_microphone` and `remove_microphone` are the only way they come and go; the rig takes eight
  over all its rooms, and a ninth is refused with a reason.
- **The Parallel chain** is two mono paths. The left one reads input channel 0 and the right one
  channel 1, and the applier pans their cabinet strips hard left and hard right when the chain type
  is chosen. `RigGraphBuilder` passes each head slot's channel to `RigGraph::bind_input`.
- **The strips.** A microphone and the direct path use the mono `sushidsp.channel_strip`. The
  cabinets, the listeners, the far sums and the master use `sushidsp.stereo_strip`.

A room's placements live in the room slot's `SushiDSP::Room::Arrangement`
(`RigController::room_arrangement`, `set_room_arrangement`). On every apply the applier brings each
arrangement in line with the rig: one source per cabinet that stands there and one microphone per
microphone slot, each new one at a default pose, each known one where it stood. It copies a
microphone's pattern and proximity switch from its slot into the arrangement, since the room's
solve reads them. A failed apply puts the arrangements back with everything else.

After each apply the applier records the rig's `RigShape` (`rig_shape.hpp`) through
`RigController::set_shape`: the topology and every hidden slot. A preset carries it, and a loaded
rig hands it back, so `TopologyApplier::adopt` keeps the hidden slots a preset saved with their
levels, pans and flags.

## Settings file

`settings.json` stands beside the executable and holds what the host remembers between two runs.
`RememberedSettings` reads it once at the start and writes it when a value in it changes. A file that
does not parse costs one `WARN`, and the host starts with its defaults, as it does without a file.

| Key | Holds |
| --- | --- |
| `"format_version"` | 2 |
| `"look"` | The name of the look; empty for the first one |
| `"extra_latency_ms"` | The delay a device does not report, in milliseconds; a take is moved back by it |
| `"count_in_bars"` | How many bars are counted before a take: 0, 1 or 2 |
| `"device"` | The last device that opened, absent before the first: `"driver"`, and `"input"` and `"output"`, each `"left"`, `"right"` or `"stereo"` |

| Version | What a reader does | How it differs |
| --- | --- | --- |
| 2 | Reads and writes it | The current one |
| 1 | Reads it, with no extra delay and the count-in of a new host | No `"extra_latency_ms"` and no `"count_in_bars"` |
| Higher | Refuses it, naming both versions | Unknown |

A remembered device is opened at the start. When it does not open, the settings window comes up with
the reason in it.

## The project document

A project is a file ending in `.sdproject` that holds a whole session as JSON. It starts as a preset of
the first track's rig, described under "Preset format", and adds the timeline and the other rigs.

| Key | Holds |
| --- | --- |
| `"format_version"` | 4 |
| `"sample_rate"` | The rate the frames below count at, in Hz |
| `"track_count"`, `"tracks"` | One row a lane: `"index"`, `"name"`, `"color"`, `"path"`, `"gain"`, `"pan"`, `"muted"`, `"soloed"`, `"clips"` and `"choices"`; `"path"` is read only when `"clips"` is absent |
| A clip | `"path"`, `"start_frame"`, `"take_offset"`, `"length_frames"`, `"level_db"`, `"fade_in_frames"`, `"fade_out_frames"` and `"layer"` |
| A choice | `"begin_frame"`, `"end_frame"` and the `"layer"` heard between them |
| `"span"` | The marked stretch: `"begin_frame"`, `"end_frame"`, `"looped"` and `"punched"`; absent when none is marked |
| `"tempo"` | `"bpm"`, `"beats_per_bar"`, `"beat_unit"`, `"metronome_enabled"`, `"metronome_level"` and `"playback_speed"` |
| `"take_folder"` | Where takes go; absent for the host's own folder |
| `"track_rigs"` | One row a track: `"index"`, `"strip"`, `"preset_path"` and, from the second on, `"rig"` |
| A `"strip"` | `"level_db"`, `"pan"`, `"muted"`, `"soloed"` and `"rig_bypassed"`, which is true while the rig is off |
| `"master"` | `"equalizer"` and `"limiter"`, each `"on"` and its `"values"` by parameter id, then `"level_db"`, `"ceiling_on"` and `"ceiling_db"` |

| Version | What a reader does | How it differs |
| --- | --- | --- |
| 4 | Reads and writes it. A document without `"master"` gets the strip of a new project | The current one |
| 3 | Reads it. A track that was off was silent, so its rig is off, it is muted and it is not soloed | A strip has a `"switched_off"` too |
| 2 | Reads it with every track on | No `"switched_off"` |
| 1, or no `"format_version"` | Reads it, its loop as the marked stretch | `"loop"` in place of `"span"`, written only while it looped; clips without a level, fades and a row |
| Higher | Refuses it before the session is touched, naming both versions | Unknown |

A file without `"track_rigs"` opened as a project is one rig: its rig becomes the first track's
and its other lanes become tracks that pass their audio by an empty rig. A clip on the first lane of such
a file runs through the rig.

`ProjectKeeper` compares the document with what its file holds, so "unsaved" means that the text differs.
While it does, a copy is written to `recovery.sdproject` beside the executable once a minute, and the copy
is deleted when the program ends in order. A copy that is there at the start was left by a run that did
not; the window offers to bring it back or to throw it away, and writes no other until one is chosen.

## Saved rooms

`RoomShelf` keeps a room a person saved as a JSON file ending in `.sdroom`, in the folder `rooms` beside the
executable. The file is named after the room, and `RoomShelf` replaces a room of the same name.

| Key | Holds |
| --- | --- |
| `"format_version"` | 1 |
| `"name"` | What the room is called |
| `"room"` | The shell, its patches and furnishings, the listener's pose and the first cabinet's, as the room of a preset holds them (`room_scene_to_json`) |

The microphones are not kept, and moving into a saved room takes the rig's own along as a shipped room does.

| Version | What a reader does | How it differs |
| --- | --- | --- |
| 1 | Reads and writes it | The current one |
| Any other | Leaves the room out of the list and logs both versions | Unknown |

A file that is no room, or holds one the room node would refuse, is left out and logged as well.

## Preset format

A preset is the `"nodes"` document `SushiDSP::rig_preset` writes, with the host's own keys beside
it. `"format"` names the host's format. This build writes 6.

| Format | What a reader does | How it differs |
| --- | --- | --- |
| 6 | Reads and writes it | The current one, below |
| 5 | Reads it | No `"build"` and no `"microphone"` in a cabinet's recipe, and no `"box"` in a room |
| 4 | Reads it, `"cabinet_ir"` as a recipe of that one file at rest | `"cabinet_ir"` in place of `"cabinet"`, and no `"gear"` |
| 3 | Reads it with every slot on | No `"switched_off"` |
| 2 | Reads it. Each path's slots go to the stage their kind belongs in, the slots after the join to the Master stage, and the one room becomes room 1. A direct path that joined behind the master effects joins in front of them, and the log says so | `"shape"` holds `"branches"`, `"post"`, `"di"`, where the direct path joins, and one flat `"hidden"`; an edge has no `"to_port"` |
| 1, or no `"format"` | Reads it as one path, slot by slot | No `"edges"` and no `"shape"`; a room is a slot of the chain |
| Higher | Refuses it before the rig is touched, naming both numbers | Unknown |

A slot of an older preset that finds no free place in its stage is dropped, and so is the gear of a stage no
word names; the log counts them. An unknown chain type or tap is read as the first one, with a warning.

| Key | Holds |
| --- | --- |
| `"format"` | 6 |
| A node | `"id"`, `"type"`, `"params"` and `"inputs"`, then `"gear"`, `"cabinet"`, `"bypassed"` and `"switched_off"` where they are set |
| A node's `"gear"` | What a person changed inside it, as [`gear_package`](../../modules/session/gear_package/README.md) writes it, the code included |
| A node's `"cabinet"` | The cabinet's recipe, as the same module writes it: `"responses"`, each with its `"file"` and `"hash"`, the `"build"` and `"microphone"` of a computed cabinet, and the settings of the whole |
| `"edges"` | Every edge as `{"from", "to", "port", "to_port"}`, because a node's own `"inputs"` carries no port. `"to_port"` 1 on an amplifier is its loop's return. |
| `"ir_folder"` | The folder the browser of impulse responses opens in; absent when none was chosen |
| `"shape"."chain_type"` | `"single"`, `"two_way"`, `"three_way"` or `"parallel"` |
| `"shape"."di_tap"` | `"input"` or `"effects"` |
| `"shape"."cabinet_rooms"` | The room number of each of the three cabinet lanes |
| `"shape"."stages"` | One row per stage that holds gear: `"stage"`, `"lane"` and `"slots"`, as node ids. The stages are `"input"`, `"shared"`, `"preamp"`, `"amplifier"`, `"loop"`, `"cabinet"`, `"cabinet_effects"`, `"direct_input"` and `"master"`. |
| `"shape"."mixer"` | `"cabinet_strips"`, `"cabinet_bus"`, `"di_strip"`, `"amp_bus"`, `"master_strip"` and the two buses' `"..._feeders"` |
| `"shape"."rooms"` | One row per room: `"room"`, `"listener_strip"`, `"bus"`, `"room_sum"`, `"room_strip"`, their feeders, and `"microphones"` as `{"microphone", "strip"}` |
| `"shape"."resting"` | One row per stage of a path the chain type does not open, absent when none rests: `"stage"`, `"lane"`, `"gear"`, and for a cabinet stage `"cabinet"`. A row of `"gear"` holds `"type"`, `"params"`, `"gear"`, `"cabinet"`, `"bypassed"` and `"switched_off"`, as a node does. |
| A resting stage's `"cabinet"` | Where the cabinet stood: its `"id"`, the `"room"` it stood in, `"stood_alone"` when that room closed with it, its mixer `"strip"`, and the room's `"microphones"` as `{"id", "microphone", "strip"}` |
| A room node's `"room"` | The arrangement: the shell and the listener as a scene writes them, then `"sources"` and `"microphones"`, each row a pose with the `"node"` it stands for. A source row adds `"cabinet"`, one of `"1x12"`, `"2x12"` and `"4x12"`, or a `"box"` with the measures and the opening of any other; without either it is the shell's cabinet. A microphone row adds `"pattern"`, `"proximity"` and `"model"`, the key of a shipped microphone, which is the flat reference when left out. A furnishing row that has a place adds `"position"`, its x and y in metres, and `"yaw"`. |

The nodes of a preset from format 2 on are read alone and its edges come from `"edges"`, so the
rig's own publish is what checks the graph. An amplifier whose loop is in use is written once. A node
whose `"type"` the catalogue does not list is set aside before the read and restored as an
unavailable slot, in the file's order, with its `"params"`, `"gear"`, `"cabinet"`,
`"bypassed"` and `"switched_off"`; a save writes it back with those keys. A format 1 preset is read whole and compiled first.

A format 1 room was a slot of the chain with `listener`, `level` and `mix` parameters. Loading
one takes the room out of the chain, bridges what fed it to what it fed, and keeps it as a
`LegacyRoom` for `RigController::take_legacy_room`. `migrate_legacy_room()` turns
that into a room of its own: the shell and the poses, the listener or one microphone as its
receiver, the old level on that receiver's strip, and the cabinets muted, because the old chain
ended in the room. A microphone's strip gets 3 dB more than the old level, since a centred strip is
3 dB down a side and the old room put its microphone on both channels at full level. The old
`mix` is not carried: the room has no dry path. Each step is logged.

## Designs

<!-- designs:begin -->
- [GUI_UX_REDESIGN](../../docs/design/GUI_UX_REDESIGN/README.md): The standalone host window: the device panel, the transport, the rig chain editor and the workspace.
<!-- designs:end -->
