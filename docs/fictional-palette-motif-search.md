# Fictional palette motif finder

Use a rectangular tile from the fixed reference picture to discover exact colour
matches across an explicitly selected rectangle at that same reference and the
current committed picture. This is a drawing comparison, not process metrology,
material identity, a fabrication model, or an equipment setting.

Origins are row-major and can overlap. Only wholly contained tiles are tested;
an origin matching neither picture contributes to the census but not the
returned list. A reference-only origin lost that exact drawing motif; a
current-only origin gained it; a both origin retains coordinate equality with
the selected original tile. There is no automatic alignment, similarity,
rotating, reflection, resampling or causal inference. Selection and pending
surface proposals do not change the committed picture.

The search refuses invalid dimensions/specimens and oversized work before
performing any comparison; there are at most 16 million worst-case colour
comparisons across both pictures. A valid result is never truncated. All palette
entries, including Empty and Mask, participate literally.

The native process witness uses a hand-built overlapping match fixture, 4096
endpoint picture pairs and an independent extraction oracle, actual gallery
history and exact save/reopen comparison, and a pending toy coating negative
control. UI submission is deliberately separate.
