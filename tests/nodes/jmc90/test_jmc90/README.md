# tests/nodes/jmc90/test_jmc90

`Jmc90UnderTest` in `test_behaviour.cpp` names the amplifier's voices and the controls each listens to. The
contract of `tests/support/amplifier_contract.hpp` runs over them.

`K_SCHEMATIC_GAINS` holds both channels to the gains of the module's README, at the default panel and with
the gain controls, Bass and Treble moved.

## `test_output.cpp`

One golden file per channel at 48 kHz and one at 96 kHz, each a case named after its file and compared at
-80 dB. A new pin gets a row in
[`modules/foundation/golden_compare/README.md`](../../../../modules/foundation/golden_compare/README.md).
