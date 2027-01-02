# Process lane — checkpoint film-coordinate provenance

Exact parent: #3 `6a245098549c4a8dd859dc05dc46de08413a9aeb`, tree `b1c50200154ecd34fd27f74e54c8d6eb53d843f8`.

An accepted Film total alone cannot indicate whether the material occupied a previously removed solid cell or an originally empty site. Add two read-only regional detail views to the existing workflow control and additive region metrics to the same CSV format. This is calculated from the real stored reference, immutable post-removal checkpoint, and live material grid. No mutation, new mode, new save format, or new process law.

- Removed sites partition exactly into still-empty and refilled by Film.
- Added Film partitions into refilled sites, originally top-connected voids, and originally enclosed voids.
- Originally enclosed voids newly opened in the removal checkpoint are counted separately, as are Film cells occupying them. A deliberately inconsistent inaccessible film is reported but not credited as newly opened.
- Connectivity across the entire fictional 2D grid (not only selected columns) determines original and checkpoint classifications. A region can observe an opening located outside its bounds. These are integer drawing cells and geometry-only observations, not real material thickness, physical transport or equipment parameters.
- Existing severity and face-incidence metrics, CSV columns, selection and save identities are unchanged. The presentation cache continues to use actual state revisions and region layout; its exact equality check now includes the new fields. The native Windows detail action and console already share the report helper; no independent UI or data store.

## Local CPU receipt
Exact source with g++ C++20 (manual object compilation; CMake unavailable):
- 3,054 canonical workflow checks, matched synthetic Film totals, three seeds each on both existing compound-labelled toy specimens. Both arms exhibited real refills, original open Film and retained removed voids, and source-off arm had no Film. The partition and balances matched actual grids/ledgers.
- Synthetic originally enclosed pocket with removal outside the selected window: two cells attain top access, one has Film. Sealed comparison stays unchanged. Injected unreachable Film is counted but not deemed newly opened.
- Native C++ CSV witness: 37,246 checks, exact save/reopen and reporting failure atomicity.
- Independent Python native console oracle: 66,598 checks across open, sealed and stored-severity virtual samples, exact full/partial-window CSV values plus both new shared text rows and exact reopen.
- Presentation cache: 183 checks, unchanged 400-repeat static read builds 1/1; exact new fields included. No render or solver FPS claim.
- Actual Windows GUI, minimum window clipping and hosted CI remain unqualified. No host/equipment operation or real process advice.
