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

## 2026-12-30 22:34 UTC — independent cross-stage boundaries and diagnostic semantics

Qualified exact draft base `3e55e6a979118f068c9f875da62c922afa617bba`. Local compiled source Git blobs match that remote ref: model implementation `9835339fe592a3063700f7f369daf2bd006e1faf`, model header `83f2f8cbea9bfc53de3f68199baf23dcc66cd7bd`, cyclic phase implementation `d973b333b983fca7c9c895bd31035cedba1f4bc1`, phase header `2a84ff606a7369427d44ae3d1383e111cdb3d007`, polish law `da737b00e6a66e6fcd35f907ccb644fb35085668`, silicon fixture `c29f1b0388074f265c05eccef530fdbbcf78f75b`. This lane owns `plasma/qa/cross_stage.cpp` and this journal only; no process/model/app changes or duplicated full Stage D sweep.

**17/17 independent assertions PASS**, Windows x64 DevRig native CPU, MSVC 19.44.35228.0 Release, C++20 /W4 /WX. No GPU, foreground, interactive app, calibrated prediction or physical equipment claim.

- A single remaining film packet advances exactly one emitting Coat tick, and a single remaining etch packet advances exactly one emitting Clear tick. With exhausted etch stock the subsequent Remove does not increment completed cycles. A saved exhausted-boundary state continues byte-for-byte identically. This is a duration/packet emission convention, not success by actual accepted material change; the UI should show phase, actual accepted change and remaining packet inventory separately.
- A minimum nonzero activity of 1 in the existing numerical model emits one Coat packet (rounded), and phase/history agree. Do not mislabel this as source off or a physical dose.
- Stage C/D shared storage: a literal one-column SiC specimen with severities 255 then 127 accepted a single Film cell. A selective-polish packet was blocked by that coating. Canonical v2 material state, damage and selective profile history roundtripped exactly. Actual directional film clearing removed only Film, then a deterministic selective witness removed the exposed 255 cell and preserved the deeper 127 cell. Uninterrupted/restored full Lab bytes agree, with independent one-Film added/removed and one-SiC removed ledgers. Diagnostics report 127 residual severity and original-top-relative bin 1–2. This is a synthetic cross-operation geometry witness, not an assertion that users can yet select Stage D in the current app.
- A tiny two-column specimen became flat by coarse Film deposition alone, from non-mask top range 1 to 0, while original damage severity remained exactly unchanged and SiC removal was zero. Therefore **surface range is the outermost non-mask material top range, including films**, not a SiC-specific surface roughness measurement. In all future shared workflows label it accordingly, and add a separate SiC/top-of-selected-layer metric if needed. Existing damage-depth bins refer to original local non-mask top, not remaining distance from the evolving surface. Film side/floor adjacency can overlap for corner cells; they are not mutually exclusive inventories.

### Integration warning: independent checkpoint validity is not shared session consistency

A syntactically valid cursor claiming completedCycles=1 / Coat is accepted by the standalone loader alongside the independently valid exhausted Remove snapshot with completedCycles=0. This is not a defect in the intentionally separate cursor serializer; it is a boundary the forthcoming session-envelope integration must address. Binding the saved phase state to the relevant actual process history (including emissions, zero-stock waits, mode breaks and pending control changes), or treating the whole paired snapshot as an authenticated/coherent record under an explicit trust contract, is distinct from validating each member. Do not derive completed cycles from elapsed Lab tick alone (nonemitting attempts still add history). Test a mismatch at a phase boundary after integration, and preserve exact continuation on genuine save/reopen. A mode change or smaller phase duration must not leave a stale invalid phaseTick. Keep normalized illustrative controls, no real machine instructions.

### Reproduce and register

```sh
g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror -I plasma \\
    plasma/qa/cross_stage.cpp plasma/model/lab.cpp \\
    plasma/processes/drie.cpp plasma/processes/ppde.cpp \\
    plasma/examples/silicon_trench.cpp -o /tmp/sift-cross-stage
/tmp/sift-cross-stage
```

