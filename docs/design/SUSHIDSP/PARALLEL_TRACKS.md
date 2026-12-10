# The parallel tracks: phases 12 to 15

The parallel tracks run beside phases 1 to 8 because nothing in them touches the circuit core.

## Phase 12: stereo, tracks and playback

Spec the stereo tracks design spec in the version history, plan
the stereo tracks plan in the version history. It is the graph's channel routing, a
capture module and the host. "The studio path" describes what it built.

| Step | What it builds | State |
| --- | --- | --- |
| 0 | `RigGraph` routes as many channels per edge as its two nodes declare; `channels_adapt()`, `live_buffer_count()`, `K_MAX_CHANNELS = 2` | built |
| 1 | `routing::PanNode` on a constant-power law, the same table in `ChannelSelection`, two output channels from both hosts' devices | built |
| 2 | `modules/nodes/capture`'s recording half, `Take`, `TrackRecorder`, `RecordingBus`, and `io::WavWriter` | built |
| 3 | `Transport` and `TrackPlayer`: eight tracks, gain, pan, mute, solo, and a loop range packed into one 64-bit word | built |
| 4 | The host: a stereo output, record and play in the callback, a transport bar, a track panel, the re-amp input switch, the preset's track list and loop range | built |
| 5 | OGG export through `libvorbis`/`libogg`, inside `applications/host_gui` only; written up once a user asks for it | planned |

## Phase 13: the arrangement view

Spec the arrangement view design spec in the version history, plan
the arrangement view plan in the version history. It continues phase 12 with musical time: a
tempo grid, clips on lanes and a playback speed. "The timeline path" describes what it built.

| Step | What it builds | State |
| --- | --- | --- |
| 0 | `MusicalClock`, the frame-to-bar-and-beat map in 32.32 | built |
| 1 | `Metronome`, a click on every beat on the monitor path only | built |
| 2 | `TakeLibrary`, `TrackTimeline`, `VariRateReader`, `Transport`'s speed, and `TrackPlayer` mixing clips at that speed | built |
| 3 | `ui::TimelineScale` and the arrangement view: the ruler, the lanes, the clips, the tap tempo | built |
| 4 | `FileDropQueue` and the two drop routes, both through one `route_file_drop` | built |
| 5 | The session: clip placement, the armed frame, the tempo and the playback speed | built |
| 6 | mp3 import: `dr_mp3`, a worker thread, the rig's rate, a cached float32 WAV | built |

## Phase 14: room acoustics

Spec the room acoustics design spec in the version history, plan
the room acoustics plan in the version history. `modules/nodes/room` needs the
graph's stereo routing and nothing from the circuit core. "The room path" describes what it built.

| Step | What it builds | State |
| --- | --- | --- |
| 0 | `BandResponse`, `Materials`, `AirAbsorption`, `BandResponseFit`, `RoomScene`, `ImageSourceSolver`, `EarlyTapSet` | built |
| 1 | `EarlyReflectionRenderer`, `RoomRenderSet`, `RoomHost`, and `RoomNode` swapping sets under a raised cosine, registered as `sushidsp.room` | built |
| 2 | `EyringDecay`, `LateReverbDesign`, `FdnDesign` and the 16-line Hadamard `LateReverb` | built |
| 3 | `ModalSolver`, `ModalBank`, `CrossoverPair`, the seam at f_s and the level match across it, in both quality modes | built |
| 4 | `CabinetDirectivity`, `MicrophoneModel` and the `listener` parameter; the SM57 preset is not in it, see backlog entry B-23 | built |
| 5 | `HrtfSet`, `HrtfSetLoader`, `SphericalHeadHrtf`, `AmbisonicEncoder`, `BinauralDecoder`, `direct_delay` at `compensated`, `tools/dsp/convert_hrtf.py` and `assets/hrtf/README.md`; no measured asset ships | built |
| 6 | The room panel, `RoomHost` from `RigController`, the scene in the preset, the 30 Hz publish pacing | built |
| 7 | AVX2 lanes in `EarlyReflectionRenderer` behind `SUSHIDSP_ENABLE_AVX2`. Its gate is the step 1 benchmark passing 2.0 ms with an amplifier in the graph; the JCM800 with a room measures 0.893 ms per 256-frame block | planned |
| 8 | `max/RayTracer`, `max/LateIrSynthesizer` and the `quality` parameter; the spec's section 9a.3 designs it and no task builds it | planned |

## Phase 15: delay and reverb

Spec the dd3 spx90 design spec in the version history. It runs beside phases 1 to 8
because neither unit needs the DK core: no block in either is a nonlinear network wanting a Newton
solve. Step 1 built `math/Resampler`, step 2 built the DD-3 (`modules/nodes/dd3/`), step 3 builds the SPX90
engine and the eight programs that calibrate against the Surefyre IR pack, and step 4 adds the
remaining 22 and the graph integration.

| Step | What it builds | State |
| --- | --- | --- |
| 1 | `math/Resampler` | built |
| 2 | The Boss DD-3 delay, `modules/nodes/dd3/` | built |
| 3 | The SPX90 engine and eight programs calibrated against the Surefyre IR pack | planned |
| 4 | The remaining 22 programs and the graph integration | planned |
