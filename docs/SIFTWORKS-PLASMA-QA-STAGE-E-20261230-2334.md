# SIFTWORKS Stage E independent QA — 2026-12-30 23:34 UTC

Base draft #1 `47ff166c4a10828e208258ee9bfbc78645d16a93`; CPU-only Windows/MSVC Release; independent synthetic cell-domain geometry, no equipment configuration or physical recipe. This complements rather than duplicates the Stage E process witness.

## Matched pocket and cross-stage boundary

- 7x9 GaN specimen with one-cell neck and 3x3 cavity, paired against the identical specimen with a single Film plug. Saturated staged proposal coats 16 sites in the open specimen vs 7 in plugged specimen. Seven of nine cavity cells coat in the open case, zero in the plugged control (the opening removes one perimeter adjacency). The central void remains empty.
- The first saturated cycle freezes accessibility before proposed growth. Its own Film closes the neck; the next cycle freshly enumerates reachable sites and deposits no additional Film inside the now-isolated pocket. An access-limited first half-reaction closes the inlet without coating any pocket cells; no amount of next-cycle abstract dose can enter it. Underlying normalized damage is preserved.
- A completed staged proposal rejects both changed geometry and severity-only differences. One actual deterministic canonical Lab deposition mutates the proposed starting section; stale materialization rejects without perturbing the canonical saved bytes or packet ledger. Fresh staged materialization does not mutate the canonical Lab or inventory. Reset restores original section, tick and ledgers.
- **Integration requirement still open:** pure `SurfaceCycle` accepts identical section bytes after canonical reset. This is expected for a pure proposal, not evidence the eventual native commit is safe: bind each active cycle to specimen/session identity and mutation epoch, invalidate on Reset, import, or intervening canonical operation even when geometry is byte-identical, and preserve the same binding through save/resume. A/B staged accounting remains separate from canonical continuous Film stock until a true atomic transaction is implemented.
- The first fixture execution correctly failed an erroneous hand-count of eight internal perimeter cells. Inspection exposed the open neck lacking a solid neighbor; corrected to seven. No production source was altered.

## Reproduction

`plasma/qa/stage_e_boundary.cpp`; register as `siftworks-plasma-stage-e-boundary` using `siftworks-plasma-processes` link target. Exact standalone MSVC build and focused CTest passed 1/1; 17 explicit checks. Native app UI and canonical ALD transaction not exercised/claimed; no full-suite rerun.
