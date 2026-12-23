# Install SushiDSP

## Download a build

From v0.2.0 on, each release on the [releases page](https://github.com/SushiSystems/SushiDSP/releases)
carries the host app and the CLAP plugin, already built: a `.zip` for 64-bit Windows and a `.tar.gz`
for 64-bit Linux, each with a `.sha256` file beside it. The processor needs AVX2 and FMA.

1. Unpack the archive into a folder you can write to. The app keeps your settings, presets and
   recordings beside itself, so `Program Files` is the wrong place.
2. Start `sushidsp_host_gui`.
3. For the plugin, copy `SushiDSP.clap` from the `plugin` folder into a folder your DAW scans.
   [The plugin's README](../../applications/plugin/README.md) lists the folders.

On Windows the archive holds the Visual C++ runtime for the app. The plugin uses the one your DAW
or Windows already has; if the DAW can't load it, install Microsoft's Visual C++ Redistributable for
x64. The app opens the ASIO driver your audio interface came with; pick it in the settings. The
interface needs two inputs and two outputs, and a driver that delivers 16-bit, 32-bit or 32-bit float
samples; one that delivers packed 24-bit samples doesn't open. The v0.2.0 download has no ASIO: it
plays through Windows' own sound system only.

On Linux the archive is built on Ubuntu 24.04 and needs a glibc at least as new, and it exports WAV
but no MP3.

## Build it yourself

You need Git, Python 3.11 or newer, CMake 3.29 or newer and a C++17 compiler. Windows and Linux
both work. SushiDSP links two other Sushi libraries, SushiLog and SushiProfiler; the steps below
fetch and build them for you.

## Standalone

```bash
git clone https://github.com/SushiSystems/SushiDSP.git
cd SushiDSP
python -m pip install -e ./cli
sd setup
python -m pip install ~/.sushisystems/sources/*/*/cli
sd build
sd test
```

`pip` installs `sd`, the command you'll use for everything here, along with `sushicore` from PyPI
in a version `cli/pyproject.toml` allows. `sd setup` downloads what's listed in
`cli/sushistack.deps.toml` and remembers where your tools are. The second `pip` line installs `sl` and
`sp`, the commands of SushiLog and SushiProfiler, because `sd build` builds each library through its
own command. PowerShell expands no `*` there, so name the two `cli` folders `sd setup` made under
`~/.sushisystems/sources/`. The first build also downloads GoogleTest when no installed copy is
found.

If `sd` can't find your compiler, [the CLI guide](../guides/COMMAND_LINE_INTERFACE.md) explains
where it looks.

## With SushiHub

If you already use SushiHub, let it do the cloning:

```bash
hub add sushidsp            # clone it into the workspace
hub install-cli sushidsp    # put sd on the path
hub link sushidsp <path>    # adopt a checkout you already have, instead of hub add
```

A checkout you made by hand links as it is. `hub link` doesn't change anything in it.
