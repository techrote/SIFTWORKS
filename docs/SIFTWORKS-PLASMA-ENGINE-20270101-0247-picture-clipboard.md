# Engine checkpoint — palette picture interchange

Pure fictional colour-picture authoring; dimensionless palette cells, not real process settings, recipes, equipment or hardware control.

## What changed
- The already-qualified `SIFTWORKS-PICTURE 1` parser is now used by the canonical tick-zero picture editor. Copy all or the exact X/Y/W/H crop of the current draft into the bounded text field. Ordinary user text copy/paste exchanges data without writing the operating-system clipboard automatically.
- Stamp text using X/Y and one of three explicit policies (replace, skip empty source, empty destination only). New ref stages a replacement picture at its native dimensions. No implicit clipping, conversion, interpolation or metadata.
- Stencil, bucket, stamp and reference replacement share ordered undo/redo history. Invalid/no-op clipboard edits preserve the redo branch; only a successful new edit invalidates it. Resize uses the union of changed coordinates, including added/removed bounds. The reference and session remain immutable until explicit Accept fresh; the exact current session serialization must still match the initial snapshot.
- Fresh acceptance goes through the existing canonical Session installation, with default toy state, new intervals, no imported history or severity and save/reopen/reset. Worked, pending, planned and severity-bearing sources remain guarded. The narrowest 1×1 reference was qualified.

## Qualification
Actual MSVC x64 native console and Win32 application rebuilt on DevRig using previously compiled unchanged model objects. Focused CPU witness passed **146 checks** (up from 120). Hidden Win32 clipboard witness exit **0**: real control geometry, full/crop export, stamp, non-ASCII rejection, replacement, undo/redo and canonical accept. Existing hidden mixed bucket witness also exit **0**. No foreground window, GPU or global clipboard. No deployment, merge or push. Independent manual visible UX qualification remains outside this run.

## Next
A remaining UX opportunity is a dedicated picture-text file import/export surface, provided the same strict bounded parser, explicit previews and stale-session guards remain shared rather than duplicated.
