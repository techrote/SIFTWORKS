# 2027-01-01 11:34 — Independent linked motif / column readout QA

Exact cumulative draft #3 base `77aab0e7328a39506e88b35e1c07ae1e2dd3aed7` obtained in an isolated fresh CloudPC checkout. This witness directly compiles the admitted C++20 model, example and process sources with the actual app's shared `pictureMotifText()` presenter and `observePictureColumnTrace()` readout; no mocks, duplicated simulator, process tuning, or runtime change. All observations are fictional unitless drawing-cell palette counts, not physical metrology, actual machine parameters, manufacturing recipes or calibrated process behavior.

## New, complementary coverage

The engine's existing 33-check native console witness used a single empty motif with the first two pages. This witness independently copies raw palette tiles, reconstructs three ordinary retained column-run stages, and tests the shared presenter over all pages of each of four actual reference colours in a nonzero-offset clipped selection. All page origins must match the raw independent oracle in row-major order, with each page repeating the correct *full* census; concatenating the full page range must reproduce the exact union without duplicates or omissions. It also exercises a nonuniform original 2×2 motif, partial final pages, legitimate zero-result page with one-past-end refusal, optional page zero equality, malformed page text and out-of-bounds refusal.

One actual ordinary default illustrative workflow produced a retained intermediate bookmark and committed current palette. Reference/current/bookmark runs agree with the three independently read raw picture planes. The 4,641-cell clipped region has 416 changed cells. All reference-colour single-cell lost motifs total 416 exactly; gained motifs of original colours total 12, and 404 changed cells introduce a colour absent from the reference. Together those gains reconcile to the same 416 changes. This difference is deliberate: searching tiles chosen from the original cannot discover a new colour that did not exist anywhere in that original. No physical identity or causation is inferred from this equality.

The witness read 192 canonical pages, including six nonempty partial tails. Query and refusal leave the full serialized Session byte-exact; an ordinary reopen reproduces the page and full saved bytes, and replacing the specimen obtains its own clean census. Exactly 8,964 low-level assertions passed (includes individual origin rows and interval checks, not 8,964 independent scenarios): GCC 14.2.0 C++20 /O2, actual native Linux executable `siftqa-motif` SHA-256 `798b729a8ed16e106822f631f52cd4f4915c29bf8c51ab2117ff19fe4e8a9307`.

Reproduce at repository root:

```sh
g++ -std=c++20 -O2 -I plasma plasma/qa/picture_motif_crossview_qa.cpp plasma/model/lab.cpp plasma/processes/*.cpp plasma/examples/*.cpp -o siftqa-motif
./siftqa-motif
```

Actual output:

```
Independent linked motif/column QA PASS 8964 checks; colours 4; clipped 4641 cells; changed 416; lost 416; gained 12; introduced-colour 404; full pages 192; partial tails 6
```

Scope: new standalone QA witness and dated evidence only, no engine/process/app edits, CMake registration changes, Windows foreground, CI dispatch or GPU. This tests the shared report text also used by console and native Motif modal, not another claim of GUI interaction or layout qualification. Next acceptance priority: ordinary integrated workflow usability or genuinely new behavior, not rerunning this pagination proof.

