# SIFTWORKS qualification - 2026-12-31 23:34 UTC wake

Exact draft #3 baseline: `4a26cc6fd7ed79decf6088b9d2ee55fb5c47f95f`. The latest observational picture helper and actual Fresh Picture Win32 dialog were independently exercised together, with no change to production engine, palette, or process rules. This is fictional colour-picture QA only, not physical equipment or process advice.

## Actual native changed-path witness

DevRig MSVC 2022 BuildTools 17.14.40 x64 C++20 /O2 /MT, actual Win32 controls in an isolated non-input desktop. **226/226 checks passed**, at DPI 96, using the ordinary UI handler and actual modal controls. The test creates its own window and refuses execution on the active input desktop; it never sends input to other applications.

- All 13 actual controls fit the dialog; Fresh Picture action fits the minimum native window.
- A selected fictional pixel was originally palette 5. The actual modal wrote two distinct colours, observed last write 7, undid and redid it. Button enablement, visible count/status, net coordinate changes and overwrites agree with the real draft and read-only observation.
- Invalid zero-width addition preserves both the active edit list and redo. Undo followed by valid divergent addition clears redo. A two-write restoration to the original colour displays zero net changes and refuses acceptance.
- Separate cancel run leaves exact canonical serialized session unchanged. In the accepting run, the actual nested confirmation is cancelled once, draft and canonical bytes retained; second confirmation commits the displayed reference. Canonical bytes then differ as expected, tick stays at zero, and ordinary save/load roundtrip reproduces exact canonical bytes.
- Actual production dialog/observer source blobs match remote head: windows.cpp `6ce0213a053542fddd11621ccbb528c9f97c355e`, authoring helper `46be8e1e03f0f220a1463e46db8a58b8a2bce258`, observer `83c7bae3aa0363c49c4865d94afbd1ebf64a8d6e`, canonical stencil `780f65d1dbce014db82c15f8e5428ed3d1acec9f`, session `3df55b8ad7c4d62cb9765df9b7c024bed97d2aea`. Linked model/process/example objects were reused from exact same source baseline; the four intervening source paths are observer/test/documentation only, with no model changes.

The final local executable SHA256 was `12f84cf6e53ec6a8a8a2aa2742b04a0edd9264c6b61371b3ad98d0931c355637`; normal isolated launcher returned exit 0 and the test receipt recorded 226 passed. No foreground human play, visual bitmap review, high-DPI matrix, GPU, CMake or hosted CI claim.

Rebuild from the repository in a normal x64 Visual Studio developer command prompt using the existing isolated-desktop QA launcher (the test rejects the active input desktop):

    cl /nologo /EHsc /std:c++20 /O2 /MT /utf-8 /DUNICODE /D_UNICODE /Iplasma plasma\qa\win32_fresh_picture_undo_qa.cpp plasma\model\lab.cpp plasma\processes\*.cpp plasma\examples\*.cpp /Fe:win32-fresh-picture-undo-qa.exe /link user32.lib gdi32.lib comdlg32.lib

Next: qualify a distinct changed virtual workflow or the forthcoming observer UI when integrated; this observer is still a read-only helper, not exposed as a separate overlay. No reason to repeat this native modal sequence until source change.
