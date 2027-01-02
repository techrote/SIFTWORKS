# Independent imported-picture edge integration QA — 2027-01-01 03:34 UTC

Scope: fictional palette pictures and virtual canonical Session diagnostics only.
No physical process settings, equipment control or manufacturing claims.

- Source pinned to draft #3 `38f3bae7200e218972a82b964eafce59577c5fc2`.
  All 65 production C++/header files in the isolated source copy matched
  GitHub raw Git blob hashes (not newline-normalized working-copy hashes).
- Native DevRig MSVC 19.44 x64 C++20 /O2, rebuilt production model and
  process/example sources in an independent workspace. This is a native
  CPU integration witness, not a Win32 interaction or hardware test.
- The new test imports real clipboard-authored canonical pictures with
  dimensions 1×1, 1×7, 7×1, 2×3, 3×2, 17×9, 1×512, and 512×1.
  Independent predecessor-neighbour enumeration checks every ordered
  pair and all transition census fields at current region boundaries,
  including directional absence and cross-seam attribution.
- The first fixture correctly exposed our mistaken expectation: Session
  reset intentionally clears explicit workflow regions. Corrected the
  QA harness to assert empty-window refusal, then use an explicit
  full-picture read-only diagnostic; no production code was changed.
- A 17×9 imported picture completed one existing virtual surface
  transaction using ordinary toy defaults. Prior to commit the three
  pending phases had unchanged picture-edge counts and byte-exact
  canonical save/reopen; after commit 16 horizontal and 34 vertical
  edges changed. The independent counter and canonical diagnostic agreed
  at each phase; completed save/reopen exact, reset restored original
  reference counts. All readout calls were checked for nonmutation.
- Native result: **443/443** assertions passed. No production engine
  changes, no repeated previous exhaustive classification matrix.
  CMake registration added; full CMake/CI and actual GUI integration
  remain unqualified by this witness.

Next: engine may expose picture adjacency via app readouts. Qualify that
specific new presentation and its ordinary modal/keyboard paths when
landed, rather than repeat the source-only census.

