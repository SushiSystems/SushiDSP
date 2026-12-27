# `modules/nodes/noise_gate`, Noise Gate

One `AudioNode`, mono in and mono out, registered as `sushidsp.noise_gate` in the role of a pedal. It
adds no latency. An open gate passes its input sample for sample.

## Parameters

| Parameter | Range | Start | What it sets |
| --- | --- | --- | --- |
| `threshold` | -90 to -10 dB | -55 dB | The level that opens the gate |
| `hysteresis` | 0 to 20 dB | 6 dB | How far under the threshold it closes |
| `range` | -90 to 0 dB | -80 dB | The closed gate's gain |
| `attack` | 0.05 to 20 ms | 0.3 ms | The time from closed to open |
| `hold` | 0 to 500 ms | 10 ms | The time it stays open after the last loud peak |
| `release` | 5 to 2000 ms | 250 ms | The time from open to the range, on a ringing string |

## What it listens to

`NoiseGateParts::GateDetector` hears the input between 120 Hz and 4 kHz, through two second-order
Butterworth filters. Mains hum lies under that band and most of a high-gain amplifier's hiss over it, so
the threshold can stand lower than the noise a meter shows. A 50 Hz hum is 15 dB down.

The level is the peak of the last 16 ms. A low E has a period of 12 ms, so the window always holds a crest
and the level of a held note is steady. A peak that decays has to choose between a time constant
short enough to close on a muted string and one long enough to bridge that period; the window does
both.

## When it closes

The gate opens at the threshold and closes the hysteresis below it, after the hold. A string that rings
out crosses each level once, so the gate does not chatter.

A second peak falls with a time constant of 120 ms, which is slower than any muted string and faster than
a ringing one. The ratio of the two is how much quicker than a ringing string the note has stopped. The
release runs that many times faster, up to twelve. A note that dies away is followed down by the
release on the control, and a palm mute is cut within 50 ms of the hand.

## The gain

`NoiseGateParts::GateGain` opens in a straight line of amplitude and closes in a straight line of
decibels. At 0.3 ms the attack costs a pick's first 14 samples at 48 kHz part of their level and makes no
click.

## Limits

- The gate decides from the signal it cuts. Placed behind a high-gain amplifier it hears the
  amplified hiss; it belongs in front of the amplifier or in its effects loop.
- It has no look-ahead, because that is latency.

## Dependencies

`core` and `math` of the foundation tier. No other node.

## Tests

`tests/nodes/noise_gate/test_noise_gate.cpp` holds the opening time, the single opening of a note that
rings out, the closing time of a muted one, the deafness to hum, the untouched open path and the
absence of heap allocation.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
