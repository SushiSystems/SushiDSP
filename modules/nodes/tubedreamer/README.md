# `modules/nodes/tubedreamer`, Tube Dreamer (TD808/TD9)

One `AudioNode`, mono in and mono out, registered as `sushidsp.tubedreamer` with four
parameters: drive, tone, level, input trim.
It is an op-amp soft-clipping stage with a diode pair in its feedback and an op-amp tone stage, both
solved by the DK method at 4x oversampling.
[`docs/design/SUSHIDSP/TUBE_DREAMER.md`](../../../docs/design/SUSHIDSP/TUBE_DREAMER.md) holds the design;
this file records what the code in this directory does.

## The two DK blocks

`tube_dreamer_circuits.hpp` describes the netlists node for node against
[`docs/reference/spice/td_clip/README.md`](../../../docs/reference/spice/td_clip/README.md) and
`docs/reference/spice/td_tone/README.md`, because the committed reference CSVs from those schematics are what the
block tests null against, a value drifting from its README source makes those nulls
meaningless.

| Block | Class | What it does |
| --- | --- | --- |
| Clip stage | `tube_dreamer_circuits::ClipCircuit` + `DiodePairPort` | Op-amp clipper with a diode feedback pair; `kClipNodeFeedbackMiddle` splits the feedback resistor into its fixed 51 kΩ part and the 500 kΩ Drive-pot part, since `DkNetlist::potentiometer` is three-terminal and the real feedback element is a two-terminal variable resistor |
| Tone stage | `tube_dreamer_circuits::ToneCircuit` + `LinearPort` | Op-amp tone stage and the output network |
| Port adapter | `tube_dreamer_circuits::StiffDiodePairPort` | The clip stage's port with a diode nine times stiffer than a 1N914 (`stiff_diode_pair_port.hpp`), which records where it was evaluated; tests use it to make a solve fail |

Both blocks run inside one 4x-oversampled region (`Oversampler4x`), built once in `prepare()`
and cleared, along with both DK blocks, in `reset()`.

## Level staging and calibration

- `K_LEVEL_UNITY_GAIN = 0.6942987f`, the Level knob's 0 dB gain, measured against the 4x DK chain
  directly: a −12 dBFS 82 Hz sine measures −7.94 dBFS through the chain at this setting.
- The Drive rheostat runs from 51 kΩ to 551 kΩ: `K_FEEDBACK_FIXED_OHMS` alone, and with the whole of
  `K_DRIVE_POT_OHMS`.

## Latency

`latency_samples()` reports only the 4x oversampler's round-trip group delay; the DK blocks'
own group delay is frequency- and tone-dependent, so it is left out deliberately, tone, not
latency.

## Dependencies

Links `circuits`, `core`, `log`, `math` and `profile` of the foundation tier, and no other product.

## Implementation notes

### The oversampling factor and the smoothing time

`K_OVERSAMPLING_FACTOR` is 4. Each knob's smoother uses the 20 ms `K_SMOOTHING_MS`: slow enough that
a jump cannot step the clipper's operating point audibly, fast enough to feel immediate under a
hand. Four times is where the diode pair's aliasing products fall below the
noise floor of the committed halfbands, and the DK solve costs too much to spend eight (approved
C1).

### The solve of the diode pair

The two diodes of the clip stage stand across the same two nodes, so one voltage drives both and the
port is one Newton equation: its current is the first diode's at `v` less the second's at `-v`. That
holds for an uneven pair too. A solve ends at a step under `K_CLIP_STEP_TOLERANCE`, 1e-5 of one volt
plus the port voltage. The error Newton leaves behind such a step is about the step squared over
twice the diode's 45.3 mV, a few nV. Over sines of 110 Hz to 15 kHz at up to 0.5 V the output differs
from that of a solve carried to the solver's default of 1e-9 by 140 dB under the signal or less.

A solve starts at a voltage the conducting diode's own law gives, not at the last sample's root. A
loud, fast input turns the pair over between two samples, and from the far side Newton moves one
`n Vt` a step, so eight steps did not reach the root and the feedback capacitor charged on a wrong
current. `starting_voltages` takes the current that would flow with the pair at its last voltage, but
at no more than half the open-circuit voltage, and asks the diode for the voltage that drives it. The
start then lies past the root or at most `n Vt ln 2` short of it. Over 5760 runs, every pair of the
four diodes at three Drive settings, up to 32 V and 20 kHz, no solve took more than six steps.

### A failed derivation

When a DK derivation fails in `prepare()`, the node writes one `ERROR` under
`K_TUBEDREAMER_LOG_CATEGORY` naming the rate and throws `std::runtime_error`, as `RigGraph::compile`
does, so the caller learns the node is unusable. A node that has not been prepared copies the dry
signal in `process()`: no solver runs and the input is already bounded, so that path cannot alias
or blow up. The guard sits above every `skip()` so all four smoothers advance together or not at
all.

### Potentiometer updates

Wiper positions are a control-rate concern. `set_potentiometer` marks nothing dirty when the
value has not moved, so a still knob costs nothing and a moved one costs one re-derivation per
block (phase 7 step 2 plan, ruling 3).

### Volts inside the oversampled loop

The oversampled loop works in volts in and volts out: the DK blocks are the real circuit, and
`K_FULL_SCALE_VOLTS` is what 0 dBFS means at the instrument jack (spec phase 6 step 2 §5). The phase 7 step 1 20 Hz input
biquad is gone. The clip block's own 1 uF into 510 kOhm is the pedal's real input high-pass, at
0.31 Hz.

### Cascading the clip and tone blocks

The clip stage's probe is its op-amp's output node, which has zero output impedance, so the tone
block cannot load it. Cascading the two within one sample is exact, not an approximation (phase 7 step 3
plan, ruling 8).

### The Level ramp

Level alone ramps per sample. It is a single multiply outside the oversampled loop, and stepping
it once per block would make the audible smoothing time a function of the host's block size.

### Reset

`reset()` clears the state of the two circuits, the four program slots and the oversampler. A pedal has no
bias point to settle, so there is no warm-up loop to run.

## Profiler regions and counters

`TubeDreamer::process` writes the zones `tubedreamer.input`, `.upsample`, `.oversampled_loop`,
`.downsample` and `.output` under the group `TubeDreamer`. At the end of each block it moves the
clip circuit's solves, non-converged solves, NaN fallbacks and worst iteration count into the
counters `solver.solves`, `solver.non_converged`, `solver.nan_fallback` and
`solver.worst_iterations`, then clears the circuit's statistics. The statistics are plain
integers the audio thread writes, so the flush runs on that thread.

## Parts and sockets

The pedal implements `ModifiableGear`. Its parts are the components of the two DK blocks and the two diodes,
one choice each, so a pair may be uneven. A 1.0 of a program is the pedal's full-scale voltage.

| Socket | Takes the place of |
| --- | --- |
| `input` | Nothing; in front of the clipping stage |
| `clipping` | The clipping stage, with Drive |
| `tone` | The tone stage, with Tone |
| `output` | Nothing; behind the tone stage, in front of Level |

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
