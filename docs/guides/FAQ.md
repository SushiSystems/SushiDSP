# Frequently asked questions

Short answers to what a developer meeting SushiDSP for the first time asks. Each answer links to
the manual page that holds the detail.

## What is SushiDSP?

SushiDSP is a C++17 library of guitar amplifier and pedal models. It solves each circuit's
equations sample by sample in real time, with no neural network. You chain models in a rig, in
whatever order you like. [Getting started](../getting_started/INTRODUCTION.md) introduces it,
[Modules](../architecture/MODULES.md) lists the models, and the
[glossary](../reference/GLOSSARY.md) defines the manual's words.

## What do I need to build it?

Windows or Linux, Git, Python 3.11 or newer, CMake 3.29 or newer and a C++17 compiler.
`sd setup` provisions what `cli/sushistack.deps.toml` lists. [Install](../getting_started/INSTALL.md)
gives the prerequisites, and [the `sd` command line](COMMAND_LINE_INTERFACE.md) says how `sd`
finds a compiler.

## Can I use it without building it?

Yes. The [releases page](https://github.com/SushiSystems/SushiDSP/releases) carries the host app and
the CLAP plugin for Windows and Linux. [Install](../getting_started/INSTALL.md) says how to start
them and what the downloads leave out. `sd package` makes the same archive of your own build, as
[the `sd` command line](COMMAND_LINE_INTERFACE.md) describes.

## How do I get and build it?

```bash
git clone https://github.com/SushiSystems/SushiDSP.git
cd SushiDSP
python -m pip install -e ./cli
sd setup
python -m pip install ~/.sushisystems/sources/*/*/cli
sd build
```

Then `sd test` runs the unit tests and `sd doctor` reports what is missing. PowerShell does not
expand `*`, so name the two `cli` folders under `~/.sushisystems/sources/` yourself. Build and
test through `sd`, which also sets the library search path. Every command is in
[the `sd` command line](COMMAND_LINE_INTERFACE.md).

## How do I run the standalone host?

`sd host` builds what is out of date and opens the host app. It opens an audio device, builds a
rig from the models, draws their front panels, and records and plays back takes on a timeline.
Use `sd host --type release` to pick the build type. Arguments after `--` reach the app. The
[host's README](../../applications/host_gui/README.md) describes it.

## How do I use the models in my own application?

Own an `AudioDevice`, build a `RigGraph` and call `process()` once per audio callback.
`applications/host/main.cpp` is a short example, described in
[its README](../../applications/host/README.md). `make_node()` creates a model by id.
`AudioNode::process()` and everything it calls must not allocate, lock, make a system call or
throw. [Architecture overview](../architecture/OVERVIEW.md) describes the interfaces, and
`sd docs` builds the API reference.

## Can I change an amplifier or build my own?

Yes. The editor opens an amplifier or a pedal, lets you change its parts and takes code of your own in place of
a piece of the circuit. [Make your own gear](MAKE_YOUR_OWN_GEAR.md) leads through it.

## Is there a VST or CLAP plugin?

`applications/plugin` builds `SushiDSP.clap`, a CLAP plugin that runs a rig saved by the
standalone host. Copy the built file into a CLAP folder. The
[plugin's README](../../applications/plugin/README.md) says where hosts look and how the rig is
chosen.

## Do I need SushiStack or other Sushi Systems repositories?

No workspace is needed. SushiDSP uses SushiCore, which pip installs with `sd`, and SushiLog and
SushiProfiler, which `sd setup` fetches and the core links. SushiHub is optional, and
[Install](../getting_started/INSTALL.md) shows both ways in. The core links no SushiRuntime, SYCL
or game engine. [The CLI's README](../../cli/README.md) says what `sd` takes from SushiCore.

## How is SushiDSP licensed, and can I use it commercially?

SushiDSP is open source under the Apache License 2.0, and commercial use is allowed. Keep the
licence and notices with the code. [`LICENSE`](../../LICENSE) is the binding text.
[`NOTICE.md`](../../NOTICE.md) lists third-party code and data, the terms of a build with the
Steinberg ASIO SDK and what the product names do not claim.

## Where do I report a problem, and can I contribute?

Open an issue on the repository for a bug or a design discussion.
[Contributing](../CONTRIBUTING.md) states the policy on outside contributions. Do not open a
public issue for a security problem: report it privately as the
[security policy](../../.github/SECURITY.md) describes.
