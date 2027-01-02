# Motif-to-column drilldown (fictional picture inspection)

The Motif [J] modal now has an explicit **Origin X Y offset** entry and **Trace** button. Find first, choose any matching origin shown in the result, enter its absolute X and Y and the zero-based column offset within the original tile. Trace displays the corresponding absolute row interval and endpoint palette runs, together with changed cell counts and an optional frozen bookmark partition. Use Find to return to the paged census. A matching origin must exist in the explicit search; neither origins and out-of-tile offsets are refused. The output does not modify measurement windows or committed/pending state.

Console equivalent: `motif-origin TL TT TR TB SL ST SR SB X Y OFFSET`. This is an exact comparison of unitless fictional drawing cells; no physical measurement or equipment operation.

Targeted witness: `plasma/host/picture_motif_origin_console_witness.py`; the existing hidden Win32 motif witness now exercises Trace, invalid offset and invalid origin controls using actual dialog messages.
