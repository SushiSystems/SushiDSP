# Frequently asked questions

Short answers to what a developer meeting SushiDSP for the first time asks: what it is, what it
needs, how to build and run it, what it leaves undone, how it is licensed and where to report a
problem. Each answer links to the manual page that holds the detail.

## What is SushiDSP?

SushiDSP is a C++17 library of guitar amplifier and pedal models. Each model solves its circuit
sample by sample in real time, at 4x or 8x the host rate: the schematic's own nodal equations,
with the triode and pentode laws in the loop. No stage is a trained network, and no stage is
fitted to a recording. The repository calls this a white box model.

A graph of `AudioNode`s, the rig, chains the models in any order, the way a pedalboard does.
The core depends on the C++17 standard library, SIMD intrinsics, SushiLog and SushiProfiler.
[Getting started](../getting_started/INTRODUCTION.md) introduces the library, and the
[glossary](../reference/GLOSSARY.md) fixes the words the manual uses.

## Which amplifiers and effects does SushiDSP model?

Eight circuits. The amplifiers are the JMC 80, the Mark IIK in lead
mode, the 5051 (lead channel) and the HV-4 (channel 3). The pedals are the
Tube Dreamer and the DT-3, and the rack units are the Program EQ and the FET Limiter. Cabinet impulse-response convolution, a room model and the
splitter, mixer and pan nodes that wire a rig together sit beside them.

[Modules](../architecture/MODULES.md) lists each module with the id it registers under, such as
`sushidsp.jmc80`, and links to its README. That README says where each constant comes from and
lists, in a stand-in table, every figure nobody has published. The product
names are SushiDSP's own, and [`NOTICE.md`](../../NOTICE.md) says what they do not claim.

## What do I need before I can build SushiDSP?

- Windows or Linux.
- A C++17 compiler and CMake 3.29 or newer.
- Python 3.11 or later, for `sd`, the repository's CLI.
- `sushicore`, which `python -m pip install -e ./cli` installs from PyPI in a version
  `cli/pyproject.toml` allows.

`cli/sushistack.deps.toml` lists what `sd setup` provisions beyond those. GoogleTest comes
through CMake FetchContent, so nothing has to be installed for the test suite.
[Getting started](../getting_started/INTRODUCTION.md) has the first-run sequence.

## How do I install the `sd` command and build SushiDSP?

Run these from the repository root:

```bash
python -m pip install -e ./cli
sd setup --dry-run   # report what is missing and what would be written
sd setup             # provision it and write the tool paths to cli/config.local.toml
python -m pip install ~/.sushisystems/sources/*/*/cli   # the commands sd build calls
sd doctor            # report whether this machine can build
sd build             # configure if needed, then build every target
sd test              # build if needed, then run the unit suite
```

Every build action goes through `sd`; `cmake` and `ctest` are not called by hand. `sd` also sets
the runtime search path, so a binary started any other way will not find its libraries.
[The `sd` command line](COMMAND_LINE_INTERFACE.md) describes every subcommand and its flags.

## How do I run the standalone host?

`sd host` builds the tree if it is out of date, then starts `sushidsp_host_gui`. That
application opens an audio device, builds a rig out of the registered products, draws their
front panels, and records and plays back takes against a timeline.

