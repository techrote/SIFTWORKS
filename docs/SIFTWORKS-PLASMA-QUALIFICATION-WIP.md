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

## 2026-12-30 21:34 UTC — independent pending-mode resume and integrity follow-up

Exact base `5cc244129a2444d635976cc27a64f4e5936da7de`. Model implementation blob `85fcd7b0ff2ca0b0dd85f0dd9d150b6680a0b93d`, session adapter `052ba38f5d6ae214affd86dd11b5d5afb473e672`, etch modes `b51b79ed0b78011a1c17fcf90c2daebc95e532e1`. Independent QA source `plasma/qa/session_resume.cpp` uses the existing public session API and separate raw Lab with deliberately literal numerical profiles. No engine, process, app or legacy changes.

All **16/16 fresh assertions passed**, optimized GCC 14.2 C++20 warnings-as-errors Cloud CPU. The distinct gap addressed is a save while a newly selected tool is *pending* and has never executed, rather than a save of the last-executed mode. From one intact mesa: ICP first (90 packets), RIE (90), select PE with changed knobs but don't step, save, reopen, run PE (72), return ICP (90), return RIE (90). Literal explicit effective profiles are provided to an independent raw Lab; full serialized Lab bytes, history controls and actual profile agree at each step, not merely aggregate count. Uninterrupted PE and restored PE also match the entire wrapper. Exact prior ICP/RIE/PE knob selections survive switching. A valid-range edited active wrapper knob contradicting embedded Lab controls is rejected. An actual legacy raw Deposit snapshot after the named etches reopens as explicit ReferenceDeposit and the next film action is identical to uninterrupted state. A legacy zero-emission history with changed RNG is rejected through the Session loader.

The historical Session witness was also recompiled with all **23/23 assertions passing**, and prior sequential QA with **12/12**. Thus this supersedes the previous reported zero-history identical-inventory relocation gap: both zero-history and all-zero-accepted history relocation now reject in the current draft. General replay authentication remains outside documented aggregate validation. Native interactive input and GPU were not exercised in this lane; Stage C selective runtime is not qualified.

Reproduce from repository root:

```sh
g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror -I plasma \
    plasma/qa/session_resume.cpp plasma/model/lab.cpp \
    plasma/processes/etch_modes.cpp plasma/examples/mesa_fixture.cpp -o /tmp/sift-resume
/tmp/sift-resume
```

Engine integration proposal (not applied): add `siftworks-plasma-resume-check` from `qa/session_resume.cpp`, link `siftworks-plasma-processes`, register CTest `siftworks-plasma-resume`. Distinct from the existing session witness; if future schema changes, preserve the pending-mode semantics of this test rather than freezing wrapper format.

### Stage C acceptance design, pending canonical damage storage

Use small numerical columns containing SiC with independently authored local damage bins and clearly distinguish buried damaged cells below sound surface cells. Use the actual new damage storage once available, not a duplicate QA simulation. One deterministic single-column direct transport fixture should remove exposed damage, reveal a differently binned buried cell only after exposure, and verify a sound-material sibling at identical geometry is not silently assigned damage from profile intensity. A matched comparison across identical starting multi-column coupons should terminate at the same **accepted material removal**, not the same elapsed ticks, and report residual damage, actual depth histogram, stable per-cell identity, surface height spread and emitted/accepted stock independently. Include zero-source, inaccessible/covered damage, legacy no-damage import, and save/reopen between exposures; assert occupied cell decreases and stored damage state change separately. The acceptance threshold should be testable only after explicit model/storage semantics are agreed and must not imply real polish rate, measured roughness, or actual material chemistry. Do not mark Stage C complete from the current process-only scaffolding.
