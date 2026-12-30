# tests/foundation/circuits/stages

## Helpers

Headers only the tests of this folder include, as `"foundation/circuits/stages/<name>.hpp"`.

| Helper | Does |
| --- | --- |
| `grid_reference.hpp` | Solves the grid node of one stage by bisection, takes the plate and its mean from that, and bounds a table's distance from them |
| `oversampled_stage_node.hpp` | Wraps one circuit stage in an 8x region as an `AudioNode`, for the alias-floor tests |

### The bounds of `grid_reference.hpp`

`K_JMC` is the JMC 80's V1a-shaped stage: a 10 kOhm source into a 1 MOhm grid leak, biased 1.5 V below
the cathode, gain 60, with a 194 / 115 V plate swing. `K_V5A` is the 5051's V5A and `K_EL34` a power tube,
whose two headrooms lie an order of magnitude apart. Three errors stand between a stage's float output and
the plate the bisected grid gives:

- **The bisection's own.** It stops at the spacing of doubles. Its terms (|Vg| + |Vs| + |bias|) / R each
  round at the double's unit roundoff, and the residual's slope is about 1 / Rs, so 16 roundoffs of that
  sum are left at the grid. The input map multiplies them by its slope, at most 1.1 at these circuits.
- **The table's.** `TabulatedTransfer` cuts a cell until three places between its knots lie within
  `K_RELATIVE_ERROR` of the smaller headroom. `table_error` allows twice that for the places between.
- **The rounding.** The input is a float, and the output is rounded to one.

`mean_plate` adds the bisected plate over an interval by Simpson's rule. No part of it knows a table, so it
is the oracle of the antiderivative and of the antialiased sample.

## `test_antialiased_transfer.cpp`

### `TheMeanCountsWhatLiesPastThePlatesReach`

An input far past the plate's reach holds the output at a headroom, and that part of the step counts in the
mean like any other. From -150 V to 40 V the stage spends most of the step at the supply headroom.

## `test_long_tailed_pair.cpp`

### `LongTailedPairDrivesItsTwoPlatesInOppositeDirections`

`// Matched amplitudes are not asserted.`

Whether the two amplitudes come out matched is not asserted: each grid sits behind its own
source and leak, and dossier question 6 leaves the pair's DC point open.

## `test_output_transformer_stage.cpp`

### `OutputTransformerStageSecondaryCarriesNoMean`

`// A transformer's secondary passes no mean.`

A push-pull pair driven through asymmetric clipping delivers a square whose two halves are not
equally long, and a saturating core compresses the taller half more than the shorter, so the
saturated waveform carries a mean even after the rolloff has removed the square's own. A
transformer's secondary sees d(flux)/dt and passes no mean at all (phase 11 spec section 14).

Stimulus: a 220 Hz square of amplitude 2.2 at 40 % duty, two seconds at 48 kHz, the mean taken
over the second second. With the saturation as the last element the stage read -0.063500
(2026-09-07); with the secondary's mean removed it reads +0.000005.

## `test_power_supply_sag_stage.cpp`

### `Small_PowerSupplySagStageRecovery.GainRecoversAlongTheEnvelopeAfterSilence`

`// After the loud run the envelope is 1 - a^L with a = 1 - c; silence multiplies it by a^S, and the next unit sample steps it to a e + c.`

With zero input the sag envelope decays by a = 1 - c per sample, so a subsequent unity-input
sample reads the gain at the decayed envelope; the closed form is the oracle.
