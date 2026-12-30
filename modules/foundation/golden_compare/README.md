# golden_compare

Internal module: the stimulus and the residual comparison that the golden-file regression tests
use. Its headers are never installed, and no product links it.

The reference `.f32` files sit in the `goldens/` folder of the unit whose regression they pin, for
example `tests/nodes/jmc80/goldens/jmc80/`. Their record is the table below.

## golden_file.hpp

`stimulus(sample_rate)` is the one-second input every golden file was rendered from.
`compare_or_regenerate(directory, name, rendered)` compares `rendered` with `<directory>/<name>.f32`
and returns the RMS residual in dB. The caller passes the folder that holds the file. Setting
`SUSHIDSP_REGENERATE_GOLDEN` rewrites the file instead; `golden_mode_from_environment()` reads it,
and the overload that takes a `GoldenMode` lets a caller name the mode itself.

A regeneration measures nothing, so it reads as a 0 dB residual like a missing file, and every
golden test of a regenerating run fails. A second run without the variable confirms the new pins.

Where the reference samples live is the `GoldenStore` port (`golden_store.hpp`): `FileGoldenStore`
reads and writes the raw float32 files and is what the overloads without a store use, and
`InMemoryGoldenStore` keeps them in memory for a test.

The module depends on `log` and logs under `K_GOLDEN_COMPARE_LOG_CATEGORY`, declared in
`golden_compare_log_category.hpp`. A file it cannot open or that holds too few samples is an
`ERROR` and reads as a 0 dB residual; a regeneration is a `WARN`.

## Pins

Raw little-endian float32, one second, mono, named `<node>_<rate>.f32`. Stimulus and comparison
rule: `golden_file.hpp`. Tolerance: RMS residual <= -80 dB.

| File | Pinned by | Reason |
|---|---|---|
| tube_dreamer_48k/96k | phase 7 step 1 Task 3, 2026-08-26 | first pin; phase 6 step 2 behaviour |
| jmc80_48k/96k | phase 7 step 1 Task 3, 2026-08-26 | first pin; phase 6 step 2 behaviour |
| all four | phase 7 step 1 Task 4, 2026-08-26 | oversampler redesign (spec phase 7 step 1 §3), deliberate behaviour change; alias floors before/after: TubeDreamer -8.3 -> -9.6 dB, Jmc80 -3.8 -> -32.0 dB |
| jmc80_48k/96k | phase 7 step 1 Task 5, 2026-08-26 | tone stack moved into the single 8x region (spec phase 7 step 1 §3); Jmc80 alias floor -32.0 -> -20.4 dB |
| jmc80_48k/96k | phase 7 step 1 Task 5 fix, 2026-08-26 | 12AX7 Miller input capacitance on the V1b/V2a/PI grids, the interstage bandwidth the single 8x region exposed as missing; Jmc80 alias floor -20.4 -> -43.4 dB |
| mark2k_48k/96k | phase 9 step 2 Task 5, 2026-09-06 | first pin; Mark IIK lead mode after fix round 1 (`8c1ef6b`) |
| hv4_48k/96k | phase 9 step 2 Task 6, 2026-09-06 | first pin; HV-4 channel 3 after fix round 2 (`c75f393`) |
| dt3_48k/96k | phase 15 step 2 Task 2.6, 2026-09-07 | first pin; DT-3 variable-rate loop with the 8x-substepped NE570 rectifier (`9ba392a`), mode M / TIME 0.4 / F.BACK 0.45 |
| amp5051_48k/96k | phase 9 step 2 Task 4, 2026-09-06 | first pin; 5051 lead after fix round 2 (`d877855`) |
| hv4_48k/96k | phase 9 step 3 final fix, 2026-09-06 | input low-pass removed (`9c7c66d`); default peak -6.159 -> -6.044 dBFS |
| dt3_48k/96k | phase 15 step 2 Task 2.6, 2026-09-07 | first pin; DT-3 variable-rate loop with the 8x-substepped NE570 rectifier (`9ba392a`), mode M / TIME 0.4 / F.BACK 0.45 |
| tube_dreamer_48k/96k | phase 7 step 3 Task 8, 2026-09-07 | TubeDreamer rebuilt on the td_clip and td_tone DK blocks inside one 4x region (spec phase 7 step 3); the memoryless clipper, the 20 Hz input biquad and the LP/HP tone crossfade are gone, and K_LEVEL_UNITY_GAIN is re-calibrated 1.1078783 -> 0.6942987 against the measured chain |

