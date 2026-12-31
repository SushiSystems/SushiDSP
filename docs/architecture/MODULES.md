# Modules

A module is one library under `modules/<tier>/<module>/` with its own `README.md`. The README
says which class owns which block, which constants and approximations the module carries, and
where it departs from the design spec. This page links to those READMEs and states nothing
else about a module.

The tiers, lowest first, are `foundation`, `nodes`, `catalog` and `session`. A module may include its own
tier and the ones below it; `sushicore.tools.layering.check_layering` holds the order in
`K_TIER_ORDER` and checks it.

## `foundation`

No product links a module marked for tests or benchmarks.

| Module | What it is |
| --- | --- |
| [`audio_format`](../../modules/foundation/audio_format/README.md) | Hardware sample formats and device channel selection |
| [`circuits`](../../modules/foundation/circuits/README.md) | Tone stacks, the equaliser, feedback, the clamp, the tube stages, the device models and the bench gear is built on |
| [`core`](../../modules/foundation/core/README.md) | The node and device interfaces, `RigGraph`, the real-time slots, the buffer pool and the interfaces of gear a person can change |
| [`deconvolution`](../../modules/foundation/deconvolution/README.md) | Impulse responses from recordings of a test tone |
| [`device`](../../modules/foundation/device/README.md) | The ASIO and SDL2 audio devices |
| [`io`](../../modules/foundation/io/README.md) | Impulse responses, WAV files, SHA-256 and Base64 |
| [`log`](../../modules/foundation/log/README.md) | The front over SushiLog: the `SD_LOG` macros and the log project |
| [`math`](../../modules/foundation/math/README.md) | Filters, FFT, convolution, resampling, oversampling and the nodal solver |
| [`profile`](../../modules/foundation/profile/README.md) | The front over SushiProfiler: the `SD_ZONE` macros and the profiling session |
| [`allocation_trap`](../../modules/foundation/allocation_trap/README.md) | For tests: counts heap allocations |
| [`benchmark_harness`](../../modules/foundation/benchmark_harness/README.md) | For benchmarks: the timing harness |
| [`circuit_blocks`](../../modules/foundation/circuit_blocks/README.md) | For tests and benchmarks: the circuit blocks they build |
| [`golden_compare`](../../modules/foundation/golden_compare/README.md) | For tests: the stimulus and the residual comparison of the golden files |
| [`log_capture`](../../modules/foundation/log_capture/README.md) | For tests: collects every log record of a scope |
| [`regression_test`](../../modules/foundation/regression_test/README.md) | For tests: the macro that writes a regression test |
| [`signal_measure`](../../modules/foundation/signal_measure/README.md) | For tests: figures in dB or percent from a node or a signal |
| [`spice_reference`](../../modules/foundation/spice_reference/README.md) | For tests: loads and compares the LTspice corpus |

## `nodes`

| Module | Registered as | What it is |
| --- | --- | --- |
| [`blank_gear`](../../modules/nodes/blank_gear/README.md) | `sushidsp.blank_pedal`, `sushidsp.blank_amplifier` | Gear with nothing inside but a person's own code |
| [`cabinet`](../../modules/nodes/cabinet/README.md) | `sushidsp.cabinet` | Cabinet impulse-response convolution, and the box, speakers and microphones a response is computed from |
| [`capture`](../../modules/nodes/capture/README.md) | none | Recording takes and playing them back |
| [`master`](../../modules/nodes/master/README.md) | none | The end of a mix: a true-peak ceiling and a loudness meter |
| [`dt3`](../../modules/nodes/dt3/README.md) | `sushidsp.dt3` | DT-3 digital delay |
| [`hv4`](../../modules/nodes/hv4/README.md) | `sushidsp.hv4` | HV-4, four channels |
| [`jmc80`](../../modules/nodes/jmc80/README.md) | `sushidsp.jmc80` | JMC 80, High and Low inputs |
| [`jmc90`](../../modules/nodes/jmc90/README.md) | `sushidsp.jmc90` | JMC 90, channels A and B |
| [`mark2k`](../../modules/nodes/mark2k/README.md) | `sushidsp.mark2k` | Mark IIK, Rhythm and Lead |
| [`mark5k`](../../modules/nodes/mark5k/README.md) | `sushidsp.mark5k` | Mark VK, three channels of three modes |
| [`rektifier`](../../modules/nodes/rektifier/README.md) | `sushidsp.dual_rektifier`, `sushidsp.triple_rektifier` | Dual and Triple Rektifier, three channels and eight modes |
| [`triple_krown`](../../modules/nodes/triple_krown/README.md) | `sushidsp.triple_krown` | Triple Krown, three channels, an approximation |
| [`amp5051`](../../modules/nodes/amp5051/README.md) | `sushidsp.amp5051` | 5051, Rhythm and Lead |
| [`microphone`](../../modules/nodes/microphone/README.md) | `sushidsp.microphone` | A microphone as a rig element: pattern, proximity, polarity and the room flag |
| [`room`](../../modules/nodes/room/README.md) | `sushidsp.room` | One room holding up to three cabinets, a listener and up to eight microphones |
| [`room_scenes`](../../modules/nodes/room_scenes/README.md) | none | For tests and the benchmark: the reference rooms |
| [`routing`](../../modules/nodes/routing/README.md) | `sushidsp.splitter`, `sushidsp.mixer`, `sushidsp.pan`, `sushidsp.channel_strip`, `sushidsp.stereo_strip`, `sushidsp.bus` | The rig graph's routing nodes and the mixer's strips and buses |
| [`program_eq`](../../modules/nodes/program_eq/README.md) | `sushidsp.program_eq` | Program EQ, a passive equalizer as a rack unit |
| [`fet_limiter`](../../modules/nodes/fet_limiter/README.md) | `sushidsp.fet_limiter` | FET Limiter, a feedback limiter as a rack unit |
| [`noise_gate`](../../modules/nodes/noise_gate/README.md) | `sushidsp.noise_gate` | Noise Gate pedal |
| [`pitch_shifter`](../../modules/nodes/pitch_shifter/README.md) | `sushidsp.pitch_shifter` | Pitch Shifter pedal, an octave either way |
| [`tubedreamer`](../../modules/nodes/tubedreamer/README.md) | `sushidsp.tubedreamer` | Tube Dreamer overdrive |

## `catalog`

| Module | What it is |
| --- | --- |
| [`node_registry`](../../modules/catalog/node_registry/README.md) | The product catalogue, `node_registry()` and `make_node()` |

## `session`

| Module | What it is |
| --- | --- |
| [`gear_package`](../../modules/session/gear_package/README.md) | Cabinets and changed gear as JSON and as `.sushidsp` files |
| [`gear_runtime`](../../modules/session/gear_runtime/README.md) | Runs the code people put into gear, and the headers it is written against |
| [`rig_preset`](../../modules/session/rig_preset/README.md) | Rig presets as JSON |
