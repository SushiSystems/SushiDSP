# Changelog

## Unreleased

## v0.3.0 — 2026-12-23

- 2026-12-23 — device: Breaking change: Made `AsioAudioDevice` take an open `AsioDriver`, found through `AsioDriverCatalogue`, in place of a driver's name (`asio_audio_device.hpp`).
- 2026-12-23 — device: Added an ASIO backend over cwASIO, which needs no Steinberg SDK, so a Windows download can open an interface's ASIO driver (`asio_backend.hpp`).
- 2026-12-23 — device: Made a driver that does not start up say why in its own words (`cwasio_backend.cpp`, `steinberg_asio_backend.cpp`).
- 2026-12-23 — cli: Raised sushicore to 0.27.1 with the other repositories of the stack (`cli/pyproject.toml`).
