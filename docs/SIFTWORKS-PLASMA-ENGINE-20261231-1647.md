# Engine integration witness — display readout cache (31 Dec 2026)

Baseline: draft #3 commit `7913a6bcb1322b67b4634080a1042e4842636484`, tree `80d312ee6dd09c6af5b17e91f079532c629b9151`.

This is an engine presentation improvement, not a change to virtual process behavior. Paused or repeated native-window repaint previously repeated the same whole-specimen diagnostics, ledger-balance validation, reference layout discovery and after-checkpoint regional scan. The app now uses the same canonical computations through an owning readout cache. Its live key is the Lab runtime revision. The regional key additionally includes the frozen checkpoint identity and exact saved intervals. Region-only edits rebuild only the regional census. Operator-only controls do not change these display measurements. Reset, specimen change, independent reopen (including equal tick), and actual model changes cannot reuse an old key. Cache entries are not persisted. The authoritative CSV export remains an uncached independent calculation.

On the exact source baseline, compiled the new host witness using C++20, g++ -O2; 183 assertions passed twice. Every diagnostic field, balance, layout, regional material/face/severity count was compared against direct computation. Included fresh/repeated reads, step, checkpoint, region edit, selection-only controls, coating turn, same-tick saved-state reload, reset, replacement including a severity plane, and exact serialized state and authoritative CSV equality. The model and physics are unchanged.

Matched host readout microbenchmark (400 static read groups, same specimen/checkpoint/windows, exact checksum 869200, not simulation/render timing):

| Run | Uncached elapsed ms | Cached elapsed ms | Cache builds live / region |
|---|---:|---:|---:|
| 1 | 62.4429 | 0.142294 | 1 / 1 |
| 2 | 62.4553 | 0.128994 | 1 / 1 |

The times are this isolated Linux host and fixture only; they do not demonstrate a proportional frame-rate improvement, acceleration of evolving steps, hardware realism, or production fabrication capability. Cache still recomputes on each changed live revision. Win32 app source integration and host CMake test registration are included; native Windows interactive and DPI qualification are not claimed. The next meaningful engine task is a measured live-change presentation/diagnostic cost review or normal Windows author-edit/reopen witness when the shared workstation is free, not another repeat of this static witness.

All operations are the existing dimensionless educational virtual model. No real equipment controls, recipes, calibration, hardware parameters, or process rules were added.
