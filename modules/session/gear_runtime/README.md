# `modules/session/gear_runtime`

Runs the code people put into their gear, and holds the headers that code is written against. A program is
one C++ class, compiled to a WebAssembly module that reaches nothing outside its own memory.

`program_runtime()` compiles a module to machine code when it is loaded and hands out copies of it, each with a
memory of its own. A module that is refused is named with the reason, and its socket plays the stock circuit.

## Owns

| Header | Holds |
| --- | --- |
| `program_runtime.hpp` | `program_runtime()`, the `ProgramLoader` every rig of the process shares |
| `program.hpp` | For programs: `Knob`, `SUSHIDSP_PROGRAM()` and the runner behind it |
| `program_filters.hpp` | For programs: `OnePole` and `Biquad` |
| `program_math.hpp` | For programs: the functions `<cmath>` would bring |
| `program_abi.hpp` | The version, the sizes and the enumerations both sides agree on |

The four headers for programs include no other header, of this library or the standard one, so a compiler
needs nothing but this folder.

## Depends on

[`gear_package`](../gear_package/README.md), which declares `ProgramLoader`. The engine is
[Wasmtime](https://wasmtime.dev) 52.0.1, Apache License 2.0 with the LLVM exception, linked as a static library that
`cmake/SushiDSPDependencies.cmake` fetches. Only `source/` includes its headers.

## What a program may do

| Limit | Holds | What happens at it |
| --- | --- | --- |
| Reach | Its own memory; it imports nothing | A module that asks for more is refused |
| Time | A fifth of a second for one call while it plays, two seconds to prepare | It is stopped, and its socket is silent |
| Memory | 64 MiB, and none more once `prepare()` returned | A larger module is refused; a wish for more fails |
| Stack | 256 KiB of the thread's | It is stopped |

A program that divides by zero, reads outside its memory or runs into `unreachable` is stopped too. A stopped copy
stays stopped until the gear is built again. Stopping allocates once, on the thread that called; rendering allocates
nothing.

The engine installs no signal handler and starts no thread to compile, since the plugin shares its process with a
host that may unload it. One thread counts the time, every 50 ms, and ends with the last program.

## Writing a program

```
sd gear new my_preamp.cpp      # Writes a small working program
sd gear build my_preamp.cpp    # Writes my_preamp.wasm
```

Then open a piece of gear in the editor, turn it to **Inside** and load `my_preamp.wasm` into a socket. After
a change, `sd gear build` and the socket's **Again** button are enough.

A program is a class with five members, and one line after it:

```cpp
#include <SushiDSP/session/gear_runtime/program.hpp>

class Booster
{
    public:
        static constexpr SushiDSP::Programs::Knob K_KNOBS[] = {
            {"gain", "Gain", "dB", 0.0f, 24.0f, 6.0f},
        };
        static constexpr int K_OVERSAMPLING = 1;

        void prepare(double sample_rate)
        {

        }

        void set_knob(int knob, float value)
        {
            gain_ = SushiDSP::Programs::gain_of_decibels(value);
        }

        float process(float sample)
        {
            return static_cast<float>(gain_) * sample;
        }

    private:
        double gain_ = 1.0;
};

SUSHIDSP_PROGRAM(Booster);
```

| Member | What it says |
| --- | --- |
| `K_KNOBS` | The knobs, one to 64: id, label, unit, left end, right end, start |
| `K_OVERSAMPLING` | How many times the rig's rate it runs at in blank gear: 1, 4 or 8 |
| `prepare(sample_rate)` | The rate `process()` runs at; called on a fresh object, before any knob |
| `set_knob(knob, value)` | Where a knob stands, by its place in `K_KNOBS`, in its own unit |
| `process(sample)` | One sample in, one sample out |

A reset builds the object anew and hands it its knobs again, so a program needs no reset of its own.
`programs/rack_preamp.cpp` is a whole preamplifier written this way: two overdriven stages and four bands.

### What a sample is

A program's 1.0 is always the same thing on its side of the socket, so one program fits every amplifier.

| Socket | Input 1.0 | Output 1.0 |
| --- | --- | --- |
| In front of the preamp, a channel, the whole preamp | One volt at the input jack | The input jack, or a full-scale sample in the effects loop |
| Behind the preamp, behind the loop | A full-scale sample in the loop | The same |
| The power amp | A full-scale sample in the loop | The power tubes' full clip |
| Behind the power amp | The power tubes' full clip | The same |
| A pedal's sockets | The pedal's full-scale voltage | The same |
| Blank gear | A full-scale sample | The same |

### Whose knobs they are

In a stock amplifier or pedal, a program's knob follows the knob of the panel that has the same id: a program
with a `gain` turns with the amplifier's Gain, over the range the program names. One whose id the panel lacks
stays where it starts. In blank gear every knob gets a place on the front, with its label, as many as sixteen
in all.

### Which rate it runs at

In a stock circuit a program runs at the rate of that circuit, 4 or 8 times the rig's, whatever
`K_OVERSAMPLING` says. `prepare()` hears the rate either way, so a filter set from it is right in both.

### What it costs

The example rack preamplifier at four times 48 kHz takes 549 ns a sample as a module, 14 % more than the 483 ns it
takes as plain C++. A block of 256 samples costs 0.14 ms, which is 2.6 % of one core. The figures are the best of 200
blocks, and three runs agree to 1 ns; a fourth gave 502 and 427 ns. The build is a release build on a Ryzen 7600X.
`sd bench WasmProgram` takes them.

## Testing a program

Outside WebAssembly `SUSHIDSP_PROGRAM()` declares nothing, so a test includes the `.cpp` file and drives the
class through `SushiDSP::Programs::Runner`, as `tests/session/gear_runtime/test_program/test_rack_preamp.cpp` does.

`fixtures/rack_preamp/rack_preamp.wasm` beside those tests is `programs/rack_preamp.cpp`, compiled. One test holds
its sound against the class in C++, so a change to that program needs the module made anew:

```
sd gear build modules/session/gear_runtime/programs/rack_preamp.cpp -o tests/session/gear_runtime/fixtures/rack_preamp/rack_preamp.wasm
```

## Compiling without `sd`

`sd gear build` runs one command. Any clang++ that lists `wasm32` under `--print-targets` serves, with the
`wasm-ld` of LLVM's lld package:

```
clang++ --target=wasm32 -std=c++17 -O3 -ffreestanding -fno-exceptions -fno-rtti -msimd128 -mbulk-memory
        -I modules/session/gear_runtime/include my_preamp.cpp
        -nostdlib -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=65536 -o my_preamp.wasm
```

The stack is 64 KiB. A delay line belongs in the class, whose object is a global, and not in a local variable.

## The interface of a module

A program may be written in any language that compiles to WebAssembly. The module imports nothing, exports
its memory as `memory`, and exports these functions:

| Function | Does |
| --- | --- |
| `sushidsp_abi() -> i32` | Returns 1, the version of this table |
| `sushidsp_oversampling() -> i32` | Returns 1, 4 or 8 |
| `sushidsp_knob_count() -> i32` | Counts the knobs, at most 64 |
| `sushidsp_knob_text(i32 knob, i32 field) -> i32` | Returns the address of a zero-ended text: 0 the id, 1 the label, 2 the unit |
| `sushidsp_knob_value(i32 knob, i32 field) -> f32` | Returns 0 the left end, 1 the right end, 2 the start |
| `sushidsp_prepare(f64 sample_rate) -> i32` | Starts anew and returns the address of a block of 4096 `f32`, or 0 to refuse the rate |
| `sushidsp_set_knob(i32 knob, f32 value)` | Moves a knob |
| `sushidsp_process(i32 samples)` | Renders the first samples of that block in place |
| `sushidsp_reset()` | Forgets the sound and keeps the knobs |

An id is a name in `snake_case` that no other knob of the program has. An id, a label or a unit is at most 32 bytes
of UTF-8 on one line. A change to a row of this table is a new version, and a module of another version is refused.

## Designs

<!-- designs:begin -->
<!-- designs:end -->
