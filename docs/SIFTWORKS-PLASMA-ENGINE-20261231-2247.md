# Engine checkpoint — 2026-12-31 22:47 UTC

Exact draft starting point: `f1db9a3f1bef2d2df40d87db8d20732c26d7f1b5`. This increment concerns only fictional palette drawing history; no changes to physical model, parameters, calibration, process laws, examples or manufacturing guidance.

## Draft-local redo

Fresh Picture's Undo now keeps a bounded private redo stack. Redo restores the exact last-in-first-out edit order, including overlapping colour-matched and reflected shapes. An invalid or oversized stroke does not clear history; a valid new stroke after undo intentionally discards the old redo branch. Disabled Undo/Redo buttons reflect actual availability. Console uses `picture redo`; preview includes the count of available redo strokes. Live session bytes remain untouched until explicit fresh acceptance, and existing source-staleness, no-op protection and cancel semantics remain unchanged. History is transient authoring state and not persisted as a canonical document field. Win32 modal button sizes were kept within its original dialog bounds.

## Evidence

* MSVC 2022 17.14.40 C++20 /Od /MT native source build: focused witness, actual portable console, and Win32 GDI application compiled and linked successfully.
* Fresh fictional picture native witness: **103 checks passed** (previous 91), including undo-to-source, exact replay of both ordered overlapping strokes, first-stroke exact picture, refusal at either end of history, rejection preserving redo, valid edit branch replacing redo, unchanged document snapshot and bounded maximum stroke history.
* Actual console preview: 2 strokes / 0 redo; undo to 1 / 1; redo to 2 / 0; rejected extra redo; invalid new stroke after undo retained redo and replayed it; cancel. Before/after canonical saves identical SHA256 `966ec7df64717722115f534767c16c430b8d85b94559b64d7426da2bafb326f`.
* `git diff --check` clean. No GPU or foreground application launched; actual Win32 button clicks/presentation remain unqualified, and are not claimed. No whole-suite rerun.

Next qualification: exercise Undo/Redo in the actual fresh-picture modal in a dedicated free Windows session, verifying disabled state, cancellation and explicit acceptance. Keep it fictional and dimensionless.
