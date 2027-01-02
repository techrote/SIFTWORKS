# SIFTWORKS scientific qualification — snapshot portability (2027-01-01 19:34 UTC)

**Scope:** ordinary software record custody, not process fidelity. No physical equipment, recipe, calibration, operating settings, process comparison or modeled output optimization. The zero-source fixture executes no material-changing process. This is a QA-only investigation of the existing production native save/read APIs and does not modify them.

Exact draft #3 base 7eab69163f45b4aab4ce6ef4da2f41477f737211. DevRig MSVC 14.44 / C++20 / O2, isolated test executable, retained native CPU model/process static libraries. Comparison against the live branch pins found 57/57 source identities unchanged after newline normalization (6 raw exact, 51 equivalent CRLF/LF); the Session header also matched after CRLF/LF normalization. No GPU or foreground access.

## Native result

Strict QA exit **2**, **six reproducible format portability gaps**, eight positive controls and two additional grouped-read acceptance controls. Actual existing APIs:
- Zero modeled source, one actual step, exact entire specimen and finite stock retained. Two ordinary region metadata records added; classic raw and wrapped snapshot roundtrips are exact.
- Trailing invalid data is rejected. The audit never mutates the original session. Ordinary reset restores initial retained data and zero history.
- A standard C++ numeric facet grouping thousands on the output stream changes both raw and wrapped saved bytes. Neither grouped output can be reopened to the canonical state in a classic-locale reader.
- Inherited hex/boolalpha output flags change wrapped bytes and that wrapped output fails canonical reopening.
- The tested canonical raw and wrapped bytes can both be read with the grouped locale active; the demonstrated direction of failure is the noncanonical **write**, not an all-locale reader failure.

The result is an actual generic file-format portability problem across consumers/locales and flags. The normal app currently constructs its own streams, so this does not assert that an ordinary Windows locale change always reproduces the defect in its current UI. No actual experimental data was used and no physical model result was inferred.

## Format-owner handoff

Define a fixed serialization locale and formatting contract independently of UI presentation or caller stream state. Keep accepted historical canonical files readable. Preserve the caller's stream locale/flags when returning, including exceptions. Cover nested wrapper/checkpoint streams and raw model boundaries; retain strict validation of trailing/malformed records, do not relax parser requirements to accept accidental output. No scientific model changes are necessary for this correction.

Run `plasma/qa/locale_snapshot_qa.cpp` as an opt-in native C++20 executable linking the existing `siftworks-plasma-processes` and `siftworks-plasma-model` CPU libraries with `plasma` include root. Default strict acceptance returns 2 until all portability expectations pass; optional `--characterize` reports the same GAP lines without failing the characterization command. Do not register this as a passing CI test today. Once the format owner repairs the defect, register the strict invocation and rerun canonical existing persistence checks. No application/model/process source or shared CMake registration changed by this QA lane.
