# tests/nodes/triple_krown/test_triple_krown

`TripleKrownUnderTest` in `test_behaviour.cpp` names the amplifier's voices and the controls each listens to. The
contract of `tests/support/amplifier_contract.hpp` runs over them.

No independent solution of this preamp exists, so no test holds the gain of a channel to a number. The
tests of this folder hold the order of the channels and what each switch does.

## `test_output.cpp`

One golden file per channel at 48 kHz and one at 96 kHz, each a case named after its file and compared at
-80 dB. A new pin gets a row in
[`modules/foundation/golden_compare/README.md`](../../../../modules/foundation/golden_compare/README.md).
