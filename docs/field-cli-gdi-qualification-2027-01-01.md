# Independent QA: fictional section field console / Win32 agreement (2027-01-01)

Scope: exact draft #3 head `272f235dcb41f86b60c5f6e2393fe54cb5cb403e`. All 61 production C++/header blobs in the reused isolated DevRig field build were checked against this revision with no differences. No changes to engine, process model or actual fabrication interpretation. This test is about a normalized synthetic cell picture and its native readout, not measured arrivals or physical tool settings.

The QA executable includes the actual Win32 native paint translation unit, observes real DrawTextA calls while still forwarding them, and paints a compatible offscreen bitmap. An independent integer allocation from field drawing-grid sites is compared with canonical columns; every column midpoint's 32 stacked-graph pixels is checked. CLI snapshots come from the real console executable. The graph painter, CLI region summaries, off/dark state, accepted-cell distinction and exact session round-trip are qualified together. No desktop focus or GPU is needed.

| Fixture | Native assertions | Result |
| --- | ---: | --- |
| Gapped sections, spot | 3,089 | PASS |
| Whole coverage, equal thirds, plate | 3,091 | PASS |
| Dark field, gaps | 3,089 | PASS |
| Field off | 7 | PASS |
| One fictional model step, spot | 3,089 | PASS |
| Rejected overlapping sections / extra field-projection argument | 3,089 | PASS |
| Wrong CLI snapshot, different field | intentionally rejected | PASS |
| Stale accepted-cell ledger with identical field totals | intentionally rejected | PASS |

15,454 native assertions across six valid fixtures; five positive CLI before/after pairs and malformed-command before/after pair exactly preserved the save bytes. The step's fictional accepted count changed from 0 to 13 while field weights remained unchanged. This confirms displayed weights are not accepted counts. Wrong transcript failed at total check; stale ledger failed at distinct accepted-count check.

Build in an isolated Windows MSVC x64 release scratch directory, using the same production object set as the Win32 app, excluding the normal windows.obj and console.obj. Compile `plasma/qa/field_cli_gdi_qa.cpp` with C++20, /MT, /O2, /DUNICODE /D_UNICODE, /I<repo>/plasma; link lab, beam_exchange, chamber_field, deposition, drie, etch_modes, nanogrowth, ppde, workflow_layouts, workflow_readout, beam_fixture, coating_fixture, mesa_fixture, nanogrowth_fixture, sic_fixture and silicon_trench objects plus user32.lib, gdi32.lib, comdlg32.lib. Run `plasma/qa/field_cli_gdi_qa.ps1 -ConsoleExe <absolute console exe> -WitnessExe <absolute QA exe>` from scratch. Actual Win32 offscreen GDI, not manual desktop testing; viewport clipping/scroll already has separate coverage. Newly added process-only fictional bucket is not yet exposed by GUI, and this QA makes no such claim.
