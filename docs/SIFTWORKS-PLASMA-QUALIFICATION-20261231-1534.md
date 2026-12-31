# SIFTWORKS independent QA — 2026-12-31 15:34 UTC

Base: `f300b02cf816612510e97ee10511844f9243bcaa` (tree `a24677c2eb4495d73eab8ce7111ede4379d89f65`), draft #3. Qualification-only; the canonical session, fixture and model laws are unchanged.

## Distinct question
Can an authored virtual sequence distinguish a real completed goal from stock/turn exhaustion when all coincide on a boundary, and can it cancel at that real boundary without repeating work? Existing host and process witnesses exercise typical progression, pause, exact reopen and topology. They do not force both stages to exhaust exactly one turn of stock while the accepted-cell goal equals the independently measured change.

The new `plasma/qa/sequence_finite_stock_qa.cpp` creates a fresh virtual drawing and raw Lab with a deterministic toy seed. An independent manual Lab execution establishes each first actual accepted-cell count and emission count, then a separate finite-stock Lab executes precisely those two turns without Session sequence logic. The Session is run against that same raw fixture; its initial, post-preparation bookmark, pre-coating and final Lab serializations must equal the manual reference exactly. The test also counts actual coordinate material transitions and balances emissions against the accepted/escaped/blocked/rejected categories. All numbers are normalized fictional drawing-cell quantities, not calibrated semiconductor recipes or machine settings.

## Actual MSVC x64 CPU result
354 checks passed; changed canonical headers and all 47 model/process/example/app source dependencies (excluding unused UI translation units) matched the exact draft Git blobs. Linked the unchanged model/process static libraries from the admitted source-qualified native package; the compare between admitted source and this draft changes no compiled model/process implementation. No new model or UI modifications.

| Drawing and toy seed | Prep accepted/emitted | Film accepted/emitted |
|---|---:|---:|
| Edited larger left step, right cap closed; 117 | 9/84 | 66/84 |
| Default both bays open; 927 | 11/84 | 72/84 |

For each, both true goals win on their respective last allowed turn and exact stock exhaustion. Variant goals one accepted cell higher leave the exact measured state blocked, without manufacturing a bookmark or completed result. Empty preparation inventory blocks before any actual turn; empty coating inventory blocks at the genuine immutable preparation checkpoint. The test confirms byte-identical inert terminal/paused steps, five invalid plan bounds, refusal to clear a live plan, exact ready/paused/terminal reopen, and paused explicit clear followed by the ordinary manual mode executing precisely the unperformed coating turn. It does not rely on output text to decide a pass.

## Reproduction and next integration
Build this standalone C++20 witness with the existing plasma process/model libraries (equivalently link the same sources as the existing sequence session witness), including the `plasma` include directory. The executable returns nonzero on any failed assertion and reports `Virtual finite-sequence QA PASS 354 checks` in the passing reference run. This lane leaves engine-owned CMake unchanged; register this separate target during the next canonical engine integration if desired.

No GPU, Win32 foreground, live control, physical calibration, GUI authoring or hosted CI claim. The next independent QA dependency is the actual newly implemented multi-stage UI, especially the stage-progress controls, cancellation/refusal paths and minimal viewport when the engine lane lands them. Do not repeat unchanged native cases just to produce counts.