The separate Windows CPU target compiled that same source set. Proposed Engine-owned integration, not applied here:

```cmake
add_executable(siftworks-plasma-cross-stage-check qa/cross_stage.cpp)
target_link_libraries(siftworks-plasma-cross-stage-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-cross-stage COMMAND siftworks-plasma-cross-stage-check)
```

Next QA: the actual integrated Stage D app/session wrapper and phase boundary display, then independent normal-window interaction if authorized and appropriately scheduled; current native CPU test establishes only the cross-stage numerical witness.


### 2026-12-31 03:34 — independent workflow qualification (DevRig, MSVC CPU)
- Canonical input draft #1 head 85130d02c8733e1776c2b4e33e5f40bc7a153b9f. Exact process source blobs: workflow_readout.hpp 3a1db5c1c89e1398e31c6d520de539d4a6287c4a; workflow_readout.cpp 2778c2401a15e28c0ae285f44fc49d0c04c0dfbe; process test 34eee57d4b0290653e6655f6cde4dd55dfb68abd; process CMake 9f94c852b2939b188ed1cd1d497935a6d95a9a28. Reused isolated CPU engine source copy; four exact process files verified with git hash-object.
- New independent qa/workflow_readout_qa.cpp: enumerated all 19,683 ternary 3×3 checkpoints (retained solid stock / empty / newly coated), checked 98,415 window readouts (whole, partition, gapped), using fixed-point top access and unordered adjacency edge enumeration rather than canonical queue flood fill. Includes multiple material IDs, masked and film exclusions, enclosed and diagonal voids, removed/deepest/retained column counts, film reachability and all directions/material interfaces. 649,651 assertions PASS.
- Actual Session: Mesa and InP, 18 CobraICP field-etch steps, save/reload exact, select PECVD and ICPCVD independently from same persisted checkpoint, zero-source check, resume 8 steps, regional readout vs independent oracle, zero inaccessible new film, balanced ledger, save/reopen exact and one-step determinism. Mesa removed 458 cells, film 871 PECVD/826 ICPCVD after resumed step; InP removed 622, film 854/820. These are not equal-volume comparisons; independent process witness checks six matched accepted-film checkpoints separately.
- Zero source intentionally advances canonical Lab elapsed tick/history with zero packets, unchanged material and ledger; don't require byte-identical save for that operation. Dark projected field instead returns without history. Field-plus-ALD request rejects atomically; this QA does NOT claim chamber-assisted ALD. Exact current named process controls and all figures are virtual normalized educational units only.
- Native MSVC Release focused CTest: process witness PASS 2,954 checks (six paired equal-volume reference comparisons); independent QA PASS 649,651 checks. Local CMake scratch registration built/tested both; engine owner should add the three registration lines to canonical plasma/CMakeLists.txt. No engine/process source modification, no GPU, no hardware or physical recipe claim. Full suite not rebuilt in this focused pass.


### 2026-12-31 04:34 — independent v8 workflow boundary and severity QA (Cloud CPU)

Exact base draft #1 `c70b81b449e44b93132740269f5b4a67af5d2494`. Scope: new `plasma/qa/workflow_boundaries_qa.cpp` and this independent journal only. No engine/process changes, no production CI, no Windows/foreground/GPU claim. All fixtures and figures below are dimensionless toy simulation software evidence, not wafer processing recipes, hardware calibration, or manufacturing guidance.

GCC 14.2 C++20 optimized independent witness: **159,823 checks PASS**.

