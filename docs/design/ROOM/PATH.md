# The room path: cabinets, a listener and microphones in one room

`modules/nodes/room` holds one `AudioNode`, `sushidsp.room`. It takes up to three cabinets, puts them
into one shoebox room and hands back what a listener's two ears and up to eight microphones hear there.
What each class does, the thread rules and every approximation are in
[`modules/nodes/room/README.md`](../../../modules/nodes/room/README.md). This page holds the decisions.

## The environment

| Decision (2026-10-13) | Reason |
| --- | --- |
| The room owns every place: a cabinet's, a microphone's and the listener's, in one `Room::Arrangement` keyed by the slot's identity | A gear node carries gear data alone, so the same cabinet stands anywhere, and a chain put in another order moves no microphone |
| One output port per receiver: port 0 the listener's pair, ports 1 to 8 one microphone each | `K_MAX_CHANNELS` stays 2. A wider bus would widen every node of a rig for the sake of one |
| Three cabinets and eight microphones | A chain splits into three at most, and a node's fan-in is eight. One more is refused on the control thread with a reason |
| The tail and the modal resonators run once per cabinet, and each receiver reads them through its own gains | Both are linear, so a gain and a delay at the output equal the same gain and delay at the input, and nine receivers cost one network |
| An arrangement is published whole, through one swap slot | The audio thread never hears half of a move |
| The node has no level, mix or listener parameter | The port names the receiver, and the mixer's strips hold the level |

The control thread solves and the audio thread renders. `build_render_set` mirrors a source to order 4
(`ImageSourceSolver`), fits each tap's six-band target to two biquads (`BandResponseFit`), designs the
16-line Hadamard tail from Eyring's decay (`EyringDecay`, `LateReverbDesign`), and solves the room's
eigenmodes below the Schroeder frequency (`ModalSolver`). A publish arrives as a second bank and
crossfades under a raised cosine, so a slider drag never steps the filters.

## The cabinet in space

The owner asked on 2026-10-13 that a cabinet stop being a point: a microphone 5 cm from a 4x12 was heard
as if it stood in front of a cone that is not there.

- A microphone's line of sight is always the sum of the cones' elements (`DriverField`). There is no
  distance at which the model changes, so nothing jumps while a microphone is dragged.
- Reflections and the listener keep the far-field pattern. An image is metres away even when the
  microphone is against the grille, and at listening distance the elements differ by less than the
  pattern says.
- The cones carry position and nothing else. The voice of a cabinet stays its impulse response, and every
  cone of a cabinet is the same. Moving a microphone in the room changes distance, proximity and direction,
  never the speaker's timbre. The microphones of [a computed cabinet](../SUSHIDSP/COMPUTED_CABINETS.md)
  hear the timbre change; they stand on its responses page, outside the room.
- An open back is a second source with the opposite polarity (`OpenBack`). It is an estimate in octave bands,
  made of the box's resonance with its opening and of the way round the box, since the room places a box of any
  recipe and never sees a solved one. A cabinet that is built in the workshop hands the room its measures and
  its opening.
- `EarlyReflectionRenderer` filters four taps at a time with AVX intrinsics. Left to the compiler's
  vectoriser the four-lane loop took 10 ns a frame against 8 for the scalar one; the intrinsics take 3.

Three things a reader should know before changing anything here. Both layers are scaled to one
reference, `DiffuseField`, so the modal octave and the tail meet at the same level across the
seam. No measured HRTF asset ships, so every rig runs the spherical-head fallback of
`SphericalHeadHrtf`, which has no pinna cues. And a structural rig edit rebuilds the node, which
empties the tail.

## What it costs

A Release build of 2026-10-13, 256-frame blocks at 48 kHz, 5.33 ms each:

| Load | Per block |
| --- | --- |
| One cabinet, the listener | 0.225 ms |
| Three cabinets, the listener and eight microphones | 1.280 ms |
| Three JMC 80s into that room | 3.562 ms |

The owner's bound for the last row is 2.67 ms, half a block, and it is not met. The three amplifiers
alone took 2.03 ms, which leaves the room 0.64 ms. The rows have not been measured since.
