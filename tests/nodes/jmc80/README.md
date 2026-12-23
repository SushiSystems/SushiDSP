# tests/nodes/jmc80

## `test_jmc_tone_stack.cpp`

### `JmcToneStackAtEightTimesRateMatchesBaseRateWithinFifthOfADecibel`

`// Float coefficient quantisation stays within 0.2 dB.`

The stack moves inside the 8x region in phase 7 step 1; at fs/f0 \~ 3840 the float biquads' coefficient
quantisation must not shift the response by more than 0.2 dB.