- Severity readout: 4,096 deterministic mixed-material 4×4 hypothetical before/etched/coated layouts, with exact severity edges 0/1/85/86/170/171/254/255, occasional absent aligned severity plane, pre-existing film (not counted as substrate), mask and orthogonal void/film interfaces. Six windows per layout: whole, three unequal partition windows, two gapped windows. This extends the prior capacity/face coverage sweep rather than re-running it. Independent fixed-point accessibility and unordered orthogonal edge enumeration check exact severity-cell conservation, summed severity, retained bins and the severity-binned up/side/down exposed/coated incidence. Bin sums reconcile material face counts wherever the severity plane is measured; absent plane is not misrepresented as a measured clean surface. Synthetic hypothetical inaccessible coatings are census inputs, not inferred physically realizable results.
- Narrow low-inventory real Session witness: imported two genuine raw Lab fixtures, widths 1 (sealed) and 2 (open), each with finite virtual etch stock 3 and film stock 2. Actual outputs: sealed 0/3 removed and 1/2 film (mask cap, not exposed substrate); open 1/3 removed and 2/2 film. With exhausted inventory, ordinary operation appends an elapsed zero-packet history step and preserves ledger/material; the frozen checkpoint guard itself makes NO history change before selecting coat. Tiny default region remains one full-width window. Invalid range, reversed/zero width and over-width metadata reject without changing serialized state; overlapping serialized v8 region list rejects. Width-2 split persists and resumes byte-for-byte, frozen checkpoint Lab bytes unchanged, exact original stocks restored on reset.
- Region-only v8 envelope: actual pending ALD, Nano and Beam modes with gapped window metadata, no invented after-etch checkpoint. Each new v8 save/load exactly reproduces its special-mode state and three further accepted/attempted operations; gapped boundary edit rejects. Distinct from existing v4/v5/v6 special-mode tests because v8 is selected by region editing even without an after-etch snapshot. No discrepancy observed in these scoped witnessed semantics.
- Important diagnostic distinction: severity workflow readout intentionally counts retained substrate (non-empty/non-mask/non-film), unlike a generic per-cell damage tally if a hypothetical existing Film already carries damage. This synthetic fixture covers that distinction; do not report aggregate damage as substrate-only damage without the correct selection.

Reproduce from repository root (the existing NanoGrowth unused-variable warning is permitted on GCC; all other enabled warnings as errors; no changed engine code):

```sh
g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror -Wno-error=unused-variable -I plasma \
    plasma/qa/workflow_boundaries_qa.cpp plasma/model/lab.cpp \
    plasma/processes/*.cpp plasma/examples/*.cpp -o /tmp/sift-workflow-boundaries
/tmp/sift-workflow-boundaries
```

Engine lane owns the app and canonical CMake, so proposed independent test registration (not applied by QA):

```cmake
add_executable(siftworks-plasma-workflow-boundaries-qa qa/workflow_boundaries_qa.cpp)
target_link_libraries(siftworks-plasma-workflow-boundaries-qa PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-workflow-boundaries COMMAND siftworks-plasma-workflow-boundaries-qa)
```

Next: verify field-workflow region/diagnostic export and actual normal-window interaction against the same exact native state once integrated by the engine lane, not another exhaustive replay of this witness.

### 2026-12-31 05:34 — independent native console regional/field export QA (Cloud CPU)

Exact draft #1 base `5450f049a2131520ceafe77fdab226496a180a01`. New standalone black-box witness `plasma/qa/workflow_cli_qa.py`; no engine, process, model, or shared CMake change. The native C++ console was compiled with installed GCC; the independent Python oracle reads the actual saved reference, after-etch and live material/severity grids and computes all region/material/severity-bin CSV values and the shared CLI display strings without importing Session, WorkflowReadout or its calculations. An independently implemented set-frontier accessibility check assigns orthogonal interface counts; expected row keys include both exact checkpoint and live ticks. All parameters, material observations, geometry and field weights are dimensionless fictional software evidence only.

**66,340 checks PASS**. Actual CLI command entry, not a mock; all expected keys/values and display strings matched across three live trials:

| Virtual witness | Explicit regional report rows | Whole reference rows | Accepted removed | Accepted film |
|---|---:|---:|---:|---:|
| Open layered specimen with virtual field | 207 | 69 | 61 | 553 |
| Sealed matched virtual field, gapped regions | 207 | 69 | 0 | 548 |
| Stored severity specimen, gapped regions | 309 | 103 | 300 | 514 |

