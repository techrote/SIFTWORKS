# Fictional palette image: reviewed patch exchange (14:04)

Exact draft #3 base 3d20c862f97e079723f7435816cf0a11774751f6.
This addition is a dimensionless 2D palette image editing feature only.
Exchange two equal-size non-overlapping rectangular picture regions using
immutable source pixels. Unlike copying, both regions move to the other
position, preserving the total occupied pixels and every palette count.
Changing blank positions is intentional; nothing outside either patch
changes. Adjacent rectangles are allowed; partial overlaps, unequal
shapes and malformed selections are rejected.

The helper emits an exact preview, source-bound review, rectangle
identity, unchanged histogram, pair count and number of changed pixels.
The authoring draft accepts the review only when the entire source,
operation and result still match, and stages one existing palette
clipboard operation. A no-op does not consume history. Undo/redo,
explicit fresh-picture acceptance and canonical save/reopen are retained.
No canonical UI change, new independent workflow or processing model.

Focused native DevRig MSVC x64 C++20 /O2 witness built and ran, exit 0,
using unchanged previously compiled core objects. The 5x3 picture
contains two disjoint 2x2 patches; exactly four pairs and six changed
pixels, exact expected whole picture, global counts and involution.
Negative cases cover overlap, identical rectangles, differing shape,
integer overflow, negative width, unsupported metadata, stale source,
forged review and mismatched submission. Also staged single history
edit, invalid-edit redo retention, undo/redo, stale draft, no-op,
explicit acceptance, canonical save/load stream roundtrip and reset.
No filesystem atomic-publication test, UI or GPU execution claimed.
CMake target registration added, not run through CTest this wake.

Witness executable SHA256 1c23996fe61cbe3716fb582a3858f068b21cbf842c80033f386e663a2310bdc4.
Native log SHA256 fb4ab8ea91a89718ada81b29b54aa81c9726f6bf51afc6897e5339e7b7e20c89.
