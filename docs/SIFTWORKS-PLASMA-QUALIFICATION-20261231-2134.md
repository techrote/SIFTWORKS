# SIFTWORKS paired-picture qualification - 2026-12-31 21:34 UTC wake

Exact draft parent: 0c08f3feb14ef98eae2700dd9751cc0edf835755.
Exact parent tree: 59674081a950fa9ae7d22f908261f2083f8b25ed.
QA-only fixture, no production source change. Fictional dimensionless educational picture representation; no physical tool, calibration, process or equipment exercised.

MSVC 19.44 (VS 2022), native Windows x64. Actual app WNDCLASS, Win32 modal standard controls, native GDI render and cell-center pixel reads. Private non-input desktop, without changing foreground; fixture refuses ordinary input desktop. No human input, alternative DPI, or file-picker qualification is claimed.

Build from VS x64 developer prompt at repository root:

    cl /nologo /EHsc /std:c++20 /O2 /MT /utf-8 /DUNICODE /D_UNICODE /Iplasma plasma\qa\win32_paired_picture_qa.cpp plasma\model\lab.cpp plasma\processes\*.cpp plasma\examples\*.cpp /Fe:win32-paired-picture-qa.exe /link user32.lib gdi32.lib comdlg32.lib

Start from an independently provisioned private non-input Windows desktop. The fixture writes native BMPs and text receipt in its working directory.

PASS 38/38, DPI 96, client 1144x736.
- Inactive Cancel preserves canonical session bytes and inactive view.
- Explicit forward pair accepted: 792 equal cells.
- Active overlapping invalid draft canceled, prior pair plan and exact bytes retained.
- Explicit reflected pair accepted: 762 equal and 30 different, no automatic best fit.
- Actual six/seven-control Tab cycle, visible minimum-client dialog.
- Actual GDI: 748/792 paired center matches, 718 green and 30 violet. Remaining 44 not counted due measurement boundaries; no claim of all cells matching native readback.
- Gap stock color and original reference color preserved.
- Reflected hover L(13,15)/R(58,15) produces identical GDI bitmap and corresponding readout, not persistent selection.
- View-only draw and hover preserve exact bytes and measurement windows. Ordinary fictional Step changes committed picture, rederives view; Turn off retains committed bytes.
- Actual modal, reflected summary, and hover inspected visually.

Three earlier private harness attempts hit watchdog while exercising nested invalid-accept warning. Actual Invalid picture pair warning observed; nested acknowledgement and parent modal close not qualified. Passing fixture retains invalid-draft cancellation only. No established production defect from this observation.

SHA-256 native outputs:
- exe: 9c6f5a8fb822e8d499287a6a3ceccc10c63bfa0f5aa3f64cc8268339c265b869
- receipt: 440bb9285f8d1769beb960385b8491d517ce0ada2f3a90869dcdea23eb73d9b8
- dialog: 42a140e378c1c72512515f4f49f49724a7cc75d2d39e44ac68a82e56ec015f05
- reflected summary: e764d7b2d9523709cff5f722aeaa685ba3b419b091154fcfb4b57cd621344e3b
- both hover BMPs: 178853ad8dbfa3137beddd47a34f8464fbd862d309fedb5b718b5ce2d20d1865
- committed BMP: 16adecaadf53c9a884ec284963a81bf2e307a38a9fc1fd29a36ed6690db82f8b

Qualification limited to this exact draft parent and fixture. No whole-product, physical measurement, recipe or release admission claim.
