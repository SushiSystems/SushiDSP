# `modules/nodes/fet_limiter`, FET Limiter

One `AudioNode`, mono in and mono out, registered as `sushidsp.fet_limiter` in the role of a rack
unit. A field-effect transistor under a resistor divides the signal, and a rectifier that listens
after the divider charges the capacitor that opens the transistor.

The circuit is SushiDSP's own. It follows the idea of the feedback limiters of the 1960s and copies
the schematic, the component values and the name of none of them.

## Parameters

| Parameter | Range | Start | What it sets |
| --- | --- | --- | --- |
| `input` | -12 to +36 dB | 0 dB | The level into the divider; the threshold is fixed |
| `attack` | 20 to 800 µs | 200 µs | How fast the loop turns down |
| `release` | 50 to 1100 ms | 250 ms | How fast the capacitor empties |
| `ratio` | 4:1, 8:1, 12:1, 20:1 | 4:1 | The slope at 10 dB of turn-down |
| `output` | -36 to +24 dB | 0 dB | The level after the divider |

## The cell

`fet_limiter::GainCell` holds the two voltages of the circuit. The transistor in its ohmic region has
the conductance `2 I_DSS u / V_P²` for a control voltage `u` over pinch-off, so the divider under the
27 kΩ resistor plays

```
y = x / (1 + κ u),    κ = R · 2 I_DSS / V_P² = 27 kΩ · 6 mA / (2.5 V)² = 25.92 per volt
```

The rectifier takes `S |y|`, overcomes a bias `V_T` and charges the capacitor; the release resistor
empties it:

```
du/dt = max(S |y| − V_T − u, 0) / τ_a − u / τ_r
```

`u` stops at 2.5 V, where the transistor is fully open and the divider takes 36 dB.

### The threshold and the ratio

The rectifier starts at `S |y| = V_T`. The threshold is a peak of 0.1, -20 dB of full scale, so
`S = V_T / 0.1`.

A held level settles, with a release far slower than the attack, where `S |y| = V_T + u`. The slope of
the input's decibels over the output's is then

```
ratio = 1 + κ (V_T + u) / (1 + κ u)
```

It grows less steep as the transistor opens, which is the soft knee of such a unit. The ratio on the
switch is met at a loss of `1 + κ u = √10`, 10 dB. Solved for the bias, that is `rectifier_bias()`:

```
V_T = ((ratio − 1) √10 − (√10 − 1)) / κ
```

It reads 0.28 V at 4:1 and 2.23 V at 20:1.

### The attack

The loop is closed: as the transistor opens, the rectifier hears less. At the rated 10 dB the closed
loop answers a small step faster than the capacitor alone by exactly the ratio. The capacitor is
therefore charged with `τ_a = attack · ratio`, and the loop settles with the time on the control.

### The step

Both voltages of a sample depend on each other, so the cell solves them together. The backward Euler
step from `u₀` with `s = 1 / (f_s τ_a)`, `d = 1 / (f_s τ_r)` is

```
u (1 + s + d) = u₀ − s V_T + s S |x| / (1 + κ u)
```

With `A = 1 + s + d` and `h = u₀ − s V_T`, multiplying by `1 + κ u` gives a quadratic whose positive
root is the new voltage:

```
κ A u² + (A − κ h) u − (h + s S |x|) = 0
```

The product of the roots is negative while the rectifier conducts, so there is one positive root. The
cell tests that first: it empties the capacitor by `1 / (1 + d)` and solves the quadratic only when
`S |x| / (1 + κ u)` is over `V_T + u` at that voltage. The step costs one square root and no iteration.

## The node

The gain moves within a cycle of the signal, which makes harmonics, so `FetLimiter` runs the cell
between the two halves of `Oversampler4x`. Its latency is the oversampler's. `input` and `output` go
through smoothers with a time constant of 20 ms.

## Dependencies

`SushiDSP::sushi_dsp_core` for the node interface and `SushiDSP::sushi_dsp_math` for the oversampler
and the smoothers.

## Tests

`tests/nodes/fet_limiter/`. `test_gain_cell.cpp` holds the threshold, the 10 dB point and the slope at
each ratio, and both time constants against the equations above. `test_fet_limiter.cpp` holds the node:
a tone under the threshold, the latency, the two levels, the range of a control and the allocation
rule.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
