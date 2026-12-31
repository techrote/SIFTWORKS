# Process lane — authored gallery observation

Integrated starting reference: PR #3, commit 3a5cedd65201211abc8a9a751eaa7e5236d2ae2d, tree 14ad9327dbab6ac694a479df7feb9a18e24c2c26.

The existing Layer Gallery authoring workflow was functional, but the experiment card and coating observation only recognized older fixed specimens. An edited gallery therefore appeared unsupported despite the canonical Session containing valid data.

## Delivered
- Recognize authored gallery reference geometry exactly, including independent cap states and varied pocket widths/depths. Infer from the immutable cell grid, reconstruct and compare every cell; do not trust display titles. Reject partial caps, changed controls, unexpected materials and unsupported severity planes.
- Use the existing native experiment-card path for this reference, with cap-aware comparison text and supported existing manual virtual-mode choices. A reference is not proof of execution or coverage. Both capped bays receive a sealed comparison warning.
- Enable the existing coating-only observation on this reference, preserving actual executed history, region measurements and read-only behavior. Once a real removal checkpoint exists, this is not a coating-only observation.
- No additional model, real process parameter, equipment recipe/control, persisted schema, independent renderer or automatic action. Fictional dimensionless drawing cells only.

## CPU witness
Compiled the focused C++20 check against the inherited canonical model/process/example implementations with g++ 14.2.0. All 637 checks passed. Includes independent variation of both bay fields, all four cap combinations, renamed reference, adversarial geometry changes, actual film deposition, immutable observations, real removal/checkpoint/film history, and exact native save/reopen.
Observed 24 deposited film cells in the open pocket; 96 initially empty capped interior cells and 32 initially empty enclosed control cells remained unchanged. This is a property of the particular toy run, not a calibrated real-world deposition claim.

CMake registration supplied; CMake and graphical Windows execution were not performed in this lane. Root should qualify the integrated source with the ordinary app/CI path and native view, then keep the source/test changes with the existing #3 branch. No push or merge made here.
