# Gear packages

Gear that a person opens, changes part by part or with code of their own, bakes into a file and hands on.
Phases 20, 21 and 22 of [the SushiDSP design](README.md); the pages in the window are in [the
workshop](../GUI_UX_REDESIGN/WORKSHOP.md).

## Problem

An amplifier in the room can be changed: other tubes, another cathode capacitor, a rack preamplifier in front of
its power amp. The library solves the same parts as numbers in the source, so only somebody who builds it can
change one, and there is no way to hand the result to anybody.

## Solution

Four layers, each of use without the next.

| Layer | Answers | Phase |
| --- | --- | --- |
| Parts | What can be changed in this product, and by how much? | 20 |
| Sockets | Where can a person's own code take a part's place? | 20 |
| Package | How does changed gear travel in one file? | 21 |
| Programs | What is that code, and what may it do? | 22 |

### Parts

A circuit is built on a bench. It asks the bench for each stage and network by its name on the drawing, and the
bench returns the drawing's value or the person's. What the circuit asked for is the list a person sees, so no
table of parts stands beside the circuit to fall out of step with it.

**A changed part makes a new node.** The bias, the gain, the swing and the networks of a stage follow from its
parts when the stage is built, on the control thread. The rig publishes the new node as it publishes any edit,
so the audio thread runs the same code over other numbers and costs the same.

**The stock product does not move.** With no part changed, the node is built from the numbers it has, and its
golden files hold it to that. The JMC 80 and the HV-4's channel 3 carry figures from a circuit simulation where
the others carry parts. There a changed part scales the figure by what the triode's law gives for the new part
over what it gives for the old one.

| Part | Choices |
| --- | --- |
| A preamp tube | 12AX7, 5751, 12AT7, 12AY7, 12AU7 |
| A power tube pair | EL34, 6L6GC, KT88, 6550, 6V6GT, with the bias as a part of its own |
| A resistor, a capacitor, a potentiometer, an inductor | A quarter to four times the value in the drawing |
| A voltage, a frequency, a transformer's figure | Two thirds to one and a half times it |
| A clipping diode | Silicon signal, silicon rectifier, germanium, LED |

The laws and their sources are in [the circuits' page](../../../modules/foundation/circuits/README.md).

### Sockets

An amplifier has sockets for its whole preamp, each channel, what stands behind the loop and its power amp, and
three more between them. A pedal has its own. Code in a socket takes the place of that piece and the rest of the
circuit stays: a rack preamplifier of a person's own drives the stock power amp.

**A socket has a level.** A program's 1.0 is one volt at the jack, a full-scale sample in the loop or the power
tubes' clip, whatever the amplifier, so one program fits all of them.

**A program's knobs are the panel's.** `gain` follows the Gain of the channel in use, so the three channels of an
amplifier are three settings of one preamplifier. The panel is a list of parameters a plugin host automates, and
does not grow with the code in a socket. A knob the panel lacks stays where it starts.

**From nothing.** A blank pedal and a blank amplifier are products with sockets and nothing else. Their sixteen
numbered knobs take the names and ranges the code gives. The host does not list them in its selector; one comes
with a package or a preset made from it.

### The package

A package is one file, `<name>.sushidsp`, of JSON. It holds a piece of gear or a cabinet: the product's id, the
parts that differ, the code by its socket, where the knobs start, or a [cabinet](CABINETS.md) with its sounds.
The format is in [the module's page](../../../modules/session/gear_package/README.md). A preset holds the same
object for each slot, so a rig plays on when a package is taken off the shelf.

JSON costs a third more space than bytes do, through Base64. It needs no container of our own, reads in any editor
and goes through the parser presets have. The largest package, a cabinet of eight responses of 200 ms at 48 kHz, is
under half a megabyte.

### Baking

Baking turns the gear on the bench into a package. The gear has to pass first: it is built at 44.1, 48 and 96 kHz
and plays a plucked string with its knobs where they start, at the bottom and at the top. An output that is not
finite, that is silent, or that takes longer to compute than to play stops the bake and says so. The loudness
and the time a block took are shown.

### Programs

A program is a WebAssembly module with a handful of exports and no import.

- It runs on every system this library runs on, from one file.
- It can compute and nothing else. It cannot open a file, a socket or a window, and cannot read the host's
  memory, so opening a stranger's package is safe.
- A person writes it in C++ against four small headers, or in any language that compiles to WebAssembly.
  `sd gear new` writes a first one and `sd gear build` compiles it.

The engine is Wasmtime behind the port `ProgramLoader`, linked as a static library because the plugin is one file. It
compiles a module to machine code when the module is loaded, on the control thread. It is held to these rules:

| Rule | How |
| --- | --- |
| A module that asks for anything is refused | Its list of imports has to be empty |
| A module of another version is refused | `sushidsp_abi()` |
| A program cannot hold the audio thread | A deadline; past it the program is stopped and its socket is silent |
| A program cannot grow without end | 64 MiB of memory |
| A program asks the system for nothing while it plays | Its memory stops growing when it is prepared |
| The engine leaves the process alone | It checks bounds in the code it makes and installs no signal handler |
| Nothing of the engine outlives the plugin | It compiles on the calling thread, and its one thread ends with the last program |

## Who owns what

| Unit | Owns |
| --- | --- |
| `modules/foundation/core` | `GearModification`, `PartBench`, `GearProgram` and the interfaces a host asks a node for |
| `modules/foundation/circuits` | The benches, the sockets' stages, the laws of the tubes and the diodes |
| Each product | The names of its places, and its sockets |
| `modules/nodes/blank_gear` | The gear without a circuit |
| `modules/session/gear_package` | The design, its JSON, the file, the check before a bake, the port `ProgramLoader` |
| `modules/session/gear_runtime` | The engine behind that port, the headers programs are written against, the examples |
| `applications/host_gui` | The bench in the window, the folder of packages, and which slot holds what |

## Alternatives set aside

- Data only, without code. A changed part cannot bring a circuit the library lacks, and a rack preamplifier in
  front of a power amp is what people do to these amplifiers.
- Libraries of machine code. Each would have to be built for every system, and opening one would hand the machine
  to its author.
- A language of our own, or an interpreter. An interpreted preamplifier at four times 48 kHz does not fit a block,
  and a compiler of our own is a second project.
- A circuit described as a chain of the library's stages and networks in the package. It would freeze the
  constructors of `circuits` as a file format, and a program says the same and more.
- A lock that hides an author's parts. The reader is open source, so the lock would hold nobody.

## What it does not do

The DT-3, the noise gate, the pitch shifter and the two rack units have no parts and no sockets: nothing in them is
a drawn circuit of stages, or it is solved whole. A program's knob cannot be wired by hand to a knob of the panel
with another name.
