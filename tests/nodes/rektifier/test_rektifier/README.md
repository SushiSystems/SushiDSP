# tests/nodes/rektifier/test_rektifier

`RektifierUnderTest` in `test_behaviour.cpp` names the amplifier's voices and the controls each listens to. The
contract of `tests/support/amplifier_contract.hpp` runs over them.

## `K_SCHEMATIC_GAINS`

The decibels from the input to the send, each from a nodal solution of the whole preamp at once: every
resistor and capacitor of the drawing in one matrix, and each triode as a current source with the slope
the Koren law gives at its resting point. The node solves the same circuit cut at every plate, so
the two agree only where the cuts and the values are both right. The band is 0.75 dB.
[The module's README](../../../../modules/nodes/rektifier/README.md) lists the table.

## `test_output.cpp`

One golden file per channel at 48 kHz and one at 96 kHz, each a case named after its file and compared at
-80 dB. A new pin gets a row in
[`modules/foundation/golden_compare/README.md`](../../../../modules/foundation/golden_compare/README.md).
