# SIFTWORKS plasma processes — WIP journal

## 2026-12-30 20:04 UTC — Stage B process and specimen foundation

Base: draft #1 `24ada1c70bd831ebcac13a248c3c2e5ad103a87f`. Exact unmodified shared model Git blobs: `lab.hpp` `8a097e84b3ae31e0acfd0bec4b6a287a9cd4038e`, `lab.cpp` `7a006aa42ed10675b86beb8bec40813312a55cbc`. This lane added `plasma/processes`, `plasma/examples`, and this journal only. No duplicate transport engine, old factory, user interface, snapshot schema, shared CMake or unrelated project changes. This is a **qualitative virtual numerical laboratory**, not equipment operation, process recipe, real process dimensions, calibrated material yields, or claim of equivalence to a particular Oxford machine.

### Meaningful mode distinction

Public sources accessed 30 December 2026:
- [Oxford Instruments ICP-RIE](https://plasma.oxinst.com/technologies/icp-rie), description of Cobra inductive source and independent substrate-bias generator. Modeled as independent virtual packet supply and angular/acceptance proxies.
- [Oxford Instruments RIE](https://plasma.oxinst.com/technologies/rie), overview and Plasma RIE-PE section. One capacitive discharge couples ion supply and energy; the selectable electrode configuration changes directionality. Represent two configurations on one conceptual chamber family, not unrelated chemistries or a vendor recipe.
- [NIST Oxford PlasmaPro 100 III-V tool](https://www.nist.gov/laboratories/tools-instruments/nanofab-tool-oxford-plasmapro-100-inductively-coupled-plasma-icp-iii), public material application context. Informative for representative compound-device etch studies, not calibrated constants. Oxinst RIE application list explicitly includes III-V GaN etch as well.

`EtchTool` declares conceptual source topology and drive semantics. `schematic(mode)` returns labeled original 100×100 diagram boxes for source, electrode, sample, sink and observation plane. Only semantic drive roles are represented; there are no measured fields, hardware dimensions, actual gas/pressure controls, or chamber plasma solver. The drawing can show ICP upper inductive source and separate wafer bias, RIE driven wafer support, and PE upper driven plate with passive wafer support. Its source rate/angle display can show derived profile values only—not an actual charged species census.

`planEtch(mode,EtchKnobs)` gives actual `Controls` plus `SourceProfile`, using the existing Lab's canonical sequential geometry update. The independent ICP source knob changes packet supply alone; its bias knob changes direct-ray mixture, angular width and illustrative aggregate material acceptance. The RIE single drive couples supply and directional/energy proxy; PE selects upper excitation and predominantly broad transport, no independent wafer-bias knob. The same dispersion proxy increases angular spreading. Capacitive modes **reject** an independent bias instead of accepting a fictitious setting. Zero supply means zero packets. All coefficients are deliberately dimensionless numerical demonstration choices shared across configurations where possible, not manufacturer data. The current engine uses one aggregate per-material acceptance for both direct and broad rays, does not solve reactive-neutral diffusion, plasma fields or physical chemistry, and its downward ray angle is bounded. Broader PE in this model is not independently validated isotropic plasma etch. The stock and geometry dynamics are real effects of the numerical model.

`stepEtch(lab,mode,knobs)` applies those controls/profile and updates the **same** Lab instance. It does not reset specimen, initial seed, remaining source budget or history. Film stock untouched. Named mode/user knob routing belongs to the app; v1 Lab snapshots retain effective controls and explicit per-step profiles but not a distinct named UI mode. The existing model remains unchanged.

### Layered compound specimen and geometry-derived diagnostics

`examples::layeredMesa()` constructs an original 96×58 numerical-cell masked specimen: distinct AlGaN surface stratum and GaN bulk, two openings of different widths and a one-cell protected mask. The optional sealed variant closes both openings. Geometry units are grid cells only; the relatively thick illustrative barrier is exaggerated for visibility and not a real HEMT design or layer thickness. `measureMesa(fixture,current)` reports actual material counts, per-material removed cells, mask change, actual removals beneath initially masked columns, and each opening's contiguous recession depth sum / deepest recession / barrier breakthrough column count / largest contiguous removed span by discrete depth. The two feature regions split at the midpoint between openings to avoid double counting. Row spans are explicit discrete widths, not inferred sidewall angle. Measurement rejects material additions; do not apply it to deposited-film samples without extending the metric.

CPU witness: `plasma/processes/tests/stage_b_witness.cpp`; Linux GCC 14.2 C++20 `-O2 -Wall -Wextra -Wpedantic -Werror`. No GPU or Windows run in this process lane. Exact observed results for one reproducible seed `20261230`, same intact fixture, finite 3,240 emitted numerical packets:

| Numerical process example | Total removed | Under initially masked columns | AlGaN removed / remaining | GaN removed | deepest opening (cells) |
|---|---:|---:|---:|---:|---:|
| ICP direct, narrow | 885 | 0 | 240 / 336 | 645 | 36 |
| ICP broad, low bias | 201 | 9 | 193 / 383 | 8 | 9 |
| Coupled RIE | 500 | 20 | 251 / 325 | 249 | 17 |
| PE configuration | 284 | 11 | 224 / 352 | 60 | 12 |

All paired rows conserve both layer inventories, mask cells unchanged, each emitted packet accounted for as accepted, escaped, blocked or rejected, film inventory preserved. Actual PPM captures and nearest-neighbour contact sheet visually inspected; direct column paths, rounded/coarse broad openings and actual layer breakthrough differences are visible, not drawn outcomes.

Confounds and controls:
- ICP source-only profile remains identical when drive varies while actual emission changes; bias-only change at fixed dispersion and emitted stock demonstrably changes the section. At fixed emission, RIE and PE end differently, and PE's directly exposed contiguous depth sum is smaller across this fixture and three independent seeds. Rate and shape are not conflated.
- To separate angular effects from aggregate yield, an additional matched control assigns identical surface acceptance to both profiles: 260 versus 284 removed, 6 versus 11 under mask, distinct actual geometry, same emission. These are illustrative outcomes, not physical ion-energy comparisons.
- At **equal accepted removal** (240 actual changed cells, one-packet sequential diagnostic endpoint to avoid overshoot, not a production preset), RIE requires 2,061 emitted packets and PE 2,889; under-mask counts 5 and 6. Other seeds give RIE/PE 6/7, 10/4, 5/10. An earlier thicker mask produced mixed ordering too. Thus no claim of universally greater lateral removal in PE at equal depth/material removal. This model needs broader access/surface physics before strong isotropy claims.
- Changing only the illustrative AlGaN acceptance to equal GaN's at 756 emitted packets changes actual residual barrier 429 -> 363 cells; GaN removed 1 -> 62. The layer identities and material accounting both matter; this is not a real material selectivity ratio.
- Sealed and source-off controls for all three modes preserve the exact starting specimen; sealed source packets either intercept or escape, source-off consumes none. Invalid configuration is rejected. Exact same-seed replay; save/reopen after ten ICP steps then twenty PE steps gives byte-identical continued state, RNG, actual profile history and ledger to uninterrupted run. Reset returns to the exact reference and initial inventories.
- 141 checks pass. GCC ASan/UBSan run uses the same fixture and results (leak detection disabled owing to restricted host ptrace). No process calibration or complete interactive tool mode is yet claimed.

### Integration and reproduction

Standalone from repository root (actual Linux witness command):

```sh
g++ -O2 -std=c++20 -Wall -Wextra -Wpedantic -Werror     plasma/model/lab.cpp plasma/processes/etch_modes.cpp     plasma/examples/mesa_fixture.cpp plasma/processes/tests/stage_b_witness.cpp     -o stage-b-witness
./stage-b-witness --out proof-stage-b
```

Without `--out`, checks only; with it, writes real section PPMs and CSV depth spans to the specified directory. No image data, binaries or local raw logs committed.

`plasma/processes/CMakeLists.txt` supplies separate CPU target `siftworks-plasma-processes` linked to the existing model and `siftworks-plasma-stage-b-check` CTest target. It can configure independently with `cmake -S plasma/processes -B build-process`; the included model target is only defined if absent. CMake unavailable on this cloud host; the actual compilation/test above uses GCC. Engine lane can add one `add_subdirectory(processes)` to `plasma/CMakeLists.txt` after `siftworks-plasma-model` is defined, then link relevant app target to `siftworks-plasma-processes`. Keep the existing Stage A lab and ordinary deposition path; use a distinct mode selector for the three etch configurations; display source drive and dispersion on each, independent bias only for ICP, and label the effective wafer-bias proxy for RIE (derived, noneditable) and PE (none). Draw the associated active semantic drive roles from `schematic`, label diagram as illustrative. User explicitly selects fresh sample when desired; mode choice itself does not replace sample. On each actual action call `stepEtch` rather than generic `Lab::step()` to ensure UI selection changes geometry. Measure actual current specimen with `measureMesa` while the intact original fixture still applies and no deposition has occurred; show model's general diagnostics otherwise. UI should either save named mode + knobs in a versioned envelope or explicitly ask for settings when reopening legacy v1, never pretend inferred mode identity. Independent QA should qualify mode buttons, fresh sample and same-sample switching on normal native UI.

**What remains before Stage B exit:** integrated native mode selector and schematic, instrument accessibility, independent native/normal-window qualification, selectable custom specimen and real chamber/flux observation model; no separate chamber dynamics or mask erosion yet, ideal protected mask only. Engine integration and qualification lanes own those respective changes. Next Process Laboratory milestone is Stage C PPDE: requires explicit per-cell/column damage depth state and local acceptance hook in shared engine and snapshot schema, not an extra color, globally changing yield or surface-reset shortcut. Coordinate with engine; preserve exact geometry and saved damage bins. A matched equal-removal control should measure buried damage actually retained rather than imply polishing from brightness. No actual production recipes.

## 2026-12-30 22:04 UTC — Stage D canonical cyclic silicon trench experiment

Base: draft #1 `55e91c49551477fdcbda144ad7f028b7d3cb920b` (Stage C integrated). Shared model blobs are unchanged: `lab.hpp` `83f2f8cbea9bfc53de3f68199baf23dcc66cd7bd`, `lab.cpp` `9835339fe592a3063700f7f369daf2bd006e1faf`. Process lane owns the two new process sources, two fixture sources, new process witness, one addition to its own CMakeLists, and this journal. No concurrent engine, model schema, app, prior process, qualification, or roadmap changes.

**Source grounding, not real recipes:** [Oxford Instruments DRIE](https://plasma.oxinst.com/technologies/drie) describes two conceptual mechanisms on the Estrelas family: repeating removal and sidewall protection for cyclic deep silicon etch; continuous inhibition of sidewall attack for smoother profiles. [Oxford Instruments process overview article, 2015, p. 7](https://plasma.oxinst.com/assets/uploads/documents/3182_PT_Process_News_Mar2015_Low_res_Spreads.pdf#page=7) distinguishes depositing a protective layer, directional removal of the protection from the exposed front, and substrate removal; repeated cycles can produce characteristic lateral undulations. These are qualitative concepts only, not manufacturer parameters, dimensions or a model of any specific actual tool. All controls, ticks, cells, budgets and acceptance are arbitrary normalized numerical demonstration units. No chemistry, gas, pressure, RF, temperature, real equipment interface, calibrated rate, or device-fabrication instruction is supplied.

### Actual shared-engine geometry

`examples::siliconTrenches()` provides an original 84×70-cell abstract silicon section, planar at row 13, ideal one-cell mask and two unequal openings (10 and 20 grid columns). Optional sealed mask control. It contains no precut trench/scallop and does not reset other samples. `measureTrenches` reads actual current material. Counts silicon removed, mask change, retained Film, Film cells at or below the original surface adjoining silicon horizontally (sidewall proxy), Film cells adjoining silicon below (floor proxy), and per-feature removed area, deepest removed cell, under-original-mask removal, largest contiguous **removed-Si** span at each depth, maximum span, and width slope sign reversals. Sidewall/floor categories can overlap at a corner; these are grid geometry diagnostics, not measured thickness, physical aspect ratio, sidewall angle, or resolved atomistic roughness.

`deepEtchPlan` and `stepDeepEtch` use the existing canonical `Lab`, `Section`, `Controls`, `SourceProfile`, `Delta` and ledger; no separate transport engine, fabricated result, hidden geometry, or repaint. Explicit process phases:
- Coat uses the existing finite film stock and deposits genuine `Material::Film` cells in accessible ray paths.
- Clear uses the existing etch stock, directionally removes Film only, and leaves existing Si and the ideal mask untouched.
- Remove changes Si via an existing mixed direct/broad ray proxy, but cannot etch retained Film. New local silicon surfaces can be exposed while other parts remain physically protected by the coating cells.

The control exposes the same Si-removal law without coating or clearing. The separately labeled smooth reference uses an ideal vertical-ray benchmark with no coating; it is **not** a continuous cryogenic chemistry or passivation model. UI must not label this comparator as actual cryogenic DRIE. The current ray transport reaches only the first intersection from above; actual film deposition may also occur on mask-facing surfaces. Deep access and conformality are limited by the present transport. A Film cell is an intentionally coarse occupancy surrogate, not a physical layer thickness or true face-resolved adsorbate.

`DeepEtchStyle`, `DeepEtchPhase`, normalized `DeepEtchKnobs` and `DeepEtchCursor` form a small standalone phase contract. A valid cursor tracks phase ticks and completed cycles. Each nonzero emission advances the phase; zero activity or exhausted relevant reservoir freezes the process cursor and material (the canonical Lab can still record a zero-emission tick). A phase is not changed by reseeding or sample replacement. The companion versioned cursor record can be saved alongside the actual canonical Lab snapshot. Loading malformed records is transactional. Reset of canonical Lab and resetting the cursor explicitly restores the reference. Phase controls refer to abstract simulation ticks only; not timings or settings for equipment.

### Windows CPU proof and controls

On DevRig (MSVC 19.44, x64 Release, CMake Visual Studio 17 2022, no GPU, no foreground interaction), four virtual cycles produced genuine film additions, film-only removals, and progressively deepening Si openings. On seed 20261230 the first cycle removed 255 Si cells; cumulative after cycles 2–4: 511, 752, 966. At the third coating-to-clear boundary, side-adjacent Film was 30 cells and floor-adjacent 17; after clear, 13 and 2 remained. At the fourth clear boundary, 20 side-adjacent cells and 9 floor-adjacent cells remained out of 30 and 17 before clearing. These are actual contact-neighbor counts; the retained material blocks the later silicon-only phase.

The table compares separate copies of the same intact section at the **exact same accepted number of Si changes**, using one-packet sequential diagnostic steps for the unprotected and ideal-ray references to avoid endpoint overshoot. It does not match energy, time, dose, film stock or physical rates.

| Seed | Si cells removed in every arm | Cyclic under-mask changes | Unprotected under-mask changes | Ideal vertical-ray under-mask changes | Cyclic retained Film (side-adjacent) |
|---|---:|---:|---:|---:|---:|
| 20261230 | 966 | 90 | 119 | 0 | 27 (15) |
| 42 | 847 | 81 | 97 | 0 | 25 (15) |
| 314 | 905 | 81 | 96 | 0 | 22 (15) |

For the first seed actual depth by narrow/wide feature is 30/38 for cyclic, 36/33 for same Si-removal control, and 45/43 for ideal vertical reference. Maximum contiguous removed spans are 14/23, 16/24, 10/20 respectively. Width reversal counts are 13/9, 5/12, 0/0. All three synthetic seeds show less lateral under-mask removal with the retained coating, but this isn't universal anisotropy or scallop-period evidence. Since coating itself consumes inventory and clearing takes etch packets, total emitted etch/film counts are reported independently.

Final native CTest run: 8/8 passed, including the 7 preceding native tests unchanged and Stage D with 951 explicit checks. This was a clean isolated source build; no GPU and no foreground interaction. Captured actual PPM sections at start, each phase boundary, and all three matched endpoints; nearest-neighbor contact sheet inspected on the CPU. Orange coating appears in open trenches as actual material, clears mostly from exposed front and survives in patches on sidewalls. Rough widths evolve with the numerical cycle; ideal vertical ray comparator has markedly straighter edges. **The irregular pixel widths are at best a coarse scallop proxy, not a regular resolved Bosch scallop profile.** The coating control is visibly and numerically distinct; proof of true periodic sidewall scallops and a real continuous sidewall-inhibition law remain open. Sealed Si never changes; off and exhausted-reservoir cursor freezes, phase-by-phase inventory and mask accounting, interrupted save/resume in coat, clear and remove, reset and invalid-state rejection are tested in the actual canonical state.

Reproduction:
```powershell
cmake -S plasma -B build-stage-d -G "Visual Studio 17 2022" -A x64
cmake --build build-stage-d --config Release --target siftworks-plasma-stage-d-check
ctest --test-dir build-stage-d -C Release -R siftworks-plasma-stage-d --output-on-failure
& build-stage-d/processes/Release/siftworks-plasma-stage-d-check.exe --out proof-stage-d
```
Without `--out` this witness runs checks only. Images and CSV are derived from current section and not part of the committed source.

### Integration handoff and remaining Stage D

Engine can link the new target as part of the existing `siftworks-plasma-processes` library (process lane CMake already does), provide explicit select-fresh Si specimen, style selection, phase timeline, retained material visualization and per-feature readout. Route an actual simulation Step through `stepDeepEtch` with its persistent cursor; do not reset the specimen when switching a mode, and keep versioned cursor state in app-owned session envelope with existing Lab. Switching to an unrelated process pauses cyclic phase progression rather than destructively resetting the sample; explicitly restarting the abstract cycle is a separate action. Only count cycle completion after an actual emitted phase event. Distinguish arbitrary normalized model activity from any equipment control.

For the next engine-owned refinement, do **not** overload the damage plane or rewrite the shared transport: represent passivation as a separate finite reversible interface coverage/phase state on the solid's exposed faces, and distinguish directional clearing from broad removal at the actual contact. A separate material/source budget and versioned save/restore is necessary, preserving accumulated general Film and Phase C damage independently. That richer state is needed for more continuous sidewall protection, clearer cycle-correlated scallops and an honest smooth-wall alternative. Integrate the current viable coarse mode first if useful; do not claim feature parity on the remaining engine-owned UI, machine cutaway, temperature proxy or physical model. No actual equipment connection or real recipes.


## 2026-12-30 23:04 UTC — Stage E continuous coating and bounded surface-cycle reference

Base: draft #1 `aa83409759eac7bb73372bee7c385e6f8a1b89b7`, after actual Stage D app/session integration. Shared canonical model `lab.hpp` blob `c04ede5ab86decd10ccfa784a270e29c77b6280f`, `lab.cpp` `802eb93a633c71542574d099ef69ed6a28180248`, root plasma CMake `d195136f0fb26c05b8cc074231e90f9e2d48171b`, previous cyclic etch source `d973b333b983fca7c9c895bd31035cedba1f4bc1` all byte-matched to hosted base before changes. Process lane changed only its own CMake, new deposition process and example sources, Stage E witness, and this journal. No core model, app, prior process or canonical roadmap modifications.

### Qualitative grounding and actual continuous film geometry

Conceptual public references (accessed 30 December 2026): [Oxford Instruments PECVD](https://plasma.oxinst.com/technologies/pecvd), for parallel-plate/showerhead plasma; [ICPCVD](https://plasma.oxinst.com/technologies/icpcvd), for an inductive remote source; [ALD](https://plasma.oxinst.com/technologies/atomic-layer-deposition), for sequential, self-limiting surface reactions. These are conceptual topology and surface mechanisms, not calibrated settings, rates or predictions of specific Oxford machines. All model controls, material cells and inventories are dimensionless. No real recipes, equipment control or hardware linkage.

`continuousDepositionPlan` exposes ParallelPlate and InductiveRemote source boundary assumptions with identical numerical packet emission, identical aggregate sticking acceptance, same abstract Film identity and different angular mixture. `stepContinuousDeposition` invokes existing canonical `Lab::step(profile)` on the same instance. It produces actual Film occupancy and uses the canonical finite film ledger, does not reset or change etch stock, and can switch back to ordinary canonical etch after coating. No new engine. `examples::coatingTopography()` is an original 72 × 48 cell GaN topography with two contrasting grooves and a fully enclosed void. FilmRegions are broad geometry bins (upper free volume, groove-mid regions called wall, bottom two rows called floor, enclosed void): **not** measured physical step coverage or atomic film thickness. Substrate changes are rejected by this fixture's metric.

DevRig native CPU MSVC 19.44 x64 Release, same specimen, 1,920 emitted virtual packets per arm. A separate equal accepted endpoint uses one-packet sequential diagnostic stepping at the exact same 400 actual Film cells. Distinct geometry still appears without conflating rate:

| Seed | Film at equal emission, parallel / remote | Equal-400 groove-mid region | Equal-400 bottom region | Equal-400 emitted |
|---|---:|---:|---:|---:|
| 20261230 | 928 / 737 | 87 / 73 | 53 / 31 | 525 / 529 |
| 42 | 905 / 750 | 70 / 73 | 45 / 37 | 495 / 547 |
| 314 | 931 / 732 | 89 / 67 | 47 / 45 | 502 / 532 |

No claim of universal physical mode ordering: wider angular rays in this downward-first-intersection model are more likely to escape, while geometry filling may create branching roughness. The equal accepted controls do not match time, energy, material density or physical deposition rate. Closed void receives zero in every arm. Same-sample mode switches after actual save/reload reproduce exact canonical continued geometry/ledger. Source-off leaves state unchanged. Existing Film-only etch removes real previously deposited cells in every equal-accepted test without altering GaN, proving a shared model material rather than rendered color.

### Bounded self-limiting surface-cycle planner: independent process contract, not integrated native ALD

The existing global random-ray `SourceProfile` has no per-site saturation or half-reaction state. A global packet limit alone would not enforce self-limiting growth; it could still repeatedly fill cells at accessible upper surfaces in a single exposure. Rather than change engine-owned files or pretend continuous deposition is ALD, `SurfaceCycle` is a process-local pure **staging planner** over frozen canonical `Section` and `Material::Film`. This reference does not replace or mutate the canonical Lab, history or ledger. A staged materialized section is an independent witness to the local state transition; eventual app admission remains an engine task.

The planner flood-fills four-neighbor empty space connected to the top boundary and identifies unique candidate empty locations adjoining a solid. It ranks these sites by numerical access path length and cell index. Closed cavities remain excluded. Each frozen cycle has separate finite A/B packet stocks, and explicit `DoseA → PurgeA → DoseB → PurgeB → Complete` boundaries. A dose may saturate at zero new sites while surplus is accounted as unused; first exposure activates at most one candidate per site and does **not** add film. The second exposure converts at most the already activated, independently reachable site count, with its own finite stock. Wrong phase calls reject; incomplete cycle cannot materialize. A completed positive cycle is claimed only when some cells actually converted, not mere phase progression. Proposals materialize only on the exact matching frozen input geometry including damage/specimen identity. A stale/mutated input cannot reapply a previous productive batch. New sites in a later layer must be derived from the newly materialized section. This is a four-neighbor, one-cell-thick geometric coating surrogate; it has no atomistic site coverage, reaction chemistry, physical transport field or quantitative conformality claim. Deterministic near-first access is merely a bounded pedagogical proxy for limited accessibility.

Native Stage E witness (CPU) proves:
- Saturated accessible surface cycle: 130 unique cells (44 upper, 54 groove-mid, 32 bottom, 0 closed void), every proposed cell previously Empty. Splitting exposures or vastly overdosing both half-reactions produces the exact same section. Unused dose is explicitly accounted.
- Limiting either abstract half-reaction's reachable path to 18 cells yields identical 72 Film cells (44 upper, 28 groove-mid, **0 bottom**), showing either half-reaction can limit deep coverage. A second complete cycle over the newly staged geometry increases total to 256 (92 upper, 108 groove-mid, 56 bottom, 0 enclosed).
- Missing A, missing B, no solid, or a sealed top yields no film and no productive cycle. Five available A packets or seven B packets cap actual converted cells accordingly; no invented material. Incomplete or mismatched materialization, out-of-phase exposure, and repeated dose after completion are rejected. Both dose inventories balance exactly.

Native verification: **434 Stage E explicit checks pass, 11/11 total native CTests pass** (previous ten unchanged). CPU-only, no GPU, no foreground, no new GUI mode. Actual PPM section contact sheet visually inspected: continuous model produces irregular orange filled upper and groove volume, the staged saturated shell visibly traces both groove walls/floor while the limited-access control coats only near upper surfaces, and the closed void remains dark. The second staged shell thickens actual occupancy. No captures/binaries/private raw logs enter Git.

Reproduction from root:
```powershell
cmake -S plasma -B build-stage-e -G "Visual Studio 17 2022" -A x64
cmake --build build-stage-e --config Release --target siftworks-plasma-stage-e-check
ctest --test-dir build-stage-e -C Release -R siftworks-plasma-stage-e --output-on-failure
& build-stage-e/processes/Release/siftworks-plasma-stage-e-check.exe proof-stage-e
```

### Engine integration handoff and next dependency

Add explicit selectable continuous deposition modes using `stepContinuousDeposition`. The source diagrams, UI knobs, native app/session modes, and save format belong to Engine, not this lane. Preserve existing Stage D and general Film/etch behavior. For an actual common-engine surface-cycle mode, expose an **atomic, bounded material-transition transaction** for a frozen Section identity + unique proposed Film cells + finite per-reactant accepted inventories and phase history. Validate expected current geometry, no duplicate or nonempty locations, local accessible-neighbor rule, consistent pre-captured phase/cycle identity, and all inventory work before committing. Do not manufacture a Lab by replacing reference or silently repainting cells. Canonical history/snapshot and replay must bind the pending phase, frozen surface candidates and finite A/B inventory to the matching world. Engine needs an explicit schema/ledger change for separate surface activation and conversion budgets; the existing single Film ledger alone cannot represent both. Preserve damaged substrate and prior Film; no `Lab::step` calls assumed to emulate the staged planner. The present process class has no persisted cursor, and its staged section may not enter live app/export until canonical commit and exact phase resume are validated. Independent QA should probe repeated half-reaction saturation, depleted stock, wrong map/phase, closed void and two unchanged previous modes at the integrated native entry; test actual material and budget, not only a timer.

Stage E remains partial: native canonical continuous modes proven as process calls; bounded qualitative surface reference proven independently; actual native UI and common-model ALD transactional mutation and phase snapshot not yet implemented, no separate thermal/remote-plasma claim or subcell thickness. Coordinate the next Engine-owned interface and then build further process-specific comparisons only when the admitted contract can support them. Preserve explicit educational/non-calibrated boundary.

## 31 December 2026 00:04 — Stage F patterned growth numerical checkpoint

Base: `c1cbf37faa0dab92065b99e411921c49ab9b57c3` (all 37 original plasma source blobs matched before work). Engine has now integrated Stage E continuous and atomic cyclic deposition. Stage F stays in the process lane; no canonical engine/session/UI modifications.

Motivation: [Oxford NanoCVD (O11)](https://plasma.oxinst.com/technologies/nano-cvd), as recorded in SIFTWORKS-PLASMA-RESEARCH, names ZnO among one-dimensional material examples. This is an independently invented educational 2-D lattice game rule, not a process recipe, calibrated rate, material law, operating window, or equipment control. Native grid and packet quantities are abstract model units. Existing common material enum uses Film as an explicit stand-in for the illustrative ZnO; the engine's UI must not call this elemental or chemical composition.

- `processes/nanogrowth.{hpp,cpp}`: isolated mutable Section with finite packet stock, separate anchored seed points and newly grown owner-index plane. Round-robin source distributes attempts to sites; no seeds means no patterned film. Recompute four-connected top access before each attempt so closed voids, roofs and already filled cells cannot silently receive material. Axial mode extends a contiguous column from each seed. Fanned mode diverts 2/3 successful placements toward bounded attached side branches, falling back to axial when access is unavailable. No suspended islands, substrate repaint, background arbitrary fill or density/temperature inference.
- `examples/nanogrowth_fixture.{hpp,cpp}`: editable 64x40 illustrative patterned growth example on GaN, four exposed seeded patches, unseeded spaces and a seed inside a sealed cavity as a negative. Existing shared material identities and damage state remain unchanged. Geometry, not timers, yields measured per-site count/height/width.
- `processes/tests/stage_f_witness.cpp`: 34 explicit native assertions, independent connectivity flood check, matched emitted and deposited counts, unseeded/capped/sealed/zero/limited/depleted stock controls, malformed/duplicate control, and deterministic split/copy continuation.

**DevRig MSVC 19.44.35228, Release CPU CTest**: 1/1 focused Stage F passed (native executable ~0.28 s). Four exposed sites each deposited 24 cells with the same 120 packet input: total 96 Film cells, 24 unused packets from the sealed seed. Axial grew height 24, width 1; fanned height 8, width 3, at identical occupied volume; each owned film region remained connected to its anchoring seed. The fifth, enclosed seed has no top-access path; occupancy zero. Unseeded control emitted 30, deposited zero, all 30 unused. Limited 7 stock emitted 7, deposited 6, one unused; cap permits one axial cell then blocks eleven further packets. Split advance 13+107 via a copied state reproduces exact ownership/section/ledger from 120 at once. Current class is a CPU reference, not a saved canonical session or on-screen native mode.

Reproduce:
```powershell
cmake -S plasma -B build-stage-f -G "Visual Studio 17 2022" -A x64
cmake --build build-stage-f --config Release --target siftworks-plasma-stage-f-check
ctest --test-dir build-stage-f -C Release -R siftworks-plasma-stage-f --output-on-failure
```

Engine handoff: integrate a canonical **patterned-growth transaction** rather than routing this through generic deposition or the ALD A/B ledger. Persist/edit the seed list and aligned ownership plane, explicit site order/cursor, shape policy, bounded source stock and actual accepted/unused history. Validate both frozen session identity and geometry; no overwriting newly changed or sealed cells, no reset/duplicate stock, preserve existing substrate and damage. The existing CPU reference can be advanced on an isolated matching specimen to obtain exact incremental newly owned Film locations and metrics; it has value-copy continuation but no session save/import contract. Engine should supply explicit synchronized transaction/snapshot format and real user controls, probe stop/resume and stage change, show actual section and per-seed height/width and unseeded/blocked contrasts. A future uniform background-deposition control can use the already-available Stage E film mode on a separate matching fixture, clearly differentiated. No UI/beam/real chemistry claims; stage F remains partial until canonical integration and native interaction are verified. Next process lane: independent directional beam representations (IBE versus separate target-to-sample plume) only after coordinating distinct ownership.


## 31 December 2026 01:04 - Stage G independent beam exchange checkpoint

Exact base: `0f8703ebbbb08a9ab306129d657e80b3cc054234`. The 44 existing plasma blobs matched before work, and the process journal base matched independently. The nine-mode canonical lab remains unchanged. Quantized, dimensionless game rules only: no voltage, energy, flux calibration, process recipe, equipment geometry, actual hardware control, or real material yield claim. The existing research register's separate beam/removal versus target-to-sample deposition distinction motivates this model.

- `processes/beam_exchange.{hpp,cpp}`: separate Removal and TargetTransfer instances on a shared specimen Section. A finite abstract source distributes attempts across columns. For removal, a signed staircase lattice ray encounters the first occupied sample cell; masks terminate it, a non-mask removes one cell and clears only its own severity. For transfer, a **separate** finite donor-column stock is depleted before a sample-directed ray is emitted; a target-disabled or depleted column consumes a source attempt without sample deposition. The ray grows one adjacent empty Film cell on first non-mask contact, never removes sample or credits a blocked mask as accepted, and counts wall/escape separately. A misoriented sample directs the packet to the wall sink; it does not stop donor depletion. Intermediate horizontal lattice steps avoid diagonally skipped contacts or unattached deposition. Source-off leaves both inventories and specimen unchanged. This is a deliberately abstract projected-column mapping, not angular sputter transport, chemical identity or actual beam/target hardware.
- `examples/beam_fixture.{hpp,cpp}`: editable 24x20 masked InP terrace with open side channels, a protected raised feature, and one nonzero severity cell. Film is the existing enum's appearance placeholder; target is a separate vector of donor stock, not the sample.
- `processes/tests/stage_g_witness.cpp`: native finite-source and independent target-stock censuses, mask, blocked/escaped/wall, mismatched geometry/tilt, source-off, target-off, misorientation, attachment, damage and split-copy continuation.

**DevRig MSVC 19.44.35228 Release CPU CTest**: focused Stage G 1/1, 30/30 assertions (~0.07 s). Equal 48 abstract source packets removed 24 cells normal vs 16 tilted; occupancy differs. Separate target transfer emitted 96 attempts with 48 donor units released and 48 target-empty attempts, resulting in 24 vs 17 actual Film cells normal vs tilted; the separate donor inventory is conserved and sample substrate is not removed. All balances and matched controls passed. Deliberately misoriented sample receives zero even while donor stock is spent into wall sink. A full mask receives no film. Value-copy split 17+79 equals full run. No manual/native foreground, GPU, Linux or hosted evidence; no claims of calibrated performance.

Reproduce from standalone plasma build: `cmake -S plasma -B build-stage-g`, then `cmake --build build-stage-g --config Release --target siftworks-plasma-stage-g-check`, then `ctest --test-dir build-stage-g -C Release -R stage-g --output-on-failure`.

Engine handoff: wire separate canonical Beam Removal and Target Transfer into the existing lab using actual section mutation, source and separate persisted donor stock/cursor, mode-specific result ledger (issued, removed, blocked, wall, escaped, donor released, target disabled/empty, deposited). Do not reuse generic ALD A/B stock or falsely count the source beam as directly depositing sample film. Validate session/geometry identity before atomic commits, finite expanded ledgers, reset/reopen and actual operator controls for source, donor and illustrative sample-facing/tilt. Show side-by-side actual geometry and controls/negative rather than pretend these are calibrated chamber or material laws. No engine/UI/serialization changes in this process lane checkpoint.

## 31 December 2026 03:04 UTC — Stage H/I actual compound feature checkpoint readout

Exact base `8d249c6ecec418ec3b59addd9643e9be0154cca4` (canonical spatial field integrated). This slice stays entirely in process-owned sources, tests, local CMake registration, and this WIP. No app/session/model/QA/canonical epic changes; no new process mode. Educational dimensionless model only: no actual settings, dimensions, chemistry, hardware, process recipe, predicted fabrication yield or calibration.

### Reusable diagnostic contract for the engine lane

`processes::measureWorkflow(before, etched, coated, windows)` consumes three immutable, actual `Section` snapshots from the **same** specimen, with etch-only changes followed by Film-only additions. The entire sample must retain dimensions, specimen identity, ideal mask and existing occupied cell identity through coating, and unchanged surviving severity. It rejects overlapping/invalid windows, omitted window lists, impossible etch-to-coat sequences, altered masks and surviving severity changes across the whole section, not only the selected interval. No mutation, random draw, fabricated density, or new transport engine.

- Fixed non-overlapping column windows assign material removal and final occupancy by actual cell coordinate; separate counts by every existing Material identity. Deepest removed substrate cell is the integer distance below that column's original first substrate cell, inclusive; not measured physical depth. A window can cover the whole specimen. Unselected columns are simply not reported.
- Flood fill 4-connected Empty from the top row of the **etched** checkpoint. Denominator counts each retained non-Mask/non-Film solid face bordering that accessible Empty, separately by substrate identity and face direction (upward, both sides, downward). Outer-boundary faces beyond the modeled section are excluded.
- Numerator counts that same exact face only if its immediately adjacent cell in the coated state is now Film. A corner can contribute multiple distinct face incidences; a coating cell may contact faces in another column window, so face ownership is by solid coordinate, while new Film counts use Film coordinates. Closed-pocket Film is explicitly flagged as unreachable, not credited as interface coverage. Diagonal proximity, an unrelated upper film cloud, pre-existing film, and true orthogonal contact are distinct.
- These are counts of local grid face incidence and actual retained/removed cells, not chemical interface quality, atomic coverage, thickness, roughness, morphology calibration or electrical/optical performance. Do not label either denominator or numerator as a physical percentage when denominator is zero. Retain both integer counts and state the discrete limitation.

### Actual matched compound workflows

The native witness invokes the current shared named etch law through canonical Lab with projected Stage H chamber field, then copies by **actual Lab snapshot save/reopen** into two coating arms. Neither branch resets the wafer. For each seed, GaN/AlGaN and InP use their existing masked reference fixtures and the same frozen etch checkpoint for the two subsequent arms. One branch applies the current canonical `app::SurfaceTransaction` saturated cycle; the other uses the existing continuous parallel-plate virtual law with one abstract packet per diagnostic step to stop at the same exact accepted Film cell count. The coating arms match **accepted occupied Film volume**, not emissions, physical rate, time, chemistry or energy. No real procedure is implied. The model's cyclic geometric access planner (which can produce an entirely saturated one-cell shell) and continuous ray model are different toy algorithms, so the large face contrast is a useful numerical demonstration, not external predicted technology performance.

The two fixed windows [0,42) and [42,96) partition the whole sample; they include the two mesa openings and, in InP, portions of multiple openings. They are feature neighbourhoods rather than strict individually segmented features. Counts below sum the two windows; side coverage is cyclic/continuous/denominator at equal accepted Film volume.

| Specimen / seed | Accepted Film both | Side-facing covered cyclic / continuous / exposed | Upward covered cyclic / continuous / exposed |
|---|---:|---:|---:|
| GaN/AlGaN 20261230 | 199 | 142 / 50 / 142 | 52 / 31 / 52 |
| GaN/AlGaN 42 | 211 | 160 / 50 / 160 | 56 / 37 / 56 |
| GaN/AlGaN 314 | 183 | 124 / 39 / 124 | 49 / 29 / 49 |
| InP 20261230 | 235 | 164 / 62 / 164 | 51 / 36 / 51 |
| InP 42 | 228 | 156 / 57 / 156 | 53 / 33 / 53 |
| InP 314 | 238 | 166 / 51 / 166 | 57 / 28 / 57 |

For GaN seed 20261230, actual first/second window removal is 314/144; AlGaN removal 87/114, GaN removal 227/30; deepest originally occupied removed sample positions 34/11 grid cells. New Film allocation at equal accepted 199 is 111/88 cyclic versus 98/101 continuous; actual side-contact incidence 82/60 cyclic and 21/29 continuous, using denominators 82/60. This proves the readout can distinguish volume from contact and different layer identities while retaining exact previous etch history. InP at the same seed has original substrate removal 269/353. All actual film cells belong to top-accessible etched locations in these six paired trials. Both coating branches retain previous removal ledger exactly; their material occupancy, new film and removed inventories reconcile over the two windows. Source-off produces zero additional coating and zero covered faces, and save/reopen of each complete actual Lab matches byte-for-byte. The hand-authored 5x5 independent negative intentionally inserts closed-pocket film and tests it is reported but not credited, tests strict mask, severity and material repaint rejection, and validates cross-window actual orthogonal contact.

### Native qualification and next integration

Cloud Linux GCC 14.2 native CPU Release C++20 `-O2 -Wall -Wextra -Werror`: **2,954 explicit checks passed**. Direct executable built from canonical model, named etch, chamber field, deposition, existing mesa fixtures, and new diagnostic/witness sources. No CMake executable installed on this cloud host; the test is registered in the process-owned CMakeLists, but the new CMake target itself was not executed here. No Windows/GPU/foreground evidence. Existing engine source stayed untouched; no binary/fixture output committed. Reproduction on a CMake-equipped host:
```sh
cmake -S plasma -B build-plasma
cmake --build build-plasma --config Release --target siftworks-plasma-workflow-check
ctest --test-dir build-plasma -C Release -R '^siftworks-plasma-workflow$' --output-on-failure
```
Direct cloud reproduction:
```sh
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Iplasma plasma/model/lab.cpp plasma/processes/workflow_readout.cpp plasma/processes/etch_modes.cpp plasma/processes/deposition.cpp plasma/processes/chamber_field.cpp plasma/examples/mesa_fixture.cpp plasma/processes/tests/workflow_readout_witness.cpp -o workflow-witness
./workflow-witness
```

Engine handoff: use this pure diagnostic for Stage H/I comparison UI. Freeze genuine Lab checkpoint(s) when a user bookmarks after etch; persist the matching checkpoint and immutable partition with versioned workflow history, avoid comparing against a reinitialised sample or guessing where it was. Report separate whole-section versus selected feature and layer counts; show upward/side/downward percentages with the exact denominators and explicit unavailable when zero, alongside accepted/emitted inventory. For other process changes (beam, repeated cyclic re-etch, non-monotonic deposition/removal), do not bypass the readout's monotonic contract: capture new stage boundaries and use dedicated actual comparisons. Canonical Session currently disallows ALD with a field enabled (field supported only by seven ray modes), so this witness deliberately demonstrates actual separate Lab checkpoint continuation and canonical transaction, **not** an interactively selectable integrated field→ALD workflow. Preserve that restriction until explicit safe switching/persistence is implemented and tested. Show editable or default InP/GaN regions through native UI; next independent process priority could provide third compound workflow-specific readout, e.g. existing damage-aware SiC matched endpoint, but avoid duplicating the already qualified PPDE controls. GaAs/AlGaAs and beam interprocess sample compatibility require explicit model-owned identity/transaction contracts; no false reuse of existing InP or fictional composition.

## 31 December 2026 04:04 UTC — SiC compound workflow and residual substrate severity

Exact base `3e806399fd775f3aba8a71a75626adba7da008ac` (canonical v8 after-etch checkpoint / editable region windows). Scope only process-owned readout sources, test and process CMake; shared engine, application, QA, and canonical roadmap unchanged. All values are synthetic grid units and normalized stored severity. This is an educational program state comparison, not a process recipe, hardware control, real material quality prediction, chemistry, or calibrated severity/depth.

The existing pure `measureWorkflow` returns a new `SeverityCensus severity` alongside material and face counts. It reports whether the aligned severity plane is present, initial/removed/remaining **nonzero-severity substrate cell counts** and sums of their stored normalized severity, and retained substrate-cell bins (zero, 1–85, 86–170, 171–255). Film and ideal mask are excluded. For each bin, upward/side/downward true face incidence is exposed or covered under the existing etched-checkpoint top-connectivity rule, assigned by substrate coordinate. Separate clean-versus-damaged face counts can distinguish more coating around a damaged face from actually removing that damage; a coated damaged face is not healed. When no severity plane exists, `measured=false` and this census is unavailable, not evidence of clean material. No new persistence is required because the canonical snapshots already retain the severity plane; region edits recompute the readout. Do not identify face incidences with cell counts or zero denominators with a percentage.

**Native actual canonical Session witness**: five virtual experiments, ordinary versus selective preparation of the same synthetic damaged SiC specimen, a matching clean pair, sealed selective control. Each open branch reaches the same actual accepted 300-cell numerical removal endpoint using the existing Session action. Continue the retained specimen, not a recreated grid, through the immutable after-etch checkpoint and virtual continuous Film model for equal issuance (672 toy packets across eight steps). This is equal film issuance, **not** equal deposited volume or real time. Independent coordinate scan checks the per-region severity counts/sums/bins and every retained substrate coordinate, and checks the aggregate against the real native ledger and diagnostics. Actual source-off no-op, invalid severity mutation, cross-region orthogonal face contact, absent plane, clean and sealed controls all exercised. Repartitioning preserves totals and save/reopen resumes byte-for-byte.

| Virtual branch | Accepted removed substrate | Remaining severity | Damaged cells | Film accepted / emitted | Damaged faces covered / exposed |
|---|---:|---:|---:|---:|---:|
| Damaged, ordinary | 300 | 28529 | 281 | 546 / 672 | 155 / 203 |
| Damaged, selective | 300 | 25384 | 268 | 514 / 672 | 138 / 177 |
| Clean, ordinary or selective | 300 | 0 | 0 | 546 / 672 | 0 / 0 |
| Sealed, selective | 0 | 84109 | 565 | 354 / 672 | 0 / 0 |

The clean pair exactly matches all reported outcomes. The sealed comparison correctly retains all material beneath its intact ideal mask: it can acquire a Film cap on the mask surface while having zero substrate access. An overly strict preliminary test wrongly required zero Film anywhere in the sealed specimen; fixed the assertion to require actual unchanged cells beneath the mask and zero substrate incidence. In damaged branches the ordinary arm exhibits more covered damaged faces, but this is not healing (the remaining sum is conserved from the etched checkpoint). The selective arm has modestly lower remaining synthetic severity at the same actual removed cell count. These are explanatory numerical contrasts, not actual process recommendations or comparative quality guarantees.

Cloud native Linux GCC C++20 host, direct build because CMake not installed, **90,740 checks passed** (including individual retained coordinates repeatedly checked across checkpoints). Existing unrelated `nanogrowth.cpp` has an unused local warning, permitted via `-Wno-error=unused-variable`; other warnings remain errors. New source-only capability does not mutate the model. CMake registration present but not executed. No Windows/GPU/foreground claim. Reproduction from repo root:
```sh
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Wno-error=unused-variable -Iplasma plasma/model/lab.cpp plasma/processes/*.cpp plasma/examples/*.cpp plasma/processes/tests/sic_workflow_witness.cpp -o sic-workflow
./sic-workflow
```
Engine handoff: expose readout's measured flag, remaining vs removed severity, retained severity bins and covered/exposed damaged-face counts in the existing region interface; for SiC show zero interface denominator as unavailable and distinguish a sealed mask cap from substrate film. A named editable illustrative preparation/coating example can use this actual canonical SiC Session without modifying the mode/field constraints. Do not automatically alter or add real production settings; package as dimensionless, user-controlled virtual comparison. Other next steps: useful specimen comparison presets and material-resolved region data in GUI/CLI, without conflating etch+coating with unsupported cyclic deep or beam workflows.

## 31 December 2026 05:04 UTC — Editable reference measurement layouts

Exact base `f1eb220d9809907d13c4bbb93ddee76f950e08bf`. Process-only addition: `workflow_layouts.hpp/.cpp`, independent witness and process CMake registration. The presets suggest **measurement columns only**, never operating settings, sequencing instructions, material changes, or equipment settings. They describe illustrative grid positions from the immutable reference before any stage starts. The whole reference is always available; a sufficiently wide reference also offers symmetric thirds. The optional two-visible-band layout is generated only when all reference columns classify as either visible substrate or ideal-mask covered, exactly two visible runs exist, and both outer margins are covered. Its two split boundaries are the end of the left visible run and the start of the right visible run. Counts are assigned by substrate coordinate; neither a visible-band label nor an enclosed window claims actual exposure or coating, which remain the checkpoint readout's job.

The standard masked-mesa reference produces three covering bands [0,30), [30,55), [55,96). The matched sealed, additional opened-band, film-obstructed, and narrow cases deliberately omit the inapplicable geometry suggestion instead of inventing a misleading layout. In native canonical Session the optional layout applies via existing setRegions, survives real toy etch and film checkpoint continuation, conserves ledger/grid totals, and remains independently editable. A manual boundary shift survives save and load; the reference-derived preset remains unchanged and is not written into persistent application state. Selecting or editing a layout does not mutate the Lab. The sealed negative retains its substrate and reports no covered/exposed substrate even if the ideal mask supports film. No real-world process parameters, calibrated material response, or fabrication recommendation are provided.

Cloud native Linux GCC C++20 host test: **116 checks passed**. Existing unrelated unused variable warning from nanogrowth.cpp only. Direct build, since CMake unavailable; registration present but not executed:

```sh
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Wno-error=unused-variable -Iplasma plasma/model/lab.cpp plasma/processes/*.cpp plasma/examples/*.cpp plasma/processes/tests/workflow_layouts_witness.cpp -o workflow-layouts
./workflow-layouts
```

Engine handoff: expose `processes::referenceLayouts(session.lab().reference())` as explicitly named reference measurement options, then pass the chosen preset's copied `windows` to `Session::setRegions`. Do not reapply automatically after a user's edits or derive from current evolving film. Existing canonical persistence is sufficient; no new serialization format required. Keep existing manually edited windows accessible and label the catalogue's geometry meaning separately from actual face counts and severity. Whole reference is a single measurement; two-visible-band layout and thirds permit the app's existing three-window boundary edit. No new app controls were introduced by this process-owned patch.

## 31 December 2026 06:04 UTC — Read-only staged virtual experiment templates

Exact base `0a388c825bfee31884cb56c150dcf9629ee68a93` (reference measurement selector integrated). Added `examples/workflow_experiments.hpp`, a small header-only example catalogue using existing canonical Session and mode identities, plus process-owned native witness and CMake registration. It suggests a copy of an editable pair of **virtual mode choices** with a comparison question, provenance and a read-only current-stage hint. There are no physical parameters, equipment recipes, automatic stepping, model mutations, sample switches, or automatic measurement layout resets. Choices remain local values; current authoritative model/session state continues to persist in the existing format. No app/engine/QA changes.

Applicability derives from reference geometry and severity rather than names: masked Mesa (including user-edited mask columns), exact InP ridge geometry, exact SiC reference/damage combinations. A changed substrate cell or unrelated sample does not inherit an inappropriate suggestion. Sealed variants identified independently. The curated choices only use canonical monotone preparation/film modes compatible with existing checkpoint support; ALD/beam/deep/nano histories are not silently converted or credited. A present field incompatible with a suggested mode pair returns unavailable. An already progressed or mismatched history returns review-existing rather than assuming it followed a selected template. The stage hint is advisory—not verification of the exact mode used for every past entry, a proof of an endpoint, or a real-world recipe.

Native test manually chose mode pairs, executed existing Session steps, captured the actual immutable checkpoint, switched using Session::select, applied a source-off no-op control then observed actual coating, and saved/reopened and continued exactly. It explicitly verifies that catalogue/readiness never changes serialized Session, editable template copies are not aliases, and user region gaps survive sample evolution and persistence rather than being replaced by suggested defaults. All values below are fictional grid-cell counts only; the witness uses short numerical trials (not calibrated durations, equal-removal comparisons, or physical settings).

| Virtual sample | Accepted removed substrate at capture | Accepted virtual Film after continuation |
|---|---:|---:|
| Open Mesa | 171 | 609 |
| Sealed Mesa | 0 | 571 |
| InP ridge | 175 | 626 |
| Damaged SiC | 145 | 612 |
| Clean SiC | 145 | 580 |
| Sealed SiC | 0 | 361 |

Sealed mask-cap Film is not substrate coating: matched sealed cases have zero exposed/covered substrate incidence. No healing or comparative material quality claims. The test uses the existing independent workflow ledger and actual native grid; it does not count nominal recipes or surface images.

Cloud GCC native C++20 Release direct build **326 explicit checks passed**; existing unrelated nanogrowth unused-variable warning only. CMake registration is present; CMake target itself not run on this host. No GUI/Windows/hardware claim. Reproduction:
```sh
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Wno-error=unused-variable -Iplasma plasma/model/lab.cpp plasma/processes/*.cpp plasma/examples/*.cpp plasma/processes/tests/workflow_experiments_witness.cpp -o workflow-experiments
./workflow-experiments
```

Engine handoff: present `examples::experimentTemplate(session.lab().reference())` as an optional, explicitly manual experiment card. User can choose a different supported preparation/film mode from the returned copied descriptor; call `experimentStage(session, choice)` to display context, then use normal Session actions only when explicitly requested by the user. Existing session and user knobs/windows remain authoritative; do not reset, select sample, overwrite custom regions, set controls or start simulation merely on entering the card. If inapplicable or resumed/mismatched, offer review instead of blindly applying a workflow. No persisted workflow-choice schema needed for this first optional card; expose that the choice is not a saved procedure. Later integrate user-selectable separate open/sealed/clean reference comparison cards, same virtual comparison questions and genuinely preserved before/after receipts rather than repeating the already shipped region selector.
