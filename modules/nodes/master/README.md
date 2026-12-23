# `modules/nodes/master`, the end of a mix

Three units a stereo mix ends in: `TruePeak`, `CeilingLimiter` and `LoudnessMeter`. None is an
`AudioNode` and none stands in `node_registry()`, because a mix has one end and a rig has many. The
host's `MasterStrip` runs them; [`applications/host_gui`](../../../applications/host_gui/README.md)
says in which order.

The module depends on `sushi_dsp_core` and `sushi_dsp_math`, whose `Biquad` the meter filters with.

| Unit | Runs on | Costs in memory |
| --- | --- | --- |
| `TruePeak` | One channel, sample by sample | 32 samples |
| `CeilingLimiter` | A stereo block, in place | A ring of `latency_frames()` samples a channel, and one gain per frame of the look-ahead |
| `LoudnessMeter` | A stereo block, which it leaves alone | 1000 bins of 16 bytes |

`prepare()` allocates on the control thread. `process()` allocates nothing, locks nothing and throws
nothing; the trap tests of [`tests/nodes/master`](../../../tests/nodes/master) hold the first.

## The true peak

A wave between two samples can stand higher than both. `TruePeak::push` works the signal out at three
points between each two samples, which makes four times the rate, as ITU-R BS.1770-5 asks of a
true-peak meter. Each point is a sum over 16 samples with a sinc under a Kaiser window of shape 6, and
the taps of a point sum to one, so a constant reads as itself.

The answer to a sample covers the stretch that began `K_DELAY` = 8 samples earlier, up to the sample
after it. A full-scale tone at a quarter of the rate, sampled 45 degrees off its peaks, has samples of
0.707 and a true peak of 1.

## The ceiling

`CeilingLimiter` keeps the true peak of a mix under `set_ceiling_db()`. Both channels take one gain, so
the stereo picture stays where it is.

1. The larger true peak of the two channels says which gain this stretch needs: `ceiling / peak` over
   the ceiling, 1 under it.
2. The lowest gain asked for within the look-ahead is held. It comes back to 1 along an exponential
   with a time constant of 80 ms.
3. The held gain is averaged over the look-ahead of 1 ms, so the gain reaches its low point as a
   straight ramp and arrives there with the peak.

The mix waits in a ring meanwhile, `latency_frames()` = look-ahead - 1 + 8 frames, 55 at 48 kHz, which is
1.15 ms. A mix under the ceiling passes bit for bit: the average is kept in 32-bit fixed point, so a
window full of ones sums to exactly one and no rounding collects.

`take_reduction()` gives a view the lowest gain since it last asked.

## The loudness

`LoudnessMeter` follows ITU-R BS.1770-5. Each channel runs through the K-weighting, a shelf that
stands for the head and a high-pass, both computed for the session's rate from the analogue corner
frequencies behind the 48 kHz coefficients the recommendation prints. The mean squares of the two channels are added and

```
loudness = -0.691 + 10 log10(sum)
```

| Reading | Spans |
| --- | --- |
| `momentary` | The last 400 ms |
| `short_term` | The last 3 s |
| `integrated` | Every block of 400 ms since `restart()`, gated |
| `true_peak` | The highest true peak since `restart()`, in dBTP |

The blocks of 400 ms overlap by three quarters: a new one ends every 100 ms. The gate drops the blocks
under -70 LUFS, and then those more than 10 LU under the mean of the rest.

The second gate needs every block again, and a song may be any length. The meter keeps the blocks in
1000 bins a tenth of a LU wide instead of in a list, each with its count and the sum of its mean
squares. A block within a tenth of a LU of the gate may fall on the wrong side of it; every other sum is
exact. The audio thread writes the bins as atomics and `read()` sums them on the control thread.

`restart()` takes hold at the next block. The true peak then takes the song to begin out of silence, so
the samples before it reach none of the points it works out.

A block that reaches `process()` with `counts` false, as when the tape stands still, moves the two
short readings and stays out of the other two. A meter that has heard nothing reads
`K_LOUDNESS_FLOOR`, -100.

## Designs

<!-- designs:begin -->
- [GUI_UX_REDESIGN](../../../docs/design/GUI_UX_REDESIGN/README.md): The standalone host window: the device panel, the transport, the rig chain editor and the workspace.
<!-- designs:end -->
