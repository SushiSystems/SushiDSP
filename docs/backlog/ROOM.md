# Room

| ID | Pri | State | Title | Done when | Blocked by | Source | Origin | Opened |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| B-6 | P2 | unmeasured | Measure the loudest valid scene, then decide on a guard | the loudest scene `RoomScene::is_valid` admits is measured, and the owner has ruled whether a guard belongs in the node, the rig or neither |  |  |  | 2026-10-19 |
| B-14 | P2 | open | Weight the HRTF converter's diffuse average by solid angle | `tools/dsp/convert_hrtf.py` derives each direction's solid angle from the grid it finds |  |  |  | 2026-10-19 |
| B-15 | P2 | open | Close the near ear's miss above 5 kHz | a higher decoder order, or a decoder that trades the far ear for the near one, brings the near ear within 3 dB above 5 kHz |  |  |  | 2026-10-19 |
| B-16 | P2 | open | Run the tail's output cascade twice under a fade | a listener or microphone move blends the retiring and arriving coefficients on one line sum, two more biquads per ear in `LateReverb` |  |  |  | 2026-10-19 |
| B-17 | P2 | open | Give `BandResponseFit` an analytic Jacobian | the fit converges inside a higher cap; it stops at eight steps on about 60 % of fits and costs 4.33 ms for 150 fits against the 30 Hz republish budget |  |  |  | 2026-10-19 |
| B-18 | P2 | open | Settle the built room's loss below 500 Hz | a third measured room, or a low-frequency term tied to lightweight elements, sets the 125 Hz and 250 Hz figures |  | `docs/design/ROOM/README.md` §11 |  | 2026-10-19 |
| B-19 | P2 | open | Rebuild the room's line allocation for long decays | spec section 6.2 sizes the delay lines for the 12 s `RoomScene::K_MAX_DECAY_SECONDS` admits, or a measurement shows the 0.525 s lines do not thin audibly |  | `docs/design/SUSHIDSP/README.md` |  | 2026-10-19 |
| B-20 | P2 | open | Let furniture shadow and reflect | a placed furnishing blocks the line of sight and has an image of its own |  | `docs/design/ROOM/README.md` §9 |  | 2026-10-19 |
| B-21 | P2 | open | Give the listener one direct path per cone | each cone has its own direct path to the ears, at an HRIR pair each |  |  |  | 2026-10-19 |
| B-22 | P2 | open | Transcribe the remaining four material rows | brick, acoustic foam, the steel garage door and carpet on underlay join the table with a citation each |  |  |  | 2026-10-19 |
| B-23 | P2 | open | Give the SM57 its measured curve | Shure's published response is a second row of `microphone_model.cpp` with its own `MicrophoneKind` |  |  |  | 2026-10-19 |
| B-25 | P2 | open | Bound the raw octave step at the seam | a bound derived from the reference's own step holds the raw step across f_s |  |  |  | 2026-10-19 |
| B-26 | P2 | open | Shorten the tail's lines by the direct-delay compensation | the designer is told the compensation and the tail lands with the direct sound |  |  |  | 2026-10-19 |
| B-94 | P2 | open | Derive the early step-ratio bound of the moved-cabinet wave fade | The Medium_ wave-fade case reads a derived ceiling or swaps late enough to hold 1.01, instead of the characterised 1.025 |  |  |  | 2026-11-10 |
| B-100 | P3 | open | Size RoomNode::prepare's pair stages from the arrangement | prepare builds only the pair stages the arrangement uses, and the RoomNodeLogging cases run Small_ |  |  |  | 2026-11-10 |
| B-106 | P3 | open | Four furnishing and covering rows carry no measurement of their own | a limitation chosen on purpose; the detail file gives the reason |  |  |  | 2026-10-19 |
| B-107 | P2 | blocked | Four of the spec's fourteen material rows are not transcribed | B-22 is closed and the symptom is gone | B-22 |  |  | 2026-10-19 |
| B-108 | P3 | open | Modal damping at a soft boundary is about 30 % wrong | a limitation chosen on purpose; the detail file gives the reason |  |  |  | 2026-10-19 |
| B-109 | P3 | open | The tail carries nothing below the Schroeder frequency | a limitation chosen on purpose; the detail file gives the reason |  |  |  | 2026-10-19 |
| B-110 | P2 | blocked | Nothing between the node and the device bounds the output | B-6 is closed and the symptom is gone | B-6 |  |  | 2026-10-19 |
