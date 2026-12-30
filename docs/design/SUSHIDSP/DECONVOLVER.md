# Deconvolver

Makes the impulse response of a cabinet, a room or any other linear piece of equipment from a recorded sine
sweep, and writes it as a WAV that a response loader takes as it is. Phase 23 of [the SushiDSP
design](README.md). Its page in the window is in [the workshop](../GUI_UX_REDESIGN/WORKSHOP.md).

## Problem

[The cabinets](CABINETS.md) mix, align and play responses, and the repository has no way to make one. A person
with a cabinet and a microphone needs a second program for it, and then trims, levels and converts by hand.
The owner asked for a deconvolver in the manner of Voxengo's, inside this repository as a module, fast and
accurate, with a mode whose WAV can be used directly.

## What a response can hold

A response holds what is linear and does not change with time: the speaker at one level, the box, the
microphone and its place, the room, an equaliser. The gain of an amplifier, a pedal's clipping and a compressor
are outside it. For those the rig has its amplifiers and pedals, and the response stands behind them.

The program needs a recording of a known signal played through the equipment. A finished song or an isolated
track has no known input, so no response can be computed from it. Matching the tone of a track is another
method with another kind of answer, and is not part of this phase.

## Solution

1. The program writes a **test tone**: a marker, an exponential sine sweep, silence for the tail, the same
   marker again.
2. The person plays it through a clean power amplifier and the cabinet, and records each microphone.
3. The recording's drift against the tone is measured from its two markers and taken out by resampling.
4. The recording's spectrum is divided by the sweep's, with regularisation outside the sweep's band.
5. The response is trimmed, faded, levelled and written.

A tone made by another program works too: the division needs the tone's file and not its formula. Such a tone
has no markers, so its drift is not corrected, and the report says so.

### The test tone

| Setting | Default | Why |
| --- | --- | --- |
| Length of the sweep | 15 s | Below |
| Start | 20 Hz | A start at 10 Hz gained nothing that noise did not hide, and it drives a speaker below its range |
| End | Half the sample rate, cut at the last zero crossing | Farina: no fade-out, which would ring before the peak |
| Fade-in | 0.1 s, half a cosine | Starts without a click |
| Silence after it | 2 s | Longer than a cabinet rings; a room needs more, and it can be set |
| Markers | 0.1 s, 200 Hz to 8 kHz | Inside the band a guitar speaker plays |
| Level | -6 dBFS peak | Room for the converter; the volume is set on the power amplifier |

### Dividing

`H = Y conj(X) / (|X|^2 + e(f))`, zero-padded to the next power of two over the length of tone and recording
together, so nothing folds back. `e` is 1e-6 of the sweep's median power inside the band. It rises to the median
power itself over the octave below the start.

The harmonics a speaker adds land before the linear response, the second one `L ln 2` ahead of it with
`L = T / ln(f2 / f1)`: 1.47 s for the default tone at 48 kHz. The trim removes them.

### Drift

Two devices never run at exactly one rate. The markers pass through the same equipment, so its effect on both is
the same and cancels when one is correlated with the other. What is left of the distance between them, against
the distance in the tone, is the drift. The peak of the correlation is read between samples. The recording is
then resampled by that ratio with `SincResampler`.

Playing and recording on one interface has no drift, and the same code measures zero.

### The ready mode

The default. Its file goes into the cabinet node, or into another loader, without an edit.

| Step | What it does |
| --- | --- |
| Trim | Starts 0.5 ms ahead of the first arrival |
| Length | 200 ms, the longest the cabinet node takes, with a fade over the last 5 ms; shorter on request |
| Level | Peak at -0.3 dBFS |
| File | WAV, mono, 48 kHz, 24-bit PCM; 44.1 and 96 kHz and 32-bit float can be chosen |

Several microphones of one take are trimmed by one amount and levelled by one gain. Their difference in arrival
and in loudness is part of the sound of the pair, and the cabinet's **Align** can still take it out.

The **raw** mode writes the linear response untrimmed and unlevelled, as 32-bit float at the recording's rate.

### What is said about a recording

A wrong recording gives a file that looks like a response. Each one is therefore checked, and the result carries
a report.

