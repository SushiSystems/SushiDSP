# Install SushiDSP

You need Git, Python 3.11 or newer, CMake 3.20 or newer and a C++17 compiler. Windows and Linux
both work. You don't need any of the other Sushi libraries.

## Standalone

```bash
git clone https://github.com/SushiSystems/SushiDSP.git
cd SushiDSP
python -m pip install -e ./cli
sd setup
sd build
sd test
```

`pip` installs `sd`, the command you'll use for everything here, along with `sushicore` from PyPI
at the version `cli/pyproject.toml` pins. `sd setup` downloads what's listed in
`cli/sushistack.deps.toml` and remembers where your tools are. The first build also downloads
GoogleTest.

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