- Raw immutable reference independently yielded the two visible openings used by the geometry-only three-region layout `[0,30), [30,55), [55,96)`. The sealed reference had no visible vertical openings; the custom gapped layout was honored rather than silently converted into a full-width census. Missing severity explicitly remains unavailable; stored severity census and coated/exposed damage directions match the exact independent grids.
- Actual CLI wafer output in both field-enabled trials contains the correct number of projected columns. Independent aggregation of their L/N/R counts equals displayed totals and source equals sink plus retained; projection survives exact save/reopen. Non-field severity trial explicitly reports field off.
- Every case rejects report before freeze without creating a file; overlapping windows reject and preserve byte-identical full session and CSV. Reopened reports byte-identical. Changing to full-width layout preserves the underlying virtual model/ledger; independent full-width metrics then match. All actual tests are user-facing native console operations and independent file inspection, not Windows window interaction or a physical equipment claim.
- The new process-level reference layout catalog is not yet bound to a native selection control; CLI entered the corresponding coordinates explicitly. No claim of preset UI qualification. Engine lane should wire the optional suggestions without overwriting custom windows, and then verify their selection/reopen in the normal UI. Existing exact GUI/CLI shared serializer receipt predates this optional layout layer and is not rerun.

Reproduce from root with a native GCC C++20 console and Python 3 (no external Python libraries):

```sh
g++ -std=c++20 -O2 -I plasma plasma/app/console.cpp plasma/model/lab.cpp plasma/processes/*.cpp plasma/examples/*.cpp -o /tmp/sift-plasma-console
python3 plasma/qa/workflow_cli_qa.py /tmp/sift-plasma-console
```

A CMake configure attempt was unavailable (CMake executable absent); direct source-built native console succeeded. No full unrelated fixture rerun, no Windows/GPU/CUA claim. Suggest optional CI registration by engine owner only where Python 3 is already available, passing the built console path; no extra toolchain dependency required for existing app users.

### 2026-12-31 06:34 — independent stage-card provenance QA (Cloud CPU)

Exact draft #1 verified `5c2e3ab2875afc2f67c8ed1548bbd2976b0b730c`. New isolated native witness `plasma/qa/workflow_card_provenance_qa.cpp`, no app/model/process changes. The preceding process workspace has the same four scoped changed files as the published stage-card checkpoint (header blob `5090221dfc25b04d89c936d07b837c9a8d0684be`, app Session blob `253b7bfb0b49e23be25394b872dac2903772211c`, Lab header published blob `ee995786b6e2bf7036c7b15858720710c73f39af` (working checkout CRLF bytes `a14cc2c5786b711d22f18762c82c7ecc8be61c5f`, no source diff), Windows app `5066a85aed24ae2d475625803325a8b3e23cc487`). Actual canonical native simulation executed; all quantities are fictional unitless game-state observations.

**39 checks PASS, including three exact save/reopen round trips.** This witness deliberately distinguishes status from evidence, not an assertion that a calibration or real physical process is valid.

- A virtual Mesa's original preparation ran three actual turns with accepted material removal. The selected card initially correctly reports ReviewExisting; changing to the suggested preparation without a single new turn changes the stage to Bookmark. The selected profile differs from the historical profile, while identical tick/cells/ledger prove no new processing. Bookmark retains actual historical data, not the selected label.
- After the bookmark, a different allowed coating ran three actual turns. Switching to the card's coating (before any of its own turns) returns ReviewExisting; its profile differs from historical profile and the total ledger/tick remain identical. Thus a card's stage must not be presented as proof that its chosen modes ran. The same observations survive exact serialization.
- In a matched sealed case with inactive virtual source, one turn creates a history entry but has zero emitted/accepted removal and exactly unchanged cells. Bookmark is still valid: the stage identifies availability of a snapshot, not material-removal success. The checkpoint may proceed to ChooseCoating. Turning the coating source off and stepping leaves stage ObserveCoverage, no emitted film or cell change, again preserved across reopen.