| Finding | Effect |
| --- | --- |
| Shorter than the tone, silent, another sample rate, a marker that is not found | Refused, with the reason |
| Samples at full scale | A warning: the converter clipped |
| The tail has not fallen to the noise when the recording ends | A warning: record longer |
| Signal to noise, from the silence ahead of the tone | A figure, with a warning below 40 dB |
| Drift | A figure in parts per million |

## What the trial measured

A numerical trial compared the methods on a made-up cabinet of seven filters whose response is known. The error
is the power of the difference against the power of the true response, from 60 Hz to 10 kHz, at 48 kHz. No real
cabinet was measured.

| Case | Error | Worst magnitude |
| --- | --- | --- |
| Reversed sweep, 15 s, 10 Hz to 24 kHz | -64 dB | 0.006 dB |
| Division, the same sweep | -117 dB | below 0.001 dB |
| Division, 20 Hz to 24 kHz | -89 dB | 0.004 dB |
| The last, with speaker distortion and noise at -70 dBFS | -82 dB | 0.036 dB |

The length of the sweep, for a 10 Hz start with the same distortion and noise:

| Sweep | 3 s | 5 s | 10 s | 15 s | 30 s |
| --- | --- | --- | --- | --- | --- |
| Error | -74 dB | -77 dB | -81 dB | -82 dB | -85 dB |

- Doubling the length gains about 3 dB against noise. 15 s is where a longer sweep stops being worth the wait; a
  noisy room can take 30 s.
- 32-bit and 64-bit transforms gave the same figures. The trial used NumPy's transform; the
  repository's own `Fft` is held to the same bound by a test.
- A drift of 5 to 100 parts per million was read back to the third decimal. Corrected, the error was -82 dB, as
  without drift. Uncorrected, the magnitude was off by up to 0.6 dB.

## Literature