| jmc80, amp5051, mark2k, hv4 (48k/96k) | phase 10, 2026-09-07 | plate-swing TriodeStage, level staging removed, LTP degeneration, power-grid scale, first-order couplings, corrected long-tailed pair with the shunt form, shared AC tail and local mu (spec the triode plate swing design spec in the version history); JMC 80 alias floor -43.4 -> -6.7 dB, known issue |
| mark2k_48k/96k | v0.1.0 phase A3, 2026-09-20 | the IIK's tone stack is terminated by V1A's 44 k plate impedance and Volume 1's 1 M, which the model omitted; residual against the old pin -28.2 dB, default peak still inside the -7 to -5 dBFS window so K_MASTER_UNITY_GAIN is unchanged (plan `docs/agent/2026_09_20_V0_1_0_RELEASE/PLAN.md`) |
| mark2k_rhythm_48k | SUSHIDSP phase 18, 2026-12-26 | first pin; the Mark IIK's rhythm channel |
| mark2k_48k/96k | SUSHIDSP phase 18, 2026-12-26 | the lead channel rebuilt from its schematic's networks, stage by stage; residual against the old pin +4.44/+4.82 dB, a different sound |
| amp5051_48k/96k | SUSHIDSP phase 18, 2026-12-26 | the lead channel rebuilt from its schematic's networks, stage by stage; residual against the old pin -4.75/-4.74 dB, a different sound |
| amp5051_rhythm_48k, amp5051_rhythm_crunch_48k | SUSHIDSP phase 18, 2026-12-26 | first pin; the 5051's rhythm channel, and with Crunch and Bright on |
| mark5k_clean_48k, mark5k_crunch_48k, mark5k_mark_two_48k/96k, mark5k_extreme_48k | SUSHIDSP phase 18, 2026-12-26 | first pin; one mode of each Mark VK channel and the third channel's Extreme |
| dual_rektifier_clean_48k, dual_rektifier_vintage_48k, dual_rektifier_modern_48k/96k, triple_rektifier_modern_48k | SUSHIDSP phase 18, 2026-12-26 | first pin; the Dual Rektifier's channels and the Triple's third |
| triple_krown_clean_48k, triple_krown_lo_48k, triple_krown_hi_48k/96k | SUSHIDSP phase 18, 2026-12-26 | first pin; the Triple Krown's channels |
| jmc90_a_48k, jmc90_b_48k/96k | SUSHIDSP phase 18, 2026-12-26 | first pin; the JMC 90's channels |
| hv4_ch1_48k, hv4_ch2_48k, hv4_ch4_48k | SUSHIDSP phase 18, 2026-12-26 | first pin; the HV-4's channels 1, 2 and 4 |
| hv4_48k, hv4_ch4_48k | tabulated tube stages, 2026-12-30 | the mean of a hard-driven stage counts the whole step past the plate's reach; residual against the old files -72.0 and -63.4 dB |

Regenerate one node with `SUSHIDSP_REGENERATE_GOLDEN=1 sd test --filter '*<Suite>*Golden*'`, or
every node with `--label medium`, and add a row here. An amplifier with a case per file regenerates one with
`--filter 'Files/Medium_<Suite>Golden.*/<file>'`. That run fails every golden test it
regenerates; run the same command again without the variable to confirm the pins. Confirm with
`git status` that only the intended files moved. On
2026-09-20 the FmvToneStack netlist moved jmc80, amp5051 and hv4 by -149 to -156 dB,
float32 rounding against a -80 dB rule, and their pins were kept.
