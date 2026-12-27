# tests/foundation/circuits/stages

## Helpers

Headers only the tests of this folder include, as `"foundation/circuits/stages/<name>.hpp"`.

| Helper | Does |
| --- | --- |
| `grid_reference.hpp` | Solves the grid node of one stage by bisection and bounds the float solve's distance from it |
| `newton_overload.hpp` | Drives a tube stage up to 400 V at its grid and counts the solves that stopped at their iteration cap |
| `oversampled_stage_node.hpp` | Wraps one circuit stage in an 8x region as an `AudioNode`, for the alias-floor tests |

### The bounds of `grid_reference.hpp`

`K_JMC` is the JMC 80's V1a-shaped stage: a 10 kOhm source into a 1 MOhm grid leak, biased 1.5 V below
the cathode, gain 60, with a 194 / 115 V plate swing. Three errors stand between the float solve and the
root:

- **The bisection's own.** It stops at the spacing of doubles. Its terms (|Vg| + |Vs| + |bias|) / R each
  round at the double's unit roundoff, and the residual's slope is about 1 / Rs, so 16 roundoffs of that
  sum are left at the grid. The input map multiplies them by its slope, at most 1.1 at these circuits.
- **The float solve's rounding.** The source voltage, the grid voltage and the divider's terms round once
  each: 8 float roundoffs of |bias| + |input| + |grid|.
- **What Newton leaves.** The residual f is convex and increasing, so an error of at most C s^2 stands
  behind a last step of s, with C = max f'' / (2 min f'), max f'' = scale / (4 transition^2) and
  min f' = 1 / Rs + 1 / Rg. A solve ends on a step of at most 1e-4 V; 1.01 covers the step's own error.

## `test_conducting_grid.cpp`

### `FollowsTheSourceDividerBelowTheCathode`

`// 3 V in is 2.9703 V of excursion.`

Below the cathode the Norman law's current is nanoamperes, so the grid sits on the Rg / (Rs + Rg)
divider of the input: 3 V in is 2.9703 V of excursion.

### `ReturnsTheRootOfTheNormanNodeEquationOnTheFirstSample`

`// The root is checked against an independent bisection.`

The solver's root is the root of the KCL the header states, checked against an independent bisection
below the 0.5 V knee, on it, and past it, where the conducting slope of 150 kOhm against the 10 kOhm
source pulls the grid 0.45 V off the divider (8 V in: 7.554 V of excursion against 7.921 V linear).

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