**Engine/UI integration requirement:** display "Current selection / suggested next manual action", keep separate actual history/ledger/checkpoint counts and selected mode. Do not label the card "completed", assert preparation provenance, or silently reinterpret mixed-profile histories. On unknown mixed or interrupted histories use an explicit existing-experiment review message (unless a future typed historical provenance contract truly disambiguates). Keep zero-change controls visible rather than treating a bookmark as successful removal. Existing card API documentation already cautions resumed sessions are not proof they followed a plan; this independent witness verifies why that caution matters. No change to production semantics is proposed here.

Source review of the native layout modal at `windows.cpp:445–456`: cancel changes only the status message and pauses running; it does not invoke `apply` or change measurement windows. Actual ordinary modal interaction/reopen was not run (no foreground requested or taken), so this is a source observation only, not UI qualification.

Reproduce (GCC C++20, no external tooling):

```sh
g++ -std=c++20 -O2 -I plasma plasma/qa/workflow_card_provenance_qa.cpp plasma/model/lab.cpp plasma/processes/*.cpp plasma/examples/*.cpp -o /tmp/sift-card-qa
/tmp/sift-card-qa
```

Next: when the engine binds stage cards in the native UI, ensure selected and historical state stay separate, normal cancel/replace and saved-resume presentation do not misstate actual results. QA owns this witness and journal only. Do not rerun the existing 326-check process witness merely to duplicate it.


### 2026-12-31 07:34 - black-box advisory card and actual-history QA (Cloud CPU)

Exact draft #1 `ff88b6d74034903cb7e8cc0a91cc0d16134e8375`, tree `11ca9c0386eb7380c966be61637293c5cf2941e3`; isolated clone checked out from the remote. New QA-only `plasma/qa/experiment_card_cli_qa.py`; canonical model, app, process and CMake files untouched. All numbers are fictional dimensionless educational simulator observations, not physical operating parameters. Native GCC C++20 console compiled from that exact head. **50 independent black-box checks PASS.**

- Actual CLI card list/valid alternative plan/invalid selection/clear: exact saved bytes identical across all four states, including edited regional windows. Invalid choice explicitly rejects and preserves the valid prior view plan.
- A real mixed-history virtual trial records four removal and three film turns, with both profile-variation indicators correctly reported. Accepted removal 51 and film 203 cells; the selected alternative card modes are not reported as actual history. The frozen step-four checkpoint is independently identified. No material or settings changed on card inspection.
- Reopen restores the exact saved bytes, and clears the ephemeral plan. Two independent branches resume the exact checkpoint under different advisory choices: next native state and regional CSV are byte-identical, with four removal and four film turns, and no provenance conflation.
- Sealed zero-source control records one elapsed turn, zero emitted/accepted material and explicitly labels bookmark as not proof of removal. Changing the advisory choice after freezing retains exact saved bytes.

Source review: the real Windows experiment popup pauses running, selects only view-local CardPlan after a nonzero TrackPopupMenu result, and returns immediately on cancel; the shared display is generated by experimentCardText. Native Windows card executable and offscreen evidence previously qualified by engine lane. Ordinary mouse-driven modal cancel/selection and message-box dismissal were **not exercised** this wake: testing the actual window would require foreground interaction on the shared computer; it remains separately outstanding, not asserted equivalent to this console witness.

Reproduce (no external Python dependencies):

```sh
g++ -std=c++20 -O2 -I plasma plasma/app/console.cpp plasma/model/lab.cpp plasma/processes/*.cpp plasma/examples/*.cpp -o /tmp/sift-card-console
python3 plasma/qa/experiment_card_cli_qa.py /tmp/sift-card-console
```

