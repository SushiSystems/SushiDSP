# `modules/foundation/core`

The node and device interfaces, `RigGraph`, the real-time slots, the buffer pool, and the interfaces through
which a person changes a piece of gear.

## Owns

- `modules/foundation/core/include/SushiDSP/foundation/core/audio_device.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/audio_node.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/bench_built_gear.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/buffer_pool.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/cabinet_host.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/calibration.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/chained_amplifier_node.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/core_counter_report.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/core_log_category.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/counter_poll_thread.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/denormal_guard.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/gear_modification.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/gear_program.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/in_memory_audio_device.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/in_memory_cabinet_host.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/in_memory_minimal_node.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/in_memory_node.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/in_memory_poll_clock.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/level_probe.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/looped_amplifier.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/metered_node.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/modifiable_gear.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/node_counters.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/node_descriptor.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/parameter_bank.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/parameter_change.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/parameter_report.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/parameter_table.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/part_bench.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/part_group.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/poll_clock.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/port_layout.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/program_fronted_gear.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/rig_graph.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/rt_counter.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/rt_counter_report.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/rt_graph_slot.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/rt_swap_slot.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/spsc_ring.hpp`
- `modules/foundation/core/include/SushiDSP/foundation/core/system_poll_clock.hpp`

## In-memory adapters

Each port of this module has an in-memory implementation beside it, which every other module's
tests use in place of a stand-in of their own:

- `InMemoryNode` is an `AudioNode` of any shape: its layout, ports, widths, latency and type id
  are set by an `InMemoryNodeShape`, and an unset field answers with `AudioNode`'s default. Every
  channel it writes is its gain times its folded input plus a level, and it records what each
  call gave it into an `InMemoryNodeRecord` the caller may own, so the record outlives the node.
- `InMemoryMinimalNode` overrides the pure virtual methods of `AudioNode` and nothing else, so a test
  reaches the defaults `InMemoryNode` overrides, such as `set_parameter_for_audio_thread`.
- `InMemoryAudioDevice` starts no thread; `render(blocks)` runs the callback on the caller's
  thread, with input channels at the levels `set_input_level` gave them.
- `InMemoryCabinetHost` refuses what `CabinetHost` refuses, in the same order, and counts the
  replaced cabinets that wait for `reclaim_cabinets()`.

The contract suites `Small_AudioDeviceContract` and `Small_CabinetHostContract` run on each
implementation.

## Depends on

`io`, `log` and `profile` (same tier).

## Counters and their reports

The audio thread never logs. It raises an `RtCounter`, one relaxed atomic add, and the control
thread reads it. An `RtCounterReporter` holds a group of counters, and `poll(now)` returns one
line, such as `3 no_callback, 1 oversize_block (largest 1024) in 5 s`, when the interval has
passed and a counter moved, and an empty string otherwise. The clock is an argument, so a test
drives it without waiting. A module that owns counters writes the line as one `WARN` under its
own category: `CoreCounterReport` does it for the graph's and the nodes' counters, and a host
writes its own under its own. `CounterPollThread` polls a function twice a second for a host
whose main thread blocks; the wait between two polls is a `PollClock`, `SystemPollClock` by default
and `InMemoryPollClock` in a test, which grants each period by hand.

`RigGraph::counters()` counts the parameter changes dropped because their node was removed and
the blocks longer than `block_size`, which `process()` now runs in pieces of `block_size`.
`node_counters()` holds what the amplifiers and the tube dreamer count at the end of a block: the
samples their output clamp cut, the DK solves that did not converge or fell back, and the Newton
solves of the tube stages that stopped at their cap. These counters are shared by every graph and
node of the process, because a host replaces graphs and nodes and a reporter must hold one object
whose count survives the swap. Each is also recorded in every block as a profiler counter, as 0
when nothing happened, so a `counter:` check always has samples.

