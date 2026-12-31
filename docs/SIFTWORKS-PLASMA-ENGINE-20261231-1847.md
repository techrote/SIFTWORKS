# Engine checkpoint — 2026-12-31 18:47 UTC

Scope: native virtual toy-field marker/input correspondence. Exact starting draft #3 head `3eb0e4737fb1eaec15cb5df1afebb28a9914aab0`, tree `355a81f17d6d82e2f641583919dfa95add24a745`. The new independent QA receipt `SIFTWORKS-PLASMA-QUALIFICATION-20261231-1834.md` identified field-marker overdraw into adjacent logical cells in compact views.

## Correction and reproducer

The marker now fills exactly the logical cell's rectangle (`unit` × `unit`) even when one pixel wide. Its source/sink positioning, colors, field map, clip and pointer path are unchanged. No model, stock, geometry, physical process, serialization, or Windows workflow changes.

Independent exact-source CPU qualification: `python3 plasma/qa/chamber_field_input_qa.py --strict-marker` on the actual original checkout exited 2 (4074 assertions, 118 visible edit arms; 12 compact marker arms overdraw, 36 excess rectangle pixels, 30 visible extras, ten outside map). On the real modified application source, without the QA candidate flag or modification of the independent script, it exits 0: **4062 assertions, 118 visible fresh-cell edit arms, zero overdraw, zero visible pixels outside the map**. This includes refused clipped/exterior input and committed-history immutability. The assertion count differs only because the no-overdraw outcome eliminates the previous 12 classification assertions.

Native Win32/GDI rendering, true DPI/window presentation and actual pointer interaction remain separately unqualified. This is normalized fictional visual-lab state only, not production process calibration or equipment control.