Next independent QA: when the read-only coating-only observation is surfaced in native app/console, verify pending versus committed cycle history and reopened editable regions using actual user-visible entry points, without re-running this completed advisory mixed-history fixture.

### 2026-12-31 08:34 — independent native coating observation CLI QA

Exact draft #1 `045ef09796ff558e78831d0842b719e61f9b8d48`, staged parent tree `6eac9d7d6667083d0eda3310b1717b92973cc73a` independently verified. QA-only new `plasma/qa/coating_observation_cli_qa.py`. Native GCC C++20 console built directly from the matching source. No app/model/process changes, no physical recipe or hardware claims.

**PASS: eight virtual state arms, three explicit inapplicable controls and one malformed-command refusal; 24,577 assertions including per-cell conservation checks.** Independent decoded save histories and grid-face counting use the earlier black-box workflow oracle's file parser and top-connected-empty flood fill, not the production coating readout.

- Fresh, pending, zero-emission, ray-only, cycle-only with changed selection, and mixed states each use custom gapped windows. The actual history counts (ray/cycle/accepted film cells) are 0/0/0, 0/0/0, 0/0/0, 1/0/71, 0/1/130 and 1/1/201 respectively. Actual committed history and current selection remain separate. Pending next phase correctly not credited, even after exact reopen.
- Matched virtual opened/sealed specimens each retain 192 film cells and two completed cycles, yet only opened specimen reports 1/1 substrate face coverage. Independent original-top-connected face census matches every displayed region and film count; gapped windows not silently overwritten, complete byte-identical saves before/after observation and after reopen for all eight cases.
- Etch history, unsupported reference and retained after-etch checkpoint explicitly refuse coverage. Extra command argument refuses. All four refusals preserve exact saved bytes.
- Ordinary Windows modal interaction remains untested (shared foreground not taken). This exercises the actual native console, whose display helper is also bound in Windows, not a Windows interaction claim.

Reproduce from repository root:
```sh
g++ -std=c++20 -O2 -I plasma plasma/app/console.cpp plasma/model/lab.cpp plasma/processes/*.cpp plasma/examples/*.cpp -o /tmp/sift-coating-console
python3 plasma/qa/coating_observation_cli_qa.py /tmp/sift-coating-console
```
Next QA: independently qualify canonical activity chronology when bound into console/app (new process-only chronicle at `045ef09`); verify actual committed versus pending classification and preservation through save/reopen. Do not repeat these eight coating controls absent a change.
### 2026-12-31 09:34 — independent virtual activity chronicle CLI QA (Cloud CPU)

Exact draft #1 `45796fe162d0b0fc27f37edaf859cfc3ea2c786a`, tree `8acecaca8b39b6e0b12ccb3cba50e0645d07fd0c`, freshly isolated remote checkout. New QA-only `plasma/qa/activity_chronicle_cli_qa.py`. Installed GCC C++20 native console compiled from matching source; no app/model/process/CI changes. All trials are fictional dimensionless educational game-state observations. **241 assertions PASS**, independently decoding saved histories and reconciling totals with the native save ledger rather than calling the chronology or view API.

- Bookmark case retains four committed indices in the frozen prefix and seven total entries. The zero-emission evidence family is contiguous across the capture boundary but must be represented as two distinct spans, [2,4) captured and [4,5) following capture. The five total spans paginate as three plus two. Explicit pages, latest and omitted-page views all match independent history and half-open interval totals. Attempting another removal step at the frozen boundary preserves the full exact save. Gapped measurement windows remain untouched.
- Five malformed/out-of-range page commands and repeated checkpoint refusal produce no invented history and byte-identical saves. Independent resumed runs with and without intermediate chronology inspection produce identical bytes, not merely matching totals.
- Four actual staged virtual surface steps: three pending phase states with zero committed history and one atomic tagged completion. Each page and exact saved/reopened state agrees with independent history. Viewing and resuming from the second pending state exactly matches uninterrupted completion. Additional independent virtual grid save versions exercise explicit patterned growth, exchange removal and exchange addition tags in the native console.
- Ordinary Windows modal interaction remains untested; this is actual source-built native console output and read-only state evidence, not manual GUI or hardware qualification. No physical process recipe or hardware calibration claim.

