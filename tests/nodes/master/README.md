# tests/nodes/master

The expected loudness comes from the tone: a stereo sine of 1 kHz whose peak is L dBFS a channel reads
L LUFS, the first case of EBU Tech 3341. Its tolerance of 0.1 LU is the tolerance of the tests.

## `test_loudness_meter.cpp`

### `AQuietBeginningAndEndDoNotPullTheSongDown`

A second at -36, six seconds at -23 and a second at -36 make 77 blocks of 400 ms, one every 100 ms. 57 of
them hold the loud tone alone. Three on either side hold it for 100, 200 and 300 ms beside the quiet one,
lie 5.4, 2.8 and 1.2 LU under it and pass the gate. The 14 quiet ones lie more than 10 LU under the mean
and do not. The 63 that count have a mean of 0.955 of the loud mean square, 0.20 LU less: -23.20.