Each process-wide set has a seam that takes another set in its place: `RigGraph` has a constructor
that takes a `RigGraph::Counters&`, `note_output_clamp`, `note_newton_solves` and
`flush_dk_statistics` have overloads that take a `NodeCounters&`, and `CoreCounterReport` has a
constructor that takes both. A host uses the process-wide sets; a test passes its own, so no two
tests share a count.

`ParameterTable::write` by id writes one `WARN` under `K_CORE_LOG_CATEGORY` for an id no row
carries. The write by index is the audio thread's and stays silent.

## Meters

`LevelProbe` carries a level from the audio thread to a meter: the audio thread adds a block's largest
magnitude, the control thread takes the largest one since it last asked, and neither waits. A node that
owns one implements `MeteredNode`, and a host finds it with a `dynamic_cast` on the `AudioNode`, as it
finds a `CabinetHost`. The channel strip and the stereo strip of `modules/nodes/routing` are the nodes
that do.

## Choices

A parameter of kind `ParamKind::Choice` counts its steps from 0. `ParameterDescriptor::choice_names`
points at one name per step, for a control or a plugin host to show in place of the number.

## A node over a bank of parameters

`ParameterBank<N>` holds a panel: one target per descriptor row, written by any thread, and one smoothed
value per row, which `advance()` moves on the audio thread. A choice and a switch jump; a knob glides.
`BankedParameters` builds the `ParameterTable` of a node that keeps its panel in such a bank, so the node
writes its rows once.

`ChainedAmplifierNode<Circuit>` is the node of an amplifier with several channels. It owns the bank, the
half of the effects loop it plays, the zones and the counters. It holds the panel still for 32 frames at a
time, so a render does not depend on the host's block size. The circuit is a value type that owes:

| Member | What it is |
| --- | --- |
| `K_PARAMETER_COUNT`, `K_INPUT_TRIM`, `K_OUTPUT` | The panel's size and the rows of the two levels |
| `descriptors()` | The panel's rows, in index order |
| `Regions` | The zone names of [`profile`](../profile/README.md) |
| `Chain` | The chain's type, `AmplifierChain` of [`circuits`](../circuits/README.md) or one of its shape |
| `Bench`, `K_LOOP_FULL_SCALE_VOLTS` | What the chain is built on, `AmplifierBench` of `circuits` or one of its shape |
| `make_chain(info, bench)` | Builds the chain from the bench's parts at a rate and a block size; it may allocate |
| `render(chain, panel, first, frames, halves)` | Reads the panel and renders part of a block; it may not |
| `output_unity_gain()` | The gain from the transformer to the reference level |
| `type_id()` | The id of the descriptor |

`core` names no type of `circuits`: the template asks for the members above, and the modules meet in the
product that instantiates it.

## Gear a person can change

A host finds these with a `dynamic_cast` on the `AudioNode`, as it finds a `CabinetHost`.

| Interface | A node that has it |
| --- | --- |
| `ModifiableGear` | Is built from parts and has sockets for programs. `modify()` comes before `prepare()`; `parts()` and `sockets()` are read after it |
| `ProgramFrontedGear` | Shows the knobs of its programs on its first parameters, all in [0, 1] |

A change takes a new node, which the host swaps in, so the audio thread runs the same code over other numbers.
`GearModification` holds the change: the parts by their ids and the programs by their sockets' ids. A part's
number is its value over the drawing's, or the place of a `Choice`. An id the gear does not have is ignored.

`PartBench` hands a circuit its parts while it is built. It notes each part with the drawing's value and returns the
value to build with, and an unchanged part comes back as it went in. A resistor, a pot, a capacitor or an
inductor moves from a quarter of the drawing's value to four times it, a voltage, a frequency or another figure
by a factor of 1.5. `PartGroup` is the same bench under the name of one place, such as "V1A". `BenchBuiltGear`
keeps a node's changes until `prepare()` and afterwards the lists its bench noted.