Reproduce from repository root:
```sh
g++ -std=c++20 -O2 -I plasma plasma/app/console.cpp plasma/model/lab.cpp plasma/processes/*.cpp plasma/examples/*.cpp -o /tmp/sift-activity-console
python3 plasma/qa/activity_chronicle_cli_qa.py /tmp/sift-activity-console
```

Next QA: independently qualify the newly implemented saved-experiment endpoint comparison when surfaced to native entry points, especially actual save/reopen, independent unequal-window and pending/read-only controls. Do not repeat the completed chronology or coating witness absent a relevant code change.

### 2026-12-31 10:34 — independent virtual endpoint partition and isolation QA (Cloud CPU)

Exact draft #1 `3dc3d23af7b8fcb01d25efd18cbe1ba1038bdd30`, tree `9a31c8ebbdd47e0a0ee3c78dbdd65d26fe8a0d7d`, clean isolated remote checkout. New QA-only `plasma/qa/endpoint_partition_cli_qa.py` uses a freshly source-built GCC C++20 native console and independent decoding of the actual saved grid and reported counts, not a comparison API as oracle. This is an educational fictional dimensionless grid, not actual process or hardware qualification. **310 assertions passed twice** with deterministic reported counts. No application, model, process, CI or runtime changes.

- Two branches from one earlier immutable native save have different stored region selections and unequal actual committed histories (5 and 6). All five change categories occur in the two grids: neither 5,248, left-only 39, right-only 255, both agree changed 7 and both diverge 19; total 5,568 cells, six nonzero material transitions. Three explicit gapped windows contain 2,842 cells; actual changes in excluded gaps are not credited. Combining the independent reported gap and selected partitions exactly reconstructs the full report, including sparse matrices. Swapping endpoints transposes every region matrix and swaps the left/right-only buckets. Adjacent windows and identity comparator preserve the diagonal and shared-change semantics.
- Actual separate active pending state uses a different reference from both compared branch endpoints. Comparison leaves the active file byte-identical; completing the pending toy transaction after observation exactly matches uninterrupted save/reopen completion. A comparison between the pending and completed endpoints independently confirms the committed counts and badges. Actual input files remain byte-identical throughout.
- Seven refusal arms include an edited reference with identical dimensions, truncated or missing save, reversed, negative or empty region, and too many explicit windows. They emit no comparison report and leave the full active pending save byte-identical. The first independent oracle attempt misread compact one-digit native save rows; correcting the oracle, not application code, resolved it.
- Ordinary Windows interaction and native hardware performance remain unqualified. Do not repeat paired saved-grid, chronicle or coating controls absent relevant changes. Next independent priority is the existing Windows portable evaluator/interface when safely available, or a genuinely distinct integrated endpoint presentation change. Grid topology process diagnostic at the current head remains independent of this QA.

Reproduce from repository root:
```sh
g++ -std=c++20 -O2 -I plasma plasma/app/console.cpp plasma/model/lab.cpp plasma/processes/*.cpp plasma/examples/*.cpp -o /tmp/sift-endpoint-partition-console
python3 plasma/qa/endpoint_partition_cli_qa.py /tmp/sift-endpoint-partition-console
```

### 2026-12-31 14:34 — post-merge numerical/readout scaling and interrupted virtual workflow QA

Exact draft #3 `5cf530beead07746335c8561e13fb039e741214c`, tree `d3ecddc76a86837b63ee2606c94e01a482c03026`. Baseline #1 already merged and its ordinary Windows GUI independently exercised; do **not** repeat that work. New QA-owned `plasma/qa/workflow_cost_qa.cpp` is a standalone native C++20 witness exercising the existing canonical Session, Lab, virtual field projection and three-stage report. No app, engine, process, CI or CMake edits. Do not interpret these arbitrary synthetic drawing grids, default game weights or numbers as real physical processes, operating parameters, calibration or equipment performance.

