# The DSP math library

The numeric building blocks of the models, in `modules/foundation/math`. The module depends on the C++ standard
library alone. [Its README](../../../modules/foundation/math/README.md) has the derivations behind each file.

| Block | Is |
| --- | --- |
| `Fft` | A radix-2 transform of a power-of-two size, its twiddles computed in the constructor |
| `PartitionedConvolution` | Uniformly partitioned overlap-save convolution. `InputSpectra` keeps the past input and `ResponseSpectra` the response, so a response can be exchanged without losing the input; see [the cabinets](CABINETS.md) |
| `Biquad` | One second-order section with coefficients and state in double: low-pass, high-pass, shelves and a peak, and the first-order shapes a coupling capacitor and a grid have |
| `SmoothedParameter` | A one-pole smoother; a knob's coefficients are computed again only while it moves |
| `Oversampler4x`, `Oversampler8x` | A fixed ratio through a cascade of polyphase halfbands |
| `Resampler` | Any ratio, which may move in every block |
| `SincResampler`, `FractionalDelay` | Whole signals off the audio thread: a file's rate, a response's delay |
| `NewtonRaphsonSolver` | The root of one equation, for the grid of a tube stage |
| `dk/` | Circuits solved whole by the DK method |

The compiler vectorizes the loops, for AVX2 unless `SUSHIDSP_ENABLE_AVX2` is off. There is no SIMD layer.
Intrinsics stand in two places outside this module, the room's reflection renderer and the core's denormal guard,
each behind a check of the instruction set.

## Two resamplers

They solve different problems and share no code. An amplifier's oversampler has a ratio fixed when it is built, and a
halfband per stage is both the cheapest and the sharpest answer to that. The clock of the DT-3 moves with its knob
between 20 and 82.5 kHz, which a cascade cannot follow, and a filter bank per ratio would allocate on the audio
thread. `Resampler` therefore walks one fixed prototype with a fractional phase.

### The halfbands

`tools/dsp/design_halfband.py` designs them and writes `halfband_coefficients.hpp`.

| Stage | Taps | Measured stopband | Passband ripple |
| --- | --- | --- | --- |
| base to 2x | 115 | -90.12 dB | 0.00027 dB |
| 2x to 4x | 27 | -101.60 dB | 0.00007 dB |
| 4x to 8x | 15 | -110.69 dB | 0.00003 dB |

Every other tap of a halfband is zero, and neither direction multiplies those. The round trip at eight times the
rate delays by 65 samples at the base rate.

### The prototype

`tools/dsp/design_resampler.py` writes `resampler_design.hpp`, the constants a caller may read, and the table
`resampler_kernel.hpp`, which no public header reaches. Neither is edited by hand.

| Property | Value |
| --- | --- |
| Half width | 34 input samples each side |
| Phases per input sample | 512 |
| Table entries | 17 410 |
| Kaiser beta | 10.0613 |
| Measured stopband | -100.48 dB at worst over [0.5, 256.0] |
| Measured passband ripple | 0.0001 dB over [0, 0.4] |

A half width of 32 stopped at -98.45 dB, short of the -100 dB asked for; 34 clears it by 0.45 dB.

`latency_seconds()` returns `34 / min(source_rate, target_rate)`, 0.708 ms at 48 kHz. **It is a look-ahead and no
offset.** An output at time *t* reads half a kernel on either side of *t* and waits until that input has come, but it
still carries the input of time *t*. Report the figure for delay compensation and size buffers with it.
Subtracting it as an offset misaligns the signal.

`prepare(source_rate, target_rate, max_input_frames, minimum_ratio)` sizes every buffer. The kernel spans more input
as the ratio falls, so `minimum_ratio` fixes the length of the history. `set_rates` allocates nothing, which lets the
DT-3 move its clock 32 times in a block of 256 frames. `tests/foundation/math/test_resampler.cpp` traps both calls.

## Circuits solved whole

`dk/` holds a solver for a circuit of capacitors, inductors, resistors, potentiometers, ideal op-amps and nonlinear
branches.

- `DkNetlist` describes the circuit on the control thread, over arrays of a fixed size (`K_MAXIMUM_NODES` is 16).
- `DkCircuit<S, N, I, O>` discretises it by the trapezoidal rule. `process_sample` solves one sample;
  `set_potentiometer` and `update_matrices_if_dirty` follow a knob once per block without allocating.
- `DampedNewtonSolver<N>` is a Newton solve with a halving line search that starts from the previous sample. It
  counts its calls, its worst case and what did not converge.
- `DenseLu<N>` factorises with partial pivoting, and only the block a circuit uses.

The solver works in double; float appears at the `AudioNode` boundary. A device law reaches it as a template
parameter, so nothing here names a tube or a diode. The laws are in `modules/foundation/circuits`, under `models/`.

**A branch is a port of a device and not a device.** A 12AX7 has two, grid to cathode and plate to cathode, and an
EL34 three. A 12AX7 carries three interelectrode capacitances as well, so one gain stage with three capacitors of its
own is a `DkCircuit<6, 2, 2, 1>`. Without them its input corner, near 22 kHz behind a 68 kΩ stopper, is missing and
the stage does not null against its SPICE deck.

DK is the library's only circuit solver. A tree of wave digital filters was planned and withdrawn by the owner, since
everything the roadmap needs is solved by DK.

| Uses it | For |
| --- | --- |
| `LinearNetwork`, and the networks between the stages of the drawn amplifiers | Networks without a nonlinear part |
| `DiodeClippedNetwork` | A network with a string of diodes in it |
| `FmvToneStack` | A passive tone stack |
| The Tube Dreamer | Its clipping stage and its tone network |
| Program EQ | Its passive network |

The tube stages of the amplifiers do not run on it: they solve their grid with `NewtonRaphsonSolver` and bound their
plate, as [the amplifiers](AMPLIFIERS.md) say.

## Fixed capacities

| What | Value | Where |
| --- | --- | --- |
| Convolution partition | 128 frames up to 50 kHz, 256 above | `PartitionedConvolution::partition_size_for` |
| Oversampling | 8x in the amplifiers, 4x in the Tube Dreamer and the FET Limiter | The products |