| Source | Taken | Set aside |
| --- | --- | --- |
| A. Farina, "Advancements in Impulse Response Measurements by Sine Sweeps", AES 122nd Convention, paper 7121, 2007 ([PDF](https://angelofarina.it/Public/papers/226-AES122.pdf)) | The exponential sweep to the Nyquist frequency without a fade-out; division with a regularisation that is small in the band and large outside it, which the paper takes from Kirkeby; one long sweep in place of an average of short ones | The reversed sweep as the inverse filter; its error in the trial was 53 dB larger |
| N. J. Bryan, M. A. Kolar, J. S. Abel, "Impulse Response Measurements in the Presence of Clock Drift", AES 129th Convention, 2010 ([PDF](https://njb.github.io/research/AES129_ClockDrift.pdf)) | Numerical inversion with enough zero padding, which it recommends over the reversed sweep; drift as an allpass on the response, removed by resampling; 1 to 2 ms a minute between professional interfaces, which is 17 to 33 parts per million | An electrical loopback to find the drift: it needs a second cable and a free input |
| H. Gamper, "Clock Drift Estimation and Compensation for Asynchronous Impulse Response Measurements", HSCMA 2017 ([page](https://www.microsoft.com/en-us/research/publication/clock-drift-estimation-compensation-asynchronous-impulse-response-measurements/)) | Reading the drift from the recording itself, by comparing repeated parts of it | Repeating the whole sweep, which doubles the time; two short markers do it here |
| A. Novak, P. Lotton, L. Simon, "Synchronized Swept-Sine", JAES 63(10), 2015; read from the [author's page](https://ant-novak.com/pages/sss/), the paper itself was not available | The place of each harmonic, `L ln m` | The synchronised sweep and its closed-form inverse: they keep the phase of the harmonics, which a cabinet response throws away |
| S. Müller, P. Massarani, "Transfer-Function Measurement with Sweeps", JAES 49(6), 2001; abstract only | Sweeps stand distortion and change over time better than noise sequences do | |
| [pyfar's measurement example](https://pyfar-gallery.readthedocs.io/en/main/gallery/no_binder/impulse_response_measurement.html) | The same order of steps in a maintained library: regularised inversion, product, window | Its high-pass at 40 Hz; the cabinet has a low cut of its own |

What people who capture cabinets do:

| Source | Taken | Set aside |
| --- | --- | --- |
| [Voxengo Deconvolver's help](https://www.voxengo.com/doc/deconvolver/) and [answers](https://www.voxengo.com/qna/product-deconvolver-6/) | Tone and recording as files, many recordings in one run, a peak at -0.3 dBFS; no single gain per file where levels between responses matter | The minimum-phase transform: its author calls it unstable and says a cabinet does not need it |
| [Sound On Sound, C. Cartmell](https://www.soundonsound.com/techniques/colin-cartmell-making-great-guitar-cab-irs) | A flat solid-state power amplifier; each microphone deconvolved by itself | 20 to 41 ms as the only length: it is a choice in the ready mode |
| [Tone3000's guide](https://www.tone3000.com/guides/how-to-capture-impulse-response-ir-speaker-cabinet) | 48 kHz, 24-bit, mono as the file others expect | |
| [Funkybot's guide](https://funkybotseviltwin.github.io/ToneXCaptures/ir-capturing.html) | A 30 s sweep as an upper choice; raising the power amplifier from silence | Minimum phase before mixing: **Align** exists for that |

The guides disagree on the length, from 12 s at Voxengo to 60 s at Sound On Sound.

## Design

The module is `modules/foundation/deconvolution`. It depends on `math`, `io` and `log` of its own tier, along edges
listed in `cmake/SushiDSPLayers.cmake`. It holds no `AudioNode` and never runs on the audio thread.

```
 SweepDesign --> make_test_tone() --> TestTone --> WAV
                                         |
 recordings --> align_recording() --> Deconvolver --> finish_responses() --> WAV
                      |                                     |
                      +---------> RecordingReport <---------+
```

| Unit | Does |
| --- | --- |
| `SweepDesign` | Plain data: rate, start, length, tail, level |
| `TestTone`, `make_test_tone()`, `read_test_tone()` | The samples and where the sweep and the markers stand; a file without the marker is a foreign tone |
| `align_recording()` | Finds the markers, resamples the drift away, cuts the part that belongs to the sweep |
| `Deconvolver` | Holds the sweep's spectrum and divides a recording by it |
| `ResponseFormat`, `finish_responses()` | The ready and the raw mode, over all the responses of one take |
| `RecordingReport`, `RecordingStatus` | What was found in a recording and why one was refused |
| `capture_responses()` | The whole way for many recordings; those whose sound arrives within 20 ms of each other are one take |

- Every unit works on samples. Files are read and written at the edge through `WavFile` and `AudioFileWriter`, so
  the tests need no disk.
- `WavWriter::Format::Pcm24` writes the ready files.
- The sweep's formula stands once, in `math` (`exponential_sweep.hpp`). This module and the tests' `signal_measure`
  both take it from there. `signal_measure` keeps its reversed-sweep method, whose figures are held by tests.

### Speed

`Deconvolver` transforms the tone once, so a take of eight microphones costs one transform for the tone and two
for each microphone. At 48 kHz the default tone needs a transform of 2^21 points. The target is one second for
one recording in a release build. `sd bench Deconvolver` measured a median of 221 ms for the default tone, from
samples to finished response, and 335 ms when a drift of 50 parts per million is taken out (15 repetitions each).

### Alternatives set aside

- A repository of its own. FFT, resampler, WAV files and the node that plays the result are here.
- An `AudioNode` that deconvolves while it plays. The whole recording is needed before the first sample.
- Averaging several sweeps. Farina measured more than 10 dB missing at 5 to 6 kHz in the tail of 50 averaged
  sweeps of 1 s, against one of 50 s.

## Tests

| Promise | Oracle |
| --- | --- |
| A tone divided by itself is one sample | Closed form, error below -45 dB: what rings ahead of the sample is cut off |
| A known cabinet comes back | The filters it was made of, error below -80 dB without noise |
| Second and third harmonics stay out of the response | The same cabinet behind a polynomial, below -70 dB with a 3 s sweep |
| A drift that was put in is found and removed | The ratio put in, within 0.1 parts per million |
| A foreign tone gives the same response as our own | The filters, below -70 dB |
| Two microphones of one take keep their delay and their difference in level | The values put in |
| A ready response goes through `IrLoader` and nothing is cut | The loader's own output |
| Each fault in the table of findings is reported | A recording with that fault put in |

A last check is by hand: a real cabinet captured with this module and with another deconvolver from one
recording, and both compared.

## Open questions

- Whether the program is also offered without the window, as an executable for whole folders of recordings.
- Which lengths other loaders accept. No source read for this page gives a limit; the ready mode offers shorter
  ones and names no device.
