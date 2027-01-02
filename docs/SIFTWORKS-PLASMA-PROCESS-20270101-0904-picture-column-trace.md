# Virtual picture column stack trace

This is an exact observation of fictional palette pictures, not physical thickness,
metrology, material continuity or a manufacturing model. The operator chooses one
column and a nonempty half-open row interval. The report returns the maximal
contiguous runs of each palette colour in original and current pictures, including
Empty and Mask. All row bounds remain absolute. The optional middle column is
present only for a real bookmarked Session checkpoint, never an inferred history.
Each stage also includes a per-colour row census; differences count coordinates,
not run-count differences. A pending surface transaction is marked but does not
alter committed colours. Invalid or unrelated pictures, malformed severity planes,
and out-of-bounds choices are refused rather than silently clipped or aligned.
Valid stored severity does not affect this palette-only report.

This independently useful process-lane readout can support a future selected
column display in the ordinary picture inspector, especially an edited cutaway:
the user can read which coloured intervals and enclosed spaces occupy the same
line before and after committed edits. It does not change the canonical mode,
selected process, specimen, history, source, or any transport implementation.
No production GUI or CLI integration is claimed here.

## Exact native evidence

Source base `09ec9cb3e7ca52f94bb94c0891987ca021f50eee`; 65 source input Git
blobs verified individually against this head. Native GCC 14.2 C++20 focused
witness compiled with warnings as errors against the retained source-matched
core objects. 222,747 checks passed, mostly independent reconstruction of all
contiguous subranges of small toy sequences, including absolute boundaries,
empty/mask colours, opposite asymmetric column, invalid selection and shape,
severity validation and lack of source mutation.

The same witness exercises an actual canonical editable gallery Session with
one capped comparison bay. All column traces reconstruct the real snapshots;
the partition reconciles with 13 accepted removal and 279 accepted film cells.
285 reference-vs-final row-coordinate differences, and 279 final Film cells
were observed; the selected below-cap closed interval remains identical. This
is a fictional grid observation in an illustrative sample, not a process recipe
or calibrated outcome. Real ordinary save/reopen bytes are identical and
selected traces exactly match after reopen. A separate actual pending ALD toy
transaction remains absent from the committed colour trace.

Existing core files were not changed. The CMake test is registered for future
integration, but the host has no CMake executable. No Win32, GPU, actual machine
or real-world semiconductor process qualification. The new focused test passed
directly; an initial attempted fresh compilation lacked the include path and
encountered an unrelated existing warning in nanogrowth.cpp (unused variable
under -Werror), so only the exact focused object-linked result is asserted.