`sd host --type release` chooses the build type, `--no-run` builds and stops there, and
everything after `--` reaches the host unchanged. The command exits 1 when the tree was
configured with `SUSHIDSP_BUILD_GUI=OFF`. No cabinet impulse response ships in the checkout, so
a fresh amplifier slot starts without one. The
[host's README](../../applications/host_gui/README.md) says what the host looks for at startup.

## Which platforms and compilers does SushiDSP support?

Windows and Linux, with a C++17 compiler and CMake 3.29 or newer. SushiDSP pins no toolchain.
`sd` searches for a compiler in this order:

1. An explicit `cxx`, set in a `config.local.toml` or as the `SD_CXX` environment variable.
2. The intel/llvm `clang++` that `sd setup --toolchain intel-llvm` provisions.
3. A `clang++` on `PATH`.
4. CMake's platform default: MSVC through the Visual Studio generator on Windows, the system
   compiler elsewhere.

`sd config` reports which step won and which generator was resolved. The golden-file
comparisons hold across compilers because `cmake/SushiDSPCompilerFlags.cmake` pins FMA
contraction off for every toolchain. The detail is under "Compiler resolution order" in
[the `sd` command line](COMMAND_LINE_INTERFACE.md).

## How do I use the models from my own host application?

The three hosts under `applications/` show the pattern: each owns an `AudioDevice`, builds a `RigGraph`
and drives `process()` once per audio callback. `applications/host/main.cpp` is the shortest. Every product exposes one
`NodeDescriptor` (an id, a name, parameters, ports and a `make()` function), so a host
instantiates a node through `make_node()` without naming its concrete class.

The real-time path carries one rule: `AudioNode::process()` and everything it calls allocates
nothing, locks nothing, makes no system call and throws nothing.
[Architecture overview](../architecture/OVERVIEW.md) describes the layers and the core
interfaces. `sd docs` writes the generated API reference to `build/docs/api-site/html/`.

## Do I need SushiStack or the other Sushi Systems repositories?

You need three of them, and the install steps fetch all three. pip installs sushicore with `sd`; it
supplies the `setup`, `doctor`, `link`, `unlink`, `config` and `env` commands. `sd setup` fetches
SushiLog and SushiProfiler, which the core links, and `sd build` builds them.

SushiHub is optional: SushiDSP builds and tests without it, and
[`INSTALL.md`](../getting_started/INSTALL.md) gives both ways in. `sd setup` provisions into the
shared root, `~/.sushisystems` (or `SUSHISYSTEMS_HOME`), whether or not the checkout sits in a
SushiStack workspace. Inside a workspace, `sd link` records the checkout in the workspace's
module registry, and `sushi-module.toml` makes it recognisable to `hub`. The core itself links
no SushiRuntime, no SYCL and no game engine.
[`cli/README.md`](../../cli/README.md) says what the CLI takes from sushicore.

## Is there a VST or CLAP plugin?

There is a CLAP plugin and no VST3 one. `applications/plugin` builds `SushiDSP.clap`, which runs
one rig in a DAW with no editor; [`applications/plugin/README.md`](../../applications/plugin/README.md)
says how its rig is chosen. It has been built and its adapter is tested; it has not been opened
in a DAW. Nothing installs it: copy the file to a CLAP folder by hand.

Beside it the tree holds three standalone hosts: `applications/host`, a minimal SDL2-backed host;
`applications/host_asio`, its ASIO-backed counterpart; and `applications/host_gui`, the rig-editing GUI.
[Architecture overview](../architecture/OVERVIEW.md) lists what is specified and not yet built.

## What does SushiDSP not do yet?

`sd backlog list` lists the open work, and each module's README says where its model departs from
the circuit. What a first-time user meets:

- The HV-4's phase inverter and power section use the JMC 80's figures as a stand-in.
- The Mark IIK is modelled in lead mode only, the 5051 on its lead channel and the HV-4 on channel 3.
- The host exports a mix as WAV or MP3 and writes no OGG.
- The plugin has no editor and there is no VST3 build.
- `applications/host_asio` takes one guitar and runs a mono chain; a stereo output carries the same
  signal on both sides.

`sd bench Mark2k` times the Mark IIK on your machine against the 1.5 ms it is allowed for a
256-frame block. Add any other model's name to time that one.

## How is SushiDSP licensed, and can I use it commercially?

SushiDSP is open source under the Apache License 2.0, and [`LICENSE`](../../LICENSE) is the
binding text. Any use is allowed, commercial use included, as long as the licence and the notices
travel with the code.

[`NOTICE.md`](../../NOTICE.md) lists the
third-party libraries a build links, the third-party data in the tree and the terms of a build
with the Steinberg ASIO SDK.

## Where do I report a problem, and can I contribute?

Open an issue on the repository for a bug report or a design discussion. Contributions from
outside Sushi Systems are not accepted yet, so an issue is the way in;
[Contributing](../CONTRIBUTING.md) says so in its first paragraph.

Do not open a public issue for a security problem. Report it privately by email to
mustafagarip@sushisystems.io or through GitHub's private vulnerability reporting, under the
repository's Security tab. The [security policy](../../.github/SECURITY.md) promises an
acknowledgement within 72 hours and an initial assessment within 7 days.
