# Fictional picture wrap — independent mixed-history QA and UI acceptance gap

Exact #3 source `039d94fda4b5138465cf53bd7bb8341126184b92` (one commit after `ab6813245ac78c6819ce1501e0812da872a7044b`). QA-only. This test manipulates fictional colour-picture cells, not a simulated physical process. No production edits or external device involvement.

## Verified integration boundary

The delivered wrap API exists in `plasma/examples/fresh_picture_wrap.hpp` and `FreshPictureDraft::stagePictureWrap` in `plasma/app/fresh_picture_authoring.hpp`. The ordinary Win32 authoring dialog genuinely invokes `stageCanvas` and `addClipboard`, but neither Win32 `windows.cpp` nor `console.cpp` calls `stagePictureWrap` or `previewFreshPictureWrap`. This is an acceptance gap: no actual wrap control, modal review, normal UI undo, or UI save/reopen path for the new operation can be qualified yet. The previous Canvas Bounds UI is not evidence of wrap UI integration. No hidden or foreground UI was launched; no GPU use.

Exact connector/source hashes independently checked against the isolated native checkout:
- `plasma/app/windows.cpp` e8c791a0db650d44627c56fc9a377f3f8b9fa134 (raw exact)
- `plasma/app/console.cpp` 1be7837a817ebeed4d0344d1513f572e7119ffdb (LF-normalized checkout)
- `plasma/app/fresh_picture_authoring.hpp` 5c00b814a3966533d3cd4fca18848391c8093675 (raw)
- `plasma/app/picture_operations.hpp` f6f82cf6045d9a04a34a9b03eccb4fa16c405f3f (LF normalized)
- `plasma/examples/fresh_picture_canvas.hpp` 91cb40b7fb4c72dce8d7915db85bb9986fa7d2f2 (LF normalized)
- `plasma/examples/fresh_picture_wrap.hpp` 00a0b8b8b076e1fc97cc3923498d9f711240f6fc (raw).

## Independent native host exercise

[QA source](../plasma/qa/fresh_wrap_mixed_history_qa.cpp) compiles against the existing native authoring API. It deliberately does not repeat the earlier wrap coordinate matrix. Start with explicit 3x2 glyph image, expand to 5x4 by a transparent border, wrap a selection in the bigger coordinate space, crop only blank padding to 4x2, then wrap in that new coordinate space. Each intermediate expected glyph string is hardcoded rather than taken from the wrap implementation. Attempt old-size reviews after both frame changes and verify rejection. Undo/redo four ordered operations crossing both dimensional changes and verify each exact image/size and preservation of the entire redo chain on refusal. Then fill the bounded operation history with non-noop tiny-image shifts, refuse one more valid edit at capacity, undo/reopen one slot, reject stale review without losing redo, accept a distinct alternative and clear redo. Only then accept an explicitly fresh reference, preserve empty model history, serialize/reopen exact bytes and reset. Old draft does not reaccept.

Actual DevRig MSVC x64 C++20 /O2 native focused witness built and linked using unchanged retained core objects; **103 checks PASS**, exit 0. Executable SHA256 ef52582a7ce6ee15156269a01d0011dd4dbfbc059670bbb3b7b62d3f3ea15a38; raw log SHA256 ffe95fafebb1b894098864865fd9e6920b0e09cf654dc24aa878042d8c62393f. QA-only source; CTest registration unchanged, no actual UI event, native graphical or full-product qualification. Next admission gap is an ordinary user-facing palette-wrap selection and reviewed action linked to the existing draft API, followed by actual UI qualification when that entry point exists.
