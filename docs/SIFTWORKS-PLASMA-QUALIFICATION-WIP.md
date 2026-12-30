# SIFTWORKS plasma qualification — WIP journal

## 2026-12-30 20:34 UTC — independent causal access and cross-operation continuation

Draft #1 base `20ac0ff1d02487943487cdfdc718ba0b99d90ce3`. Exact shared model Git blobs: `lab.hpp` `8a097e84b3ae31e0acfd0bec4b6a287a9cd4038e`; `lab.cpp` `7a006aa42ed10675b86beb8bec40813312a55cbc`. This lane owns `plasma/qa/sequential_access.cpp` and this journal; no model, process, UI, legacy or shared CMake modifications. It supplements, rather than reruns, the broad Engine Stage A and Process Stage B tests.

**Scope:** qualitative numerical-cell transport only. A fixed direction, one-cell column isolates immediate geometry from RNG or angular variation. No process calibration, equipment, vendor recipe, physical dimensions or semiconductor performance claim.

### Independent literal oracle

The cell sequence is top to bottom. E = Empty; I = InP; G = GaN; C = SiC; A = AlGaN; F = Film. Source=100, profile requests two entirely direct vertical numerical packets, with 100% acceptance for I and G and zero acceptance for other materials. Seed 19, etch stock 2 and separate film stock 1. Explicit profile intentionally differs from control bias/spread knobs to exercise the documented replacement semantics.

| Condition | Expected and observed section | Emitted / resolved |
|---|---|---|
| Initial | E I E G C A | none |
| Two packets, immediately updated geometry | E E E E C A | 2 / 2 accepted etch; I=1, G=1 removed |
| Matched zero-I-yield shadow control | E I E G C A | 2 / 2 blocked; no removal |
| Save and reopen immediately after etch | E E E E C A | identical original, live section, RNG, ledger and first profile/history |
| Three requested film packets on restored and uninterrupted copies | E E E F C A | 1 emitted / 1 deposited (separate finite stock) |
| Repeat deposition with exhausted stock | E E E F C A | 0 emitted |

The first packet removes the thin opaque lip; only immediate per-packet geometry makes the formerly shadowed GaN reachable by the second packet. The surviving SiC is the independent catcher for subsequent actual deposition. The film occupies the precise last traversed empty cell and does not magically replace or restore the removed GaN. Top recess changes from 3 to 2 demonstrative cells. Occupancy, material-specific removed/added ledger, source depletion, counts of total accepted/blocked/rejected/escaped, step controls/profiles/deltas and unchanged original are asserted separately. The no-source control also preserves both stocks and geometry with a history entry. Three snapshot corruptions test identity while occupancy stays equal, operation/history mismatch, and relocated protected-mask ownership at unchanged count.

### Actual results

Linux Cloud CPU, GCC 14.2, C++20 optimized warnings-as-errors: **12/12 PASS**. For focused reproduction from repository root:

```sh
g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror -I plasma \
    plasma/qa/sequential_access.cpp plasma/model/lab.cpp -o /tmp/sift-sequential
/tmp/sift-sequential
```

ASan+UBSan with leak scanning disabled also passed the same 12 (LeakSanitizer itself cannot run under this environment's tracing restrictions; no leak claim). As a test-power check, a temporary, unpublished model variant changed tracing to the step-initial frozen section while leaving mutation in the live section. The same witness exited 1 on its first assertion, rejecting the intended false behavior. No mutation was applied to the actual model. Native normal-window UI and GPU were not tested by this lane; no claim of Stage B UI integration or a complete Windows evaluator.

### Reproducible validation gap for Engine ownership, not a normal round-trip failure

A v1 tick=0 snapshot with original column E,I,G,C and edited current column E,G,I,C (same material counts, zero ledger, no masks and zero history) is currently accepted; `balanced()` returns true. In the numerical model such spatial relocation cannot occur without a step. The aggregate validator is not full replay/causal validation. This does not affect the positive unmodified save/reopen fixture; three actually malformed corruptions listed above correctly reject. A minimal proposed strengthening is to require current=reference when history has zero accepted changes (including zero ticks). More general arbitrary same-count relocations in snapshots with nonzero history would need either a documented trust boundary or replay verification under an explicit complexity/schema contract; the QA lane does not change that shared Engine policy. The exact synthetic observation was reported to the integration owner.

### Integration proposal (not performed by QA lane)

Add a focused target and CTest in the owner-managed standalone plasma CMake:

```cmake
add_executable(siftworks-plasma-sequential-check qa/sequential_access.cpp)
target_link_libraries(siftworks-plasma-sequential-check PRIVATE siftworks-plasma-model)
add_test(NAME siftworks-plasma-sequential-access COMMAND siftworks-plasma-sequential-check)
```

Use the same actual shared model on Linux and Windows. Subsequent QA should qualify process-specific state and observables against the integrated native UI, with exact version and direct actions, not repeat already-covered broad mode comparisons.