A `GearProgram` is a person's code, checked and ready; `start()` returns a `RunningProgram` for one node, and
`process()` of that returns false once the code broke off. `core` runs no code itself: a `ProgramLoader` of
[`gear_package`](../../session/gear_package/README.md) makes the programs.

## Zones

`RigGraph::process` writes the zone `graph.process`, one `dsp.gather` zone per node for the
fan-in and fan-out sums and one `dsp.node` zone per node, named by the node's `type_id()`, which
`compile()` interns once.

## Notes cited from the source

A comment in this module's files states one invariant and names this file. The reasoning
behind each invariant follows, under the name of the file that cites it.

### `modules/foundation/core/include/SushiDSP/foundation/core/denormal_guard.hpp`

Every decaying state on the audio path (the halfband delay lines, the biquads, the coupling
capacitors, the `exp()` tails of the tube residuals) drifts through the denormal range on its way
to silence. On x86 a denormal operand costs on the order of a hundred times a normal one through a
microcode assist. Flushing denormals to zero is inaudible, since they sit near 1e-38 below full
scale, and it removes a CPU spike that shows up exactly when the signal is quiet. The mode is per
thread, so a guard on the audio thread changes nothing for the rest of the process.

### `modules/foundation/core/include/SushiDSP/foundation/core/cabinet_host.hpp`

`set_cabinet` returns a `CabinetStatus`: `Installed`, or the reason it refused, which is an
empty impulse response, a node not yet prepared or a sample rate that differs from the node's.
`cabinet_status_text` gives the sentence. It builds the convolver in full on the control thread and hands it to the audio thread
as one atomic pointer swap, so `process()` never sees a partially built cabinet and never blocks.
The node retains the samples so that a later `prepare()` rebuilds the cabinet. It never resamples
them, so a `prepare()` at a different rate needs a fresh `set_cabinet()`. In every failing case
nothing is installed and nothing is retained.

### `modules/foundation/core/include/SushiDSP/foundation/core/looped_amplifier.hpp`

`LoopedAmplifier` is what an amplifier implements beside `AudioNode` when it can run as two nodes
with an effects loop between them. `set_section()` chooses the whole amplifier, the preamp or the
power amplifier; call it before `prepare()`. Both halves declare and take every parameter, and each
uses its own, so a caller sends a change to both. The preamp's output and the power half's input are
samples where 1.0 is the amplifier's own full-scale loop voltage. The design is
[`EFFECTS_LOOP`](../../../docs/design/GUI_UX_REDESIGN/EFFECTS_LOOP.md).

### `modules/foundation/core/include/SushiDSP/foundation/core/rt_swap_slot.hpp` and `modules/foundation/core/include/SushiDSP/foundation/core/rt_graph_slot.hpp`

`RtGraphSlot` is the same mechanism as `RtSwapSlot<T>` with `RigGraph` in place of `T`; its
functions are defined in `modules/foundation/core/source/rt_graph_slot.cpp` and the notes below cover both.

A non-RT thread builds a whole new object and publishes it. The audio thread reads the active
object with one atomic load per callback. `reclaim()`, on the non-RT thread, frees a retired object
only once the audio thread has provably moved past it.

The threading contract has two halves. `publish()` and `reclaim()` must both be called from a
single, consistent non-RT thread; callers that need either from more than one thread synchronise
those calls themselves, because the class does not. `acquire_for_audio_thread()` must be called
from a single, consistent audio thread. The pointer it returns is valid only until that same
thread's next call to `acquire_for_audio_thread()` and must not be retained across calls: a
later `reclaim()` may free the object once this thread has moved past it.

`publish()` treats `active_` as a non-owning view of the newest entry in `retired_`. Ownership of
every object ever published lives in `retired_` from the moment it is inserted, keyed by the
generation it was published at. The value `store()` replaces needs no handling: the object it
pointed at already sits in `retired_` from its own `publish()` call, and `reclaim()` is what
eventually frees it. The order of the three steps matters for two reasons.

