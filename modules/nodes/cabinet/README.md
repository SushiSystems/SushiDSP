# `modules/nodes/cabinet`, the standalone cabinet node

One `AudioNode`, mono in and mono out, registered as `sushidsp.cabinet`. `CabinetNode` convolves an
impulse response into whatever feeds its input; until `set_cabinet()` installs one, it passes audio
through unchanged. Beside it stands `CabinetDesign`, the recipe of a cabinet made of up to eight
responses, and the functions that render a recipe into the one response the node plays. A response is a
file or is computed from the cabinet's build: its box, its back and its speakers.

## Why it exists

Every amplifier module leaves the impulse response to `CabinetNode`: it is the only class
in the tree that implements `CabinetHost`, and no amplifier references
`CabinetHost`, `set_cabinet` or a convolution. A rig that wants a cabinet
places `sushidsp.cabinet` after its amp explicitly, there is no amp with one built in, and no
rig can convolve the same signal twice by accident. The decision and its rationale are recorded
in [`docs/design/GUI_UX_REDESIGN/README.md`](../../../docs/design/GUI_UX_REDESIGN/README.md) §8.

## The blocks and who owns each

| Block | Class |
| --- | --- |
| The `AudioNode` / `CabinetHost` contract | `CabinetNode` |
| Impulse-response loading | `Ir`, `IrLoader` (`modules/foundation/io/include/SushiDSP/foundation/io/`) |
| The stream, its re-blocking and the fade between two responses | `CabinetConvolver`, over `InputSpectra` and `ResponseSpectra` (`modules/foundation/math/include/SushiDSP/foundation/math/`) |
| The recipe and the range of every setting | `CabinetDesign`, `CabinetResponse` |
| A file's samples at the rate they are played at, their level and their hash | `CabinetSource`, `make_cabinet_source()` |
| One response with its settings, and the sum of all | `shape_response()`, `render_cabinet()` |
| The delay and the polarity that bring responses into step | `align_to_first()` |
| The box, its back and what stands in each place, with their ranges | `CabinetBuild`, `CabinetSpeaker`, `cabinet_layouts()` |
| Where a computed response is heard and with what | `ComputedMicrophone` |
| The data sheets of the computed speakers | `SpeakerModel`, `speaker_models()` |
| The bending cone, the air in the box, the shadow of the box | `ConeModel`, `CavityModel`, `SphereDiffraction` |
| Coils, cones, air and back solved as one, and what a microphone hears of them | `solve_cabinet()`, `hear_cabinet()`, `response_of()` |
| A build and a microphone compiled into a `CabinetSource` | `CabinetCompiler` |
| The part of a speaker that depends on the level | `SpeakerMotion`, `SpeakerExcursion`, `SpeakerHost` |

Every setting of a recipe is linear and fixed in time, so the sum of the filtered, delayed and scaled
responses is itself one response, and eight of them cost the audio thread what one costs.

A response that is published while audio runs is heard from the next partition on. The convolver keeps
the spectra of the last 200 ms of input, sums them with the old and the new response in that partition
and fades between the two over its 128 samples, or 256 above 50 kHz. The history has a fixed length, so
a response over `K_LONGEST_RESPONSE_MS` is refused and the audio thread allocates nothing.

`CabinetNode::set_cabinet` returns a `CabinetStatus` and, for each of its four refusals, reports
one `CabinetRefusal` to the node's `CabinetLog`: an impulse response with no samples, a node that
is not prepared, an impulse response whose rate differs from the node's, and one that is too long. A default-constructed
node reports to `SushiLogCabinetLog`, which writes one `WARN` under `K_CABINET_LOG_CATEGORY` for
each, naming both rates for a mismatch; `CabinetNode(CabinetLog&)` takes another log, such as
`InMemoryCabinetLog`, which keeps the refusals and writes nothing. `::has_cabinet` and `::reclaim_cabinets` match `CabinetHost`'s
signatures exactly, so `RigController` reaches this node through a `CabinetHost*`
pointer.

## A computed cabinet

`CabinetBuild` holds the layout, the measures, the distance between the speakers, the back, the wadding and one speaker per
place. `within_limits()` holds every measure in its range and the speakers inside the box. `CabinetDesign::finish` names a
covering, which the module keeps and never reads.

`CabinetCompiler::compile()` returns what a file would hold, so a computed response goes through the same
settings, the same rendering and the same convolution as a recorded one. It runs on the control thread and keeps the
last 4 boxes and 32 responses. A place whose `CabinetSpeaker` names a file plays that file, delayed and turned
down for its distance; its cone is a rigid plate to the other speakers.

`SpeakerExcursion` runs on the audio thread, ahead of the convolver, once `set_speaker()` handed the node a
`SpeakerMotion`. Without one, or at 0 W, it copies the block. It allocates nothing in `process()`.

The physics, the sources of every figure and what the model leaves out are in
[computed cabinets](../../../docs/design/SUSHIDSP/COMPUTED_CABINETS.md).

## Dependencies

Links `SushiDSP::sushi_dsp`, `SushiDSP::sushi_dsp_io` and `SushiDSP::sushi_dsp_log` (`modules/nodes/cabinet/CMakeLists.txt`), no
amp module, no device backend, no host.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
