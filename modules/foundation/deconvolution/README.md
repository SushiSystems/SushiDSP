# `modules/foundation/deconvolution`

Makes impulse responses from recordings of a test tone. It has no `AudioNode` and never runs on the audio
thread. The reasons behind it are in [the design](../../../docs/design/SUSHIDSP/DECONVOLVER.md).

## Owns

| Header | What it holds |
| --- | --- |
| `captured_response.hpp` | `capture_responses()`, the whole way from recordings to finished responses |
| `test_tone.hpp` | `make_test_tone()` and `read_test_tone()`, which also takes another program's tone |
| `recording_alignment.hpp` | `align_recording()`: finds the tone, reports faults, takes the clocks' drift out |
| `deconvolver.hpp` | `Deconvolver`: divides recordings by one sweep |
| `response_finish.hpp` | `finish_responses()`: trim, level, rate and length of one take |
| `deconvolution_log_category.hpp` | `K_DECONVOLUTION_LOG_CATEGORY` |

## Depends on

`io`, `log` and `math` (same tier).

## Making a response

```cpp
const SushiDSP::TestTone tone = SushiDSP::make_test_tone({});
// Play tone.samples through the cabinet and record it at the same rate.
const auto results = SushiDSP::capture_responses(tone, {{recorded, 48000.0}});
```

Each result holds a `RecordingReport` and, when the recording was usable, an `Ir`. `ResponseMode::Ready` is
trimmed to half a millisecond before the sound, 200 ms long, faded at its end and at -0.3 dBFS. `ResponseMode::Raw`
keeps the measured level, the recording's rate and 50 ms ahead of the sound.

Recordings whose sound arrives within 20 ms of each other count as one take. They share one trim and one gain, so
the delay and the level between two microphones stay.

## Logging

`capture_responses()` writes one `WARN` for each recording it refuses, with the reason, and one when the tone is
silent.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
