# `modules/nodes/tubedreamer`, Tube Dreamer (TD808/TD9)

One `AudioNode`, mono in and mono out, registered as `sushidsp.tubedreamer` with four
parameters: drive, tone, level, input trim.
It is an op-amp soft-clipping stage with a diode pair in its feedback and a passive tone network, both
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
| Tone stage | `tube_dreamer_circuits::ToneCircuit` + `LinearPort` | Passive tone/output network |
| Port adapters | `tube_dreamer_circuits::StiffDiodePairPort`, `RecordingDiodePairPort` | In-memory adapters of the diode-pair port (`diode_pair_port_adapters.hpp`): a diode nine times stiffer than a 1N914 that records its evaluation trail, and a recorder of what the update hook is handed; tests drive the clip block through them |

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

## Known deviation: `DiodePairPort` not wired in

`clip_port_` is declared as `DiodePairPort`, but the node still wires up the plain
`LinearPort`-style port. At the shipping 4x rate, `AdaaDiodePairPort` nulls further from the
reference circuit than the plain port does, so the smaller alias floor it would buy costs more
total error than it saves, see
the aaa audio quality design spec in the version history,
"Model corrections phase 7 step 3 C2, The verdict". Wiring it in would need one more line in `reset()`
(`clip_port_.reset()`) beyond the declaration already present. The measured gap is 14 dB. The
reset line is needed because the ADAA port keeps a sample interval of history, and `DkCircuit`
is handed the port per sample and does not own it, so `DkCircuit::reset()` cannot clear it.

## Dependencies

Links `circuits`, `core`, `log`, `math` and `profile` of the foundation tier, and no other product.

## Implementation notes

### The ADAA diode pair port

`AdaaDiodePairPort` models the diode pair as two branches that are each other's reverse, so the
port's second row is the negative of its first throughout: `v[1] = -v[0]`, `p[1] = -p[0]` and `F`
is antisymmetric with `F[0][1] = F[1][0] = -F[0][0]`. The two-branch port is therefore one scalar
port carrying the pair current `h(v) = i(v) - i(-v)`, and `DkCircuit`'s residual row reads
`v = p + F[0][0] h(v)`: a memoryless map from the open-circuit voltage `p` to the current the
linear part is stamped with. That is exactly the shape Holters' stateful ADAA needs, and the
substitution `dp = (1 - F[0][0] h'(v)) dv` integrates it in closed form, so no lookup table is
required. The derivation, the deliberate omission of Holters' delay compensation and what that
costs are in spec `2026-08-26-aaa-audio-quality-design.md`, Model corrections (phase 7 step 3 C2).

The port has a cadence contract: the owning node calls `reset()` whenever it resets its circuit,
because the history in the port is the circuit's state as much as `DkCircuit`'s own.

`currents_for_update` replaces the stamped pair current with its average over the sample
interval. The average is the divided difference of the composed map's antiderivative, and near a
stationary open-circuit voltage the midpoint of the two port voltages stands in for it. A moved
potentiometer changes `F[0][0]` between samples and so changes which curve the stored point sits
on. Re-anchoring the previous port voltage onto the new curve puts it back on one exactly, which
is why the history keeps `v` and not `p` alone. Its `currents` argument receives the branch
currents that the state update and the output stamp use.

`pair_current_and_antiderivative` computes `h(v) = i(v) - i(-v)` and, with `H` the sum of the two
diode antiderivatives, `Q(v) = H(v) - F[0][0] h(v)^2 / 2`, whose derivative with respect to `p`
is `h` by the substitution above.

### The oversampling factor and the smoothing time

`K_OVERSAMPLING_FACTOR` is 4. Each knob's smoother uses the 20 ms `K_SMOOTHING_MS`: slow enough that
a jump cannot step the clipper's operating point audibly, fast enough to feel immediate under a
hand. Four times is where the diode pair's aliasing products fall below the
noise floor of the committed halfbands, and the DK solve costs too much to spend eight (approved
C1).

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

Zeroing the state vectors is the whole of `reset()`. A pedal has no bias point to settle, so
unlike `JmcV1aStageNode::reset()` there is no warm-up loop to run.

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
