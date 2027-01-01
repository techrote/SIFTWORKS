# Native Edges modal and committed-state integration, 2027-01-01 04:34 UTC

Base: `9d4ff91333e78f6445edafc992305ff2ec738092`, draft #3.
This is an independent usability/observational regression for a fictional
colour-picture lab. It is not a manufacturing measurement, physical process
model, calibrated result or equipment control.

## Distinct witness

The previous engine-side test opened a hidden modeless Edges dialog once.
This test instead invokes the actual application's Edges button and E key,
observes the modal created by the production callback, and closes it using
both the Close button and the dialog close event. It checks each real native
control, read-only multiline and scrolling style, complete selection, fitted
control bounds, and the native two-control tab cycle. The owner window must
be disabled during the modal and re-enabled afterwards.

The visible report is reconstructed independently by walking preceding
neighbours of each cell in the reference and committed grids, then attributing
each pair to its first endpoint's column. Both horizontal and vertical
ordered-colour counts and all five transitions are matched across the entire
report. Two deliberately gapped measurement windows omit unselected anchor
columns instead of accidentally counting the entire grid; crossing pairs
anchored inside a window remain counted. The newer change-rectangle
observer must independently agree with a direct changed-cell census per
window. Neither observation may modify the canonical save.

Via the real N/Step route, three provisional stages remain excluded; one
pending save/reopen is checked. The fourth step commits one recorded event,
with 126 actual changed colour cells inside the selected windows. The
completed report is identical after ordinary save/reopen. Real R/Reset
clears the stored windows and restores an unchanged picture; the report
falls back to the full width without creating stored windows.

## Native receipt

All 67 production C++ and header input blobs from the independent copied
workspace exactly matched the stated remote Git base before the test.
MSVC BuildTools native x64 Release compilation succeeded on DevRig:

```bat
cl /nologo /EHsc /std:c++20 /O2 /MT /utf-8 /DUNICODE /D_UNICODE /Iplasma plasma\qa\win32_edge_modal_qa.cpp plasma\model\lab.cpp plasma\processes\*.cpp plasma\examples\*.cpp /Fe:win32-edge-modal-qa.exe /link user32.lib gdi32.lib comdlg32.lib
```

Run this executable with the normal isolated **non-input desktop** native
QA harness. It explicitly refuses a foreground/input desktop and never
switches desktops or uses global input. The harness bounds the child run.
The actual executable returned exit 0, **182 native modal/canonical checks
passed**. Eight actual dialogs were inspected, including pending and
committed reopen, both invocation routes and both closure routes. The
user's foreground, GPU, ordinary workspaces and save files were untouched.
No screenshots, private assets, or binaries belong in Git. This standalone
native QA is intentionally not registered as an ordinary CI test because
the non-input desktop prerequisite must be supplied; full CI, alternate
DPI and user-observed foreground qualification were not run.

Next: independently inspect new engine-side change-overlay GDI rendering
when available, particularly region clipping, actual cell colours and
pending-versus-committed visibility. Do not repeat this report witness
without a relevant change.
