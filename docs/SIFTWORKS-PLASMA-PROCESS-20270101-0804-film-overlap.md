# 2027-01-01 08:04 process-laboratory checkpoint — virtual Film picture correspondence

Base: cumulative draft #3 `8d422f8a2a5269a971d55e58f1a64918bbb61576`. Isolated DevRig native x64 CPU build: all 157 archived plasma source files verified by exact raw Git blob against the preceding source tree and the three new engine-scope files. No engine/app edits.

## What this adds

`filmPatchOverlap(before, after, windows)` augments the existing fictional palette-picture segmentation. It independently assigns row-major Film patch IDs to each explicit picture, then records every nonzero exact coordinate-overlap pair, per-node shared count and peer count, global before-only/shared/after-only cell counts, and selected-region counts and links. Regions never clip graph connectivity. Links are deterministically sorted and sparse; unrelated palette colours and stored severity are ignored. A Session wrapper compares immutable reference to current committed picture; pending proposal remains excluded and metadata is read-only.

A one-to-many or many-to-one link pattern is a geometric comparison of two pictures, not an inferred split or merge event. It does not prove material identity, continuity, dynamics, physical morphology, production measurements or a recipe. This is an independent process-side observation helper exposed for later UI integration; no new application screen or device behavior.

## Matched evidence

- The existing current-patch count alone cannot distinguish one contiguous before patch from two disconnected before patches when both share two pixels of the same current patch. The old view's complete current labels/patch details match exactly; the new graph correctly reports one vs two overlapping peers. Global shared/exclusive totals also remain identical.
- Hand-drawn 15×7 toy picture: seven patches on each side, six before-only, nine shared, four after-only coordinates. Explicit split-style, merge-style, isolated nodes, crossed 2×2 correspondence, unchanged colour; sparse region windows, reversal, malformed or incompatible images/windows. Independent union/min-root labeling plus dense all-pairs census tests **all 4,096 binary endpoint pairs** of a 3×2 picture, including orthogonal-only connectivity and gaps.
- Actual existing canonical toy coating demonstration: independently save two committed pictures. The later picture shared exactly 130 Film-colour coordinates and added 126 new Film-colour coordinates, none removed; the pending proposal changed neither shared nor exclusive counts. Reopen preserved exact links/counts; reset returned an identity comparison. The observation itself never changed serialized bytes.
- Final DevRig MSVC 19.44.35228.0 / Windows SDK 10.0.26100.0, CMake process-only Release target, CTest #30: **52,281 checks PASS**, 4,096 endpoint pairs, exit 0; test 0.26 s, CTest wall 0.47 s. No unrelated suite, GUI/physical calibration or actual process equipment test.

Next: engine lane can consume the independent helper for explicit saved-picture comparison when the UI has a coherent two-picture selection workflow; no implicit historical reconstruction or real material diagnosis. No release, merge or actual semiconductor-control claims.