Four scaled software grids (not new shipped specimen fixtures) were loaded through the native legacy-model import. Each used the same virtual seed and model-default weights, an aligned stored-severity plane, a patterned mask and editable complete three-window layout. The disk resolution also varies; counts below distinguish the section from disk sites. Check actual emitted/removed/deposited state, partition totals against a separate direct cell census, retained substrate severity, protected mask, projected field conservation, normal frozen removal refusal, impossible overlap refusal, independent save/reopen after half the coating turns, and matched dark-field no-change controls. **9,100 assertions passed twice**, identical non-timing state metrics across both runs. Exact resumed and final serialized bytes, including the midpoint and final snapshots, were preserved. There is no unified authored phase controller yet: this qualifies the current native sequence and prepares a reference for the engine lane's H/I state machine, not a future feature.

Sample first run, cloud CPU, GCC 14.2.0 O2. Milliseconds, medians per operation (24 actual simulation steps pooled across removal/film, then 21 warmed repetitions of each read-only operation on unchanged final state); not a frame-time budget and not a performance gate:

| Virtual drawing grid | Cells | Disk sites | Actual removed/film | Save bytes | Step | Diagnostics | Balance | Workflow report | Field rebuild/project | Save | Load |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 64×48 | 3,072 | 49 | 282/744 | 40,956 | 0.0089 | 0.0239 | 0.0116 | 0.0707 | 0.0021 | 0.4190 | 0.4220 |
| 128×96 | 12,288 | 197 | 266/865 | 151,936 | 0.0115 | 0.0854 | 0.0401 | 0.2719 | 0.0065 | 1.2962 | 1.3040 |
| 256×192 | 49,152 | 797 | 262/856 | 595,077 | 0.0171 | 0.3668 | 0.1513 | 1.1164 | 0.0291 | 5.9816 | 5.5413 |
| 512×384 | 196,608 | 3,209 | 252/873 | 2,366,085 | 0.0286 | 1.4645 | 0.6280 | 4.5117 | 0.1100 | 23.9277 | 22.1729 |

Largest-grid readout cost (diagnostics/balance/workflow) remained 1.4771/0.6607/4.8327 ms median on the second run; second step median 0.0278 ms. Largest first-run p95 values: step 0.0793, diagnostics 2.4597, balance 0.9068, report 5.3612, field 0.1941, save 27.6736 and load 25.3866 ms. These are independent operation timings, not additive percentiles. Host contention affects timing, no fixed-speed claim. The witness emits median/p95 for all four sizes and validates its own unchanged final state.

**Useful H/I engineering direction:** at constant illustrative packet-work policy the readback loops scale close to linear in cell count while model step grows more slowly, so an expansive workflow UI may spend more time *deriving* views than taking the next toy simulation step. Existing Windows render invokes diagnostics, balance and (with a captured endpoint) workflow on paint. Cache per appropriate state identity rather than recomputing identical reports on cursor/orbit/idle repaint. Separate Lab state/revision, after-etch identity, measurement window list, current field and relevant view-selection context; a region edit can alter reporting without changing Lab revision, and a replacement/reopen/reset must not borrow prior cache. Field rebuild is already separate from the packet step. Measure actual raster/GDI separately in a later host-appropriate changed UI qualification; we did not exercise any Windows foreground or GPU in this wake. No source optimization proposed or applied on another lane's files; use this witness before/after any chosen cache and extend it to the upcoming phase state, persistent stage transitions and cancel/refusal.

Reproduction (no external dependencies):
```sh
g++ -std=c++20 -O2 -I plasma plasma/qa/workflow_cost_qa.cpp plasma/model/lab.cpp plasma/processes/*.cpp plasma/examples/*.cpp -o /tmp/sift-workflow-cost-qa
/tmp/sift-workflow-cost-qa
```
