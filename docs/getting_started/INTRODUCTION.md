# Getting started with SushiDSP

SushiDSP models guitar amps and pedals by solving their circuits. A Tube Screamer here is the
pedal's schematic, written as equations and solved for every sample, fast enough to run in real
time. There's no neural network involved.

It's a C++17 library, and the core needs nothing but the standard library and SIMD intrinsics. You
chain models the way you'd chain pedals on a board: add them to a rig and connect them in whatever
order you like. [The README](../../README.md) lists the circuits that are modelled so far.

## Try it

```bash
git clone https://github.com/SushiSystems/SushiDSP.git
cd SushiDSP
python -m pip install -e ./cli
sd setup
sd host
```

The last command builds the project and opens the host app. If something is missing, `sd doctor`
tells you what. [Install](INSTALL.md) has the requirements.

## When you start writing code

```bash
sd build     # build every target
sd test      # run the unit tests
sd docs      # build the API reference into build/docs/api-site/html/
```

[The CLI guide](../guides/COMMAND_LINE_INTERFACE.md) covers the rest of the commands. If you want
to change SushiDSP itself, read [CONTRIBUTING](../CONTRIBUTING.md) first.
