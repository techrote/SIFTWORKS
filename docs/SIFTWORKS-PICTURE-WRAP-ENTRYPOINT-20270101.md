# Fictional palette wrap selection — editor entry point

The existing reviewed palette-picture wrap is now exposed in the ordinary fresh-picture dialog as **Wrap selection...**. Enter a rectangle and signed pixel shifts, review the proposed complete picture and exact changed/selected counts, then stage as one draft edit. Editing any field invalidates review. Invalid/no-op selections cannot stage. Undo and Redo use the same draft history; Accept fresh is still the only committed write. This is a dimensionless drawing operation only.

The portable console provides `picture wrap-review X Y W H DX DY` and `picture wrap-stage X Y W H DX DY`. The latter requires the original signed request, exact reviewed frame and unchanged committed source. The console prints the proposed picture at review. Review does not edit or save; a staged edit remains private until the ordinary explicit fresh accept. Existing eligibility gates and atomic draft ownership remain in force.

## Qualification

Exact base 83875605b46dd7d09fd4606ad9175bee881a23ab. Isolated Windows MSVC C++20 /O2 actual console executable and Win32 Unicode object compiled successfully; no GUI was opened. The focused native CLI witness compared ten actual full picture frames, verified three stale/mismatch refusals, invalid and no-op refusal, one staged edit, undo/redo, unchanged staged save, byte-identical accepted/reopened canonical saves, and committed-source change refusal. CTest registration added; direct witness executed successfully (not full CTest).

Console executable SHA256: 1268e3b7ce5fe4ad3444314615b05d6fa2a18fd685a2992efd2b9ce9a40fdd32. Win32 object SHA256: 48b97195289981f1b3f1ca0be6d8f4fc2ce88d44e1454c71c900564f1772293b. Hidden native UI interaction/layout and linked GUI executable remain unqualified; no GPU or foreground work. No existing process or simulation path changed.
