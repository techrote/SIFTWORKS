# Process-laboratory checkpoint — 2026-12-31 20:04 UTC

Exact draft #3 base 2888aae1568463b15d8b39b6c5b48d556d3ecea2; all 53 copied app/model/process source dependencies matched their exact remote blobs. This source-only increment belongs to the process/example diagnostic lane. No model, engine/app, QA, factory, physical laws, parameters, recipes or saved-state change.

## Two-window picture registration

Repeated motifs in an authored virtual drawing can look similar yet differ in their original layout, orientation or subsequent committed picture. The existing film-patch and topology diagnostics describe components and regions but do not compare explicitly corresponding coordinates between two windows within one picture. The optional read-only `processes::observePairedPicture(session,left,right,orientation)` adds that distinct visual tool. Exactly two ordered disjoint equal-width intervals; each row paired in forward or reflected column order, explicitly selected, no resampling or automatic best-fit. The gap is not observed.

Each local pair reports one of EqualBoth / ReferenceEqualOnly / CurrentEqualOnly / DifferentBoth plus independent left/right changed-color flags. Reference equality is not current equality; equal color can remain equal even when both picture pixels changed. Pair IDs are local coordinates, not material identity or trajectories. Per-pair labels and aggregate four-class counts are available to an optional viewer; nothing automatically modifies a Session, windows, geometry, controls, history or save. Pending surface tags identify committed picture only, not pending preview. Counts are toy grid-coordinate comparisons, not dimensional quality, physical uniformity, material provenance, morphology, device performance, fabrication calibration or a process recommendation.

## Genuine native CPU witness

The hand-drawn 7×2 chart exercises all four equality classes and all four left/right change masks (one each), the intentionally ignored gap, explicit reflected mismatch and invalid shape/window/different picture refusals. Existing canonical editable gallery is used without introducing a new reference format, renderer, process or parameter:
- Identical authored step motifs: 792 equal paired coordinates across two selected 18-column toy windows.
- Deliberately capped right authored motif: 10 original differences, no newly introduced change prior to any action.
- Explicit reflected orientation of the original stepped motifs: 30 differences; the drawing is directional and must not be silently aligned.
- Existing ordinary toy action commits native picture changes: six newly different pairs; exact independent coordinate census across committed/reflected/original arms.
- Byte-exact save/reopen preserves diagnostic, original region selection, and picture/metadata; current-cycle pending phase remains equal to the committed picture until the ordinary native commit.

Cloud GCC C++20 focused native witness passed **4,364 checks** (including exact visible coordinate comparisons, not a count of scenarios). Existing unrelated nanogrowth unused-variable warning only. Reproduce with existing process CMake target siftworks-plasma-paired-picture-check, or compile:
```sh
g++ -std=c++20 -O0 -Wall -Wextra -Werror -Wno-error=unused-variable -Iplasma plasma/model/lab.cpp plasma/processes/*.cpp plasma/examples/*.cpp plasma/processes/tests/paired_picture_witness.cpp -o sift-paired-picture
./sift-paired-picture
```

Engine handoff, only if useful: expose a manual two-window visual comparison with the Forward/Reflected selection explicit. Show original equality separately from current equality and independent color-change flags; no implied ranking, no best-alignment algorithm, no process or machine settings, no automatic trial/region replacement. A paired coordinate's left and right source locations can be mapped directly from the selected intervals. Existing connected Film patch UI remains separate. No Windows GUI/GPU or actual equipment claims; no repeat of prior patch or void segmentation oracle.
