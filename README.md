# SushiDSP

SushiDSP is a C++17 library for developers of guitar audio software: it models amplifiers and
pedals by solving their circuits' nodal equations sample by sample, in real time.

```cpp
    SushiDSP::RigGraph rig(actual.block_size, 4);

    // The node controls are set once here; applications/host/README.md says why.
    auto tube_dreamer = std::make_unique<SushiDSP::TubeDreamer>();
    tube_dreamer->set_drive(0.7f);
    // ...
    auto jmc80 = std::make_unique<SushiDSP::Jmc80>();
    jmc80->set_parameter_for_control_thread("preamp", 0.7f);
    // ...
    const SushiDSP::NodeHandle source_handle =
        rig.add_node(std::make_unique<SushiDSP::SineToneNode>(440.0f));
    const SushiDSP::NodeHandle tube_dreamer_handle = rig.add_node(std::move(tube_dreamer));
    const SushiDSP::NodeHandle jmc80_handle = rig.add_node(std::move(jmc80));
    rig.connect(source_handle, tube_dreamer_handle);
    rig.connect(tube_dreamer_handle, jmc80_handle);

    SushiDSP::PrepareInfo info{actual.sample_rate, actual.block_size, actual.output_channels};
    rig.compile(info);

    device->start(
        [&rig](const float* const* inputs, float* const* outputs, std::uint32_t frames)
        {
            SushiDSP::ProcessContext context{outputs, inputs, frames, 0.0};
            rig.process(context);
        });
```

Source: `applications/host/main.cpp`

## Build

Every build and test goes through `sd`, the Python package in `cli/`. CMake 3.29 or newer, on
Windows and Linux. Standalone, with Git and Python:

```bash
python -m pip install -e ./cli
sd setup
python -m pip install ~/.sushisystems/sources/*/*/cli
sd build
sd test
```

With SushiHub: `hub add sushidsp` and `hub install-cli sushidsp`, or `hub link sushidsp <path>`
for a checkout you already have. [docs/getting_started/INSTALL.md](docs/getting_started/INSTALL.md)
has the prerequisites for both, and
[docs/guides/COMMAND_LINE_INTERFACE.md](docs/guides/COMMAND_LINE_INTERFACE.md) every command.

## Status

Nine amplifiers are modelled, each with every channel: the JMC 80, the JMC 90, the Mark IIK, the
Mark VK, the 5051, the HV-4, the Dual and the Triple Rektifier, and the Triple Krown. The pedals are the
Tube Dreamer, the DT-3, the Noise Gate and the Pitch Shifter; the rack units are the Program EQ and
the FET Limiter. Cabinet convolution, room acoustics, a standalone host GUI and a CLAP plugin sit
beside them. The HV-4's phase inverter and power section use the JMC 80's figures, as
[its README](modules/nodes/hv4/README.md) says, and the Triple Krown is
[an approximation](modules/nodes/triple_krown/README.md); `sd backlog list` lists the open work.

## Documentation

[docs/README.md](docs/README.md) is the manual index. Read
[docs/CONTRIBUTING.md](docs/CONTRIBUTING.md) before changing anything.

## Licence

Apache License 2.0, see [LICENSE](LICENSE). [NOTICE.md](NOTICE.md) lists third-party
code and data, the ASIO SDK terms and the trademark position.
