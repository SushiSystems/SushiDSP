# tests/nodes/tubescreamer

## Helpers

Headers only the tests of this folder include, as `"nodes/tubescreamer/<name>.hpp"`.

| Helper | Does |
| --- | --- |
| `clip_stage_reference.hpp` | A host solve of the clip stage's equations, written without the DK solver, that the clip stage's converged-model null test compares against |

With s the source, u the inverting node, h the voltage across the input capacitor, g the one
across the ground leg capacitor and v the one across the feedback network, and the nullator
giving u = s - h, `clip_stage_reference.hpp` integrates `dh/dt = (s - h) / (Rin * Cin)`,
`dg/dt = (u - g) / (Rg * Cg)` and `Cf * dv/dt = (u - g) / Rg - v / Rf - 2 * Is * sinh(v / (n * Vt))`,
and returns u + v.

## `benchmark_tube_screamer_circuits.cpp`

### The Tube Screamer blocks

`// The Tube Screamer's blocks are the product module's own.`

The Tube Screamer's two blocks come from the product module, because the circuits are the
pedal. The case prices exactly the description the TubeScreamer node runs.
