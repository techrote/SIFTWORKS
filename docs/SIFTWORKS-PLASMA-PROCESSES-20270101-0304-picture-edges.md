# Fictional picture-edge census — 2027-01-01 03:04 UTC scheduled lane

Base `f8c7b36f494717ff5aa075dddec136935c28c191`. The existing grid-void and paired picture diagnostics measure connectivity and aligned pixel equality, respectively. They do not expose whether an ordered edge between two colour cells newly appeared, vanished, or changed in place. This increment adds an independent geometry-only `picture_edge_view.hpp` built directly on the canonical immutable committed reference/current grids. It changes no process law, app runtime, equipment configuration, or save schema.

- Ordered horizontal (left→right) and vertical (upper→lower) colour-pair matrices include same-colour pairs. For each orientation, every *internal* side between adjacent grid coordinates is counted once. Transition classes are unchanged ordered pair, newly different colours, lost colour boundary, changed existing colour boundary, or changed uniform pair.
- Regions select the left/upper endpoint's column. In particular the horizontal edge over a selected region's right boundary is retained. Adjacent region results partition the complete picture exactly; no edge generated outside the picture; overlap, invalid bounds and incompatible pictures refused.
- No pending surface proposal is folded into these committed counts. The Session wrapper tags pending status separately, is read-only, and does not rely on a selected mode to infer an event. This is fictional colour geometry, not physical interface area, metrology, thickness, transport or fabrication advice.

## DevRig CPU native witness

Raw Git identities for all 64 copied complete model/process/example/app C++ and header sources matched the current base after checking with `git hash-object --no-filters` and refreshing three line-ending-sensitive files. Exact base CMake preimage was restored and new test paths verified absent. Direct MSVC19.44 x64 C++20 native build of independent witness and all 16 canonical model/process/example implementation units succeeded; executable exit 0: **22,419 checks**. It exhaustively covers all 8^4 palette tuples with independent predicates, hand-counted edge creations/losses, seam ownership, singleton with zero edges, invalid/refused windows/pictures; actual coating Session generated 62 new horizontal colour boundaries and zero lost horizontal colour boundaries at its first committed fictional activity; all three pending steps retained original committed picture, exact save/reopen and reset restored matching census, full and partitioned region matrices agree. Read-only observation checked by complete Session save bytes.

Standalone CMake generation succeeded and CTest listed test #24 `siftworks-plasma-picture-edge`. The corresponding direct native executable was run, not a full CTest matrix or GUI workflow. No hardware, GPU or foreground use, no physical evidence.

## Integration handoff

The Engine lane can decide whether to add a user-facing inspector later: show separate horizontal/vertical matrices; describe these as colour-boundary counts, not coverage or physical topology; use committed-only metadata, show pending explicitly, and preserve read-only save state. No app or shared runtime edits in this increment. Source files and journal have exact Git pre/postimage manifest and remain on associated draft pending lead publication.
