# Fictional picture appearance — native guide and drawing workspace

Exact parent `b01f665a63637211a27584125e6e70b952d59cf5`. The two picture dialogs now share the existing shell's dark palette with prominent teal headings, strong primary actions, neutral secondary actions and keyboard focus markers. The guide is more compact. The drawing editor puts a large picture on the left and common shape/colour actions on the right, with optional fill and text tools visually secondary. Existing control IDs, choice semantics and ordinary draft/accept behavior are unchanged. The native resize limit protects the initial workspace; enlarging the window grows the picture and keeps editing controls on the right and secondary controls below.

No changes to palette colours, drawing laws, materials, underlying model, real-world equipment, or file formats. The existing renderer still samples the exact source cell colours.

## Actual native qualification

Built and linked MSVC C++20 x64 /O2 (changed application source with previous clean unchanged native libraries). The independent own-app `plasma/qa/win32_picture_appearance_qa.cpp` uses a newly created **unswitched non-input desktop**; it refuses to start the fixture on the user input desktop. This is a standalone QA source, not registered full CTest. Actual normal F1 and title-button guide entry, Edit picture, 5×3 stroke, Undo/Redo, explicit confirmation and canonical byte-identical reopen all passed. Actual native GDI PrintWindow captures and actual resize/control geometry were checked. No owner foreground or GPU.

| Actual observed | Parent | Candidate |
| --- | ---: | ---: |
| Guide dialog | 746×491 | 746×435 |
| Default drawing dialog | 746×671 | 1056×699 |
| Drawn picture | about 148×90 | 556×336 |
| Expanded drawing dialog | not measured | 1176×779 |
| Expanded drawn picture | not measured | 688×416 |

Candidate **207/207** ordinary modal checks, exit 0. Every one of 5,568 cell-centre samples matched the canonical palette at default size and expanded size independently. Existing hidden guide, bucket and palette-text witnesses on the changed GUI each exit 0. Captures were visually inspected; text and controls remain legible at both sizes. Native window chrome and standard scrollbars remain platform-drawn; no full suite, different DPI or public release. Private receipt includes before/after images, executable and QA source.

Candidate executable SHA256 `98de5b99c145e12fd953a1ba963590fa85bdc27c1b1a963cbbca0172e3e798ab`; modal receipt SHA256 `31a1ebffbbf74a5a41f45a3865335f937f2e15f2f5338e278efa03785b3f5fc0`.
