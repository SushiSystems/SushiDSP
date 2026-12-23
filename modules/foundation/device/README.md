# `modules/foundation/device`

The ASIO and SDL2 audio devices. This module's CMake file builds the libraries behind them.

## Owns

- `modules/foundation/device/include/SushiDSP/foundation/device/asio_audio_device.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/asio_backend.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/asio_backends.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/asio_callback_router.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/asio_driver.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/asio_driver_catalogue.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/asio_driver_listener.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/asio_driver_types.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/block_clock.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/block_monitor.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/block_server.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/device_counter_report.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/device_counters.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/device_log_category.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/in_memory_block_clock.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/in_memory_block_device.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/sdl2_audio_device.hpp`
- `modules/foundation/device/include/SushiDSP/foundation/device/steady_block_clock.hpp`

## Depends on

`core`, `audio_format`, `log` and `profile` (same tier).

## ASIO backends

`AsioAudioDevice` negotiates a format with an `AsioDriver` and serves its blocks. It names no ASIO
library, so it is built and tested on every platform. An `AsioBackend` finds and opens the drivers
through one library, and each has an adapter in `source/` that only translates calls and types:

| Backend | Library | Built when |
| --- | --- | --- |
| `CwAsioBackend` | [cwASIO](https://github.com/s13n/cwASIO), MIT, fetched at a pinned commit | on Windows with `SUSHIDSP_BUILD_ASIO` on |
| `SteinbergAsioBackend` | the Steinberg ASIO SDK, which a developer puts at `ASIO_SDK_DIR` | as above, with `SUSHIDSP_BUILD_STEINBERG_ASIO` on and the SDK there |

Both talk to the driver the interface's maker installed. `make_asio_backends()` returns those of the
build, cwASIO first. `AsioDriverCatalogue` joins their drivers into one list: a driver of the first
backend keeps its name, and one of a later backend carries the backend's label, as in
`Roland Rubix (Steinberg SDK)`, so the same interface can be compared through both. A new library
is a new adapter, a line in `asio_backends.cpp` and its sources in this module's CMake file.

cwASIO lists every driver registered with a class identifier. The SDK leaves out one whose COM
registration is gone; through cwASIO that driver is listed and refuses to open. A driver is loaded,
used and unloaded on one thread.

## Counters, dropouts and logging

A device never logs from its callback. It raises the `RtCounter` objects of `DeviceCounters`, and
the host adds them to an `RtCounterReporter` with `add_to` and writes one `WARN` per interval
under `K_DEVICE_LOG_CATEGORY` through `DeviceCounterReport`.

| Counter | Raised when |
| --- | --- |
| `no_callback` | A block arrives while no callback is installed; the block is answered with silence |
| `oversize_block` | The SDL2 request is longer than the scratch; the peak is the largest frame count |
| `arrival_gap` | A block arrives more than 1.5 block periods after the last |
| `overrun` | A block's processing takes longer than its own period |
| `driver_message` | The ASIO driver sends an overload, resync, latency-change or reset message, or a clock change |
| `driver_error` | The ASIO driver answers `signal_output_ready()` with an error from the callback |

`BlockServer` answers each block a device asks for: it runs the callback, interleaves a
multi-channel result, answers silence when no callback is installed or the block is longer than its
scratch, and raises the counters. `Sdl2AudioDevice` calls it from SDL2's audio thread, and
`InMemoryBlockDevice` calls it when a test asks, with no driver and no thread. `BlockMonitor` reads
its time through a `BlockClock`: `SteadyBlockClock` by default and `InMemoryBlockClock` in a test,
which moves it by hand.

`BlockMonitor` marks the `dsp.block` timeline at each arrival and keeps the two dropout counters.
It also records both counters in every block, as 0 or 1, so a record's `counter:` check always has
samples. A buffer switch that arrives while no device is open is counted in
`AsioCallbackRouter::orphan_switches()`.

The constructor of `AsioAudioDevice` writes one `WARN` naming both values when the driver cannot
run the requested block size or sample rate and the device falls back to the driver's own, and
`stop()` writes one `WARN` when `ASIOStop` fails. `SDL_PauseAudioDevice` returns nothing, so the
SDL2 backend has no status to log. The tests run the ASIO device against a driver in memory. The
two adapters need a real driver, and a test only checks that they refuse one that is not installed.

## Notes cited from the source

A comment in this module's files states one invariant and names this file. The reasoning
behind each invariant follows, under the name of the file that cites it.

### `modules/foundation/device/source/asio_audio_device.cpp`

`AsioDriver::can_run_at` is the only non-destructive way to ask whether a rate is available. The
device sets the rate only when the driver confirms it, so an unsupported request leaves the
hardware's current clock alone and does not fail the whole open.

Every channel in one direction must share a container format. The device keeps a single format
per direction and no per-channel table, so it rejects a mixed-format driver where a table-less
read would misinterpret the samples.

`format()` reports the rate negotiated at construction. A clock change mid-stream is counted as a
driver message and not followed.

### `modules/foundation/device/source/asio_callback_router.cpp`

An ASIO driver calls plain functions that carry no context, so where they lead is process-wide
state, and one router serves every backend. Two open drivers at the same time are a programming
error that the class documents and does not guard at run time.

The router acknowledges resync, latency-change and overload notices, so the driver does not keep
asking, and passes them to the listener. The device counts them in `driver_message` and does not
act on them, because reopening the driver is the host application's call. A reset request gets 0.
Answering 1 would claim that the device tears down and re-creates its buffers in response, which
it does not do. A real reset handler belongs at the host layer that owns rebuilding the format and
the buffers, and that layer does not exist yet. So 0 is the truthful "not handled" answer, and the
router also answers no when a driver asks whether the host knows the reset message. Time stamps
are declined, which keeps the driver on the plain buffer switch. A driver that ignores the answer
calls `buffer_switch_time_info` in its adapter, which forwards the block so that nothing is dropped.

### `modules/foundation/device/source/steinberg_asio_backend.cpp`

`asiodrivers.cpp` defines `loadAsioDriver` and `asioDrivers` and declares them in no header. The
SDK's own host sample declares them locally too, so a local `extern` is the sanctioned way to
reach them. `ASIOExit` leaves the driver loaded after a failed `ASIOInit`, and the next open would
meet a wedged process-wide state, so the adapter removes the driver itself.

Both adapters pass the desktop window where a driver wants a window handle. Console and library
hosts have no application window; the desktop window is the conventional stand-in, and drivers
that ignore the handle are unaffected.

### `modules/foundation/device/source/sdl2_audio_device.cpp`

Once stopped, the device must not keep a reference to whatever the caller's callback captured.
`SDL_PauseAudioDevice` waits for any in-flight callback to finish, so `stop` clears the callback
right after it.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
