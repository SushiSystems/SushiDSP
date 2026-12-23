# Changelog

## Unreleased

- 2026-12-24 — core: Breaking change: Gave an output port nothing reads a null entry in `ProcessContext::port_outputs`, so a node leaves it out of its work (`audio_node.hpp`).
- 2026-12-24 — room: Made `RoomNode` render only the receivers whose port is read (`room_node.cpp`).

## v0.3.0 — 2026-12-23

- 2026-12-23 — device: Breaking change: Made `AsioAudioDevice` take an open `AsioDriver`, found through `AsioDriverCatalogue`, in place of a driver's name (`asio_audio_device.hpp`).
- 2026-12-23 — device: Added an ASIO backend over cwASIO, which needs no Steinberg SDK, so a Windows download can open an interface's ASIO driver (`asio_backend.hpp`).
- 2026-12-23 — device: Made a driver that does not start up say why in its own words (`cwasio_backend.cpp`, `steinberg_asio_backend.cpp`).
- 2026-12-23 — cli: Raised sushicore to 0.27.1 with the other repositories of the stack (`cli/pyproject.toml`).
