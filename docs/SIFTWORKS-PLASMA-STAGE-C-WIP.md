# Stage C process lane — 2026-12-30 21:04 UTC

Base draft head dfd02ddf2431bc41967373e6f4cd02d4469547d1. Shared header blob 8a097e84b3ae31e0acfd0bec4b6a287a9cd4038e and model implementation 85fcd7b0ff2ca0b0dd85f0dd9d150b6680a0b93d. Process-owned source is independent of host UI, session serialization and canonical storage.

## What PPDE means here

Public primary sources support using contactless plasma removal for SiC surface preparation / reducing subsurface damage before epitaxy:
- [Oxford Instruments ICP etch / PPDE](https://plasma.oxinst.com/technologies/icp-rie), vendor qualitative description of selective contactless material removal and damage/quality objectives.
- [Oxford Instruments SiC application webinar](https://plasma.oxinst.com/webinars/sic-from-substrate-preparation-to-device-fabrication-for-high-end-power-applications), vendor describes PPDE as an alternative to CMP and discusses device evaluation.
- [Oxford Instruments Semi Interface 2024](https://plasma.oxinst.com/media-centre/semi-interface-issue-1-2024), discusses studies of substrate and epi-layer damage removal.

Neither source supplies validation for the toy coefficients, damage-selectivity equation, packet geometry or numerical roughness. No recipes, real units, proprietary mechanism, equipment connection or calibrated performance claims. Severity-dependent acceptance is an illustrative hypothesis chosen to demonstrate a process distinct from generic etching. It is not a claim that actual PPDE operates by this exact law. No damage healing, induced damage, polishing endpoint predictor, or true surface roughness model yet.

## Process-owned deliverable

polishedSiC constructs real 96 x 42 SiC occupancy, heterogeneous depth-indexed severity (0..255), optional protected/sealed negative and identical undamaged geometry. Depth bins are original local surface depths in cells (0, 1–2, 3–5, 6+), not calibrated damage thickness; surfaceRange counts top-cell height range, not measured Ra. Damage metric derives from actual retained SiC and aligned severity (and rejects erasing severity while a formerly damaged cell remains). The fixture has no color-dependent physics.

polishLaw produces two matched transport and undamaged base acceptance profiles. The only intentionally varied input is SiC damageBonus. For severity d, base b, normalized bonus s, acceptance = min(100,b+round(s*d/255)); the integer expression is (s*d+127)/255. Other materials including masks have no bonus. Source controls gate packets once. Independent qualification should compare matched emitted counts, and **equal actual removed-cell counts** (coarse mean-recess equivalence for the same full-width SiC fixture). No assertion that local depths or surface range must be identical. Severity count, severity sum and bins separate from material mass ledger. No shortcut via painting a damage-colored film, clearing damage independent of removal, or rebuilding reference from live geometry.

## Verified now versus planned

Exact current shared host compiled with GCC release warnings-as-errors. Current stage_c_witness executed 529 checks including monotone/clamped acceptance, geometry equivalence, depth bins, invalid damage rejection, and an ordinary current-engine control with exact 300 actual removed SiC cells and an exact material ledger. Its remaining severity (computed by matching original severity to live retained occupancy, **not** native state) was 29115 across 284 damaged cells. No damage-aware transport, equal-depth paired results or snapshot support claimed yet.

Template adapters canonicalSiC and canonicalPolishProfile instantiate only when the engine declares Section::damage and SourceProfile::damageBonus. The witness then executes actual shared Lab on paired fixed seeds, comparing exact 300-cell endpoints, selective vs ordinary severity, undamaged identical controls, sealed/no-source negatives, exact snapshot continuation and reset. The selective branch is a deliberately pending integration acceptance test: its numerical outcomes have not yet been observed. Engine must ensure optional empty plane semantics are handled for older snapshots and freshly created fixtures, clear damage with removed occupancy, and use same immediate canonical order. Agree any field naming/rounding mismatch before admitting tests. This process lane does not implement a separate host or file format.

Integration after storage lands: add ppde.cpp and ../examples/sic_fixture.cpp to siftworks-plasma-processes; add C++20 executable siftworks-plasma-stage-c-check from tests/stage_c_witness.cpp, link process library, and register matching CTest. The test currently clearly reports BLOCKED if canonical damage is absent; do not count that exit status as Stage C qualification. Once engine adopts storage, use explicit compile-time requirement or stage check that refuses a blocked result before admission. Then connect actual named PPDE vs ordinary controls, fixture selection, damage diagnostics and snapshots in native session; verify exact state in independent QA. No Windows/GPU/UI test done by this lane.