1. Exception safety. `retired_.emplace_back()` must take ownership of the new object before
   `active_` is ever pointed at it. If `emplace_back()` throws, for instance `std::bad_alloc`
   while growing the vector, the local `unique_ptr` unwinds and frees the object it owns. Had
   `active_` already been stored, it would be left dangling and visible to the audio thread.
2. The audio thread's invariant. `active_` must be stored strictly before `publish_generation_`
   observably advances, so that reading the generation before `active_` on the audio thread can
   never race ahead of a publish still in flight.

Since only one non-RT thread publishes, there is no concurrent `publish()` to race with. The next
generation is computed locally with no atomic read-modify-write, the object moves into `retired_`
first, then `active_` is stored, and only then is the new generation number published.

`acquire_for_audio_thread()` reads the generation before `active_`. Because `publish()` stores
`active_` strictly before bumping `publish_generation_`, any object published at a generation up
to k, the value read, has already had its `active_` store land. Reading `active_` second therefore
always observes an object whose generation is at least k, and `reclaim()`, bounded to generations
below k, can never free the object this call is about to return.

In `RtSwapSlot::reclaim()` a zero watermark means `acquire_for_audio_thread()` has never returned
a non-null object. No retired entry can then be held by the audio thread, and every entry but the
active object is past.

### `modules/foundation/core/source/rig_graph.cpp`

`compile` clears the cached latency, the sink handle and the topological order before it does
anything else. A `compile()` that throws partway through, on a cycle, on several sinks or on none,
can then never leave a stale latency or sink value behind from an earlier successful one.

A node with no upstream edge is a root node. `process` feeds it the graph's own live input, for
instance an ASIO device's captured audio, so a rig can start directly from live input without a
synthetic source node.

The host's own inputs array is never handed to a node directly. Hosts pass a one-element array,
while a multi-input node such as `MixerNode` reads all `K_MAX_FAN_IN_OUT` slots. Routing the external
input through slot 0 of the fixed-size gather array means every node sees a full-width array whose
unused slots are `nullptr`, and no node reads past the host's array.

An empty graph must still fully define its output. Leaving the caller's buffer untouched would
replay whatever it last held, SDL's raw stream buffer for one, which is audible garbage looping at
block rate.

### Output ports

A node declares how many output ports it has (`AudioNode::output_port_count()`, default 1) and the
channel width of each (`AudioNode::output_port_channels(port)`). Port 0 is the node's main output and
its width is `PortLayout::output_channels`; `compile()` refuses a node whose two answers disagree.
`RigGraph::connect(from, to, from_port)` names the port an edge reads, and `compile()` refuses a port
the upstream node does not declare, a count above `RigGraph::K_MAX_OUTPUT_PORTS`, and a port with no
width. `connect()` counts fan-out per output port: each port feeds at most
`RigGraph::K_MAX_FAN_IN_OUT` consumers, whatever the node's other ports feed.

`process()` gives a node its ports through `ProcessContext::port_outputs`, where `port_outputs[p]`
holds the channel pointers of port `p` and `port_outputs[0]` is `outputs`. The graph sets both on
every block; a caller that calls `process()` directly leaves `port_outputs` null. A node with one
port ignores the table. A node with more than one must run under `RigGraph`.

`port_outputs[p]` is null for a port no edge reads, and so is `outputs` when that port is port 0 of a
node with several. The graph keeps no buffer for it and the node leaves it out of its work, which is how
a room does not render a listener nobody hears. The sink's port 0 and the one port of any other node
always have their buffers. Which ports are read is settled by `compile()` and stays so until the next
`prepare()`, so a node may let the state behind an unread port stand still.

Each edge adapts its own port's width to the consumer's input with the rule of `channels_adapt`, so
a port 1 of two channels summed into a mono consumer arrives at half level, exactly as a main output
would. `disconnect(from, to)` removes every edge between the two nodes, whichever ports they read.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
