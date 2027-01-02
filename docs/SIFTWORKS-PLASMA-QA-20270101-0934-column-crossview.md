# 2027-01-01 09:34 — Independent virtual picture column/cross-view QA

Exact cumulative draft #3 parent `3bf7340c562a5b9a1c21dc1ded88b65db6f6c2b4`. All 69 retained app/model/process/example C++ source/header blobs were checked against the parent before copying to a fresh isolated native workspace, and the new column-trace header `afde8f21c2d3e071ebf5f057a7bc6de6e090bfdb` separately checked. The witness directly links the verified production `model/lab.cpp`; no mock or algorithm replacement. This is fictional drawing-cell accounting only, not a material interface, physical measurement, real recipe, operating guidance, equipment or calibration.

## New independent evidence
The column-trace process-lane witness already reconstructed short runs and an actual gallery Session; this complementary test does not repeat that fixture. It cross-checks three standalone authored palette pictures with all five non-inferred triptych classes, distinct sides, and variable run boundaries. With an explicit bookmark, aggregate full-column traces must match direct independent raw counts and the existing triptych:
* reference-current unequal rows = FirstOnly + SecondOnly + ThreeDifferent;
* reference-bookmark unequal rows = FirstOnly + Returned + ThreeDifferent;
* bookmark-current unequal rows = SecondOnly + Returned + ThreeDifferent.

Individual palette counts match across all three pictures. At an interior absolute row split, stitching adjacent same-colour intervals recreates the complete maximal run list exactly; each stage and each comparison count is additive. Malformed palette data outside the requested column and invalid severity are refused rather than validating only visible cells. All inputs remain unchanged; no history or process state invented. Native MSVC x64 C++20 /O2 /MT on DevRig passed **2,344 checks**, for five drawing sizes through the maximum supported 512x512. Exact witness executable SHA256 `55fd4a488f4c4b2881bf06c4cef5d36900f0eac88bc451a6bdf38377ace65e06`.

| Drawing | Reference-current / reference-bookmark / bookmark-current unequal cells | Full triptych (ms) | All full columns individually (ms) | 32-line repeat average (ms) |
|---|---:|---:|---:|---:|
| 32x32 | 612/612/612 | 0.008 | 0.118 | 0.004 |
| 64x64 | 2456/2460/2456 | 0.025 | 0.551 | 0.009 |
| 128x128 | 9832/9832/9828 | 0.100 | 2.901 | 0.023 |
| 256x256 | 39320/39320/39320 | 0.357 | 16.243 | 0.059 |
| 512x512 | 157284/157284/157284 | 1.345 | 160.533 | 0.451 |

One actual native run; warm repeated line average includes test bookkeeping, all-column time includes collecting proof counts, not GUI frame timing, not a fixed speed claim. The views have different outputs and are not substitutes.

## Integration consequence
One explicitly selected column is inexpensive in this run. Do not generate an entire table by calling the standalone validated trace on every column every repaint: the production function checks `Section::valid()` on each whole picture for every selection; `lab.cpp:106-115` scans the full palette plane and optional severity plane. The measured maximum all-column request cost is about 160ms. This is an actual cost finding, not an allegation that current UI uses this path. If the engine lane later wants a multi-column view, prevalidate the exact immutable committed snapshot once, use its existing Lab revision/bookmark identity and selection range to form the read-only derived data, preserve strict malformed-source refusal before any trace and avoid stale reuse across replaced/reopened/branched pictures. Do not weaken `Section::valid()` or its out-of-selection negative controls. Single-column user selection is a sensible first integration.

No engine/process/app edits, CMake registration, UI/CLI integration, GPU, or new CI invocation. Scope is standalone `plasma/qa/picture_column_crossview_qa.cpp` and this dated evidence. Reproduce from repository root:
```bat
cl /nologo /std:c++20 /EHsc /O2 /MT /I plasma plasma\qa\picture_column_crossview_qa.cpp plasma\model\lab.cpp /Fe:column_qa.exe
column_qa.exe
```
