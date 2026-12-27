# `modules/nodes/pitch_shifter`, Pitch Shifter

One `AudioNode`, mono in and mono out, registered as `sushidsp.pitch_shifter` in the role of a pedal. It
moves a whole guitar signal, chords included, by up to an octave either way.

## Parameters

| Parameter | Range | Start | What it sets |
| --- | --- | --- | --- |
| `interval` | -12 to +12 semitones | -2 | The interval |
| `fine` | -50 to +50 cents | 0 | A detune on top of it |
| `mix` | 0 to 1 | 1 | The shifted signal's share |
| `level` | -24 to +12 dB | 0 dB | The output level |

## How it works

A reader runs along the recorded input at the ratio of the two pitches. Lowered, it falls behind the
input; raised, it catches up with it. Before either goes too far a second reader starts at a place where
the waveform is the same, and the first fades into it.

| Part | What it does |
| --- | --- |
| `SampleHistory` | The last 130 ms of input, readable as one run |
| `FractionalReader` | Reads between samples with a 32-tap windowed sinc, whose cut-off falls as the ratio rises so that nothing folds |
| `LagSearch` | Finds the lag at which the waveform repeats best |
| `OnsetDetector` | Hears a pick |
| `SplicingShifter` | Moves the readers and decides when to splice |

### The splice

The search compares 20 ms of the waveform with itself at every lag from 2.2 to 40 ms, first on a copy at
6 kHz and then to a fraction of a sample around the best one. The long range is what a chord needs: its
strings repeat together only after several periods of each. The fade takes 10 ms and holds the power
steady for the correlation it found.

A lowered reader splices as soon as the correlation has a peak above 0.985, or when 40 ms have passed. The
end of the range is no peak: there the waveform is alike and out of phase. A raised one
splices when it is about to run out of recorded input.

### The pick

A delay on a sustained note is not heard; a delay on a pick is felt. When the detector hears a pick, the
shifter fades to the newest input within 2 ms wherever the readers are. The attack is therefore heard at
once, and the slack of the splices is only taken up while the note rings.

## Measured in the study

These figures come from the Python study that chose the method, on synthesised guitar notes and chords. The
purity is the energy on the shifted partials over the energy everywhere else.

| Method | Purity | Delay of a pick |
| --- | --- | --- |
| Two heads with a fixed 30 ms crossfade | 2 to 13 dB | 13 ms |
| A bank of filters, each shifted in phase | 4 to 22 dB | 11 to 35 ms |
| A phase vocoder over 43 ms | 12.6 dB on the mean | 43 ms |
| A phase vocoder over 85 ms | 22.7 dB on the mean | 85 ms |
| **This one** | 17 to 25 dB on a chord, 20 to 29 dB on a low E | 1.4 to 2.8 ms from -7 to +2 semitones, 5.6 at +5, 6.9 at +12 |

Raising costs more delay than lowering, since the reader has to have recorded a period before it can
repeat one. The reported latency is 17 samples, the reach of the interpolator; the dry
signal is delayed by the same.

## Limits

- A string struck softly under a chord that already rings as loud is not heard as a pick. It is played
  with the delay of the reader at that moment, 40 ms at most.
- The formants move with the pitch, as they do on a retuned guitar.
- The study's material is synthetic. No recorded guitar was compared.

## Dependencies

`core` and `math` of the foundation tier. No other node.

## Tests

`tests/nodes/pitch_shifter/test_pitch_shifter.cpp` holds the interval and its purity at nine settings, each
string of a chord, the delay of a pick, the reported latency, the unison, the independence of the
host's block size and the absence of heap allocation. `benchmark_pitch_shifter.cpp` times a block.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
