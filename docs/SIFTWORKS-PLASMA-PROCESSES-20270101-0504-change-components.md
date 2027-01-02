# Virtual change components — Process Laboratory, 2027-01-01 05:04 UTC

Base: `092d9195290d8587ba9e669a1fee23baecb297ca`, draft #3.
This is a purely fictional palette-image diagnostic, not a physical material
process, equipment model, chemistry, recipe, or production metric.

The existing committed Changes overlay describes exact changed colour-pair
rectangles. A visually connected changed area can span several such rectangles
and contain additions, removals and colour replacements. This source candidate
groups all orthogonally connected net-changed coordinates into picture-local
components; diagonal touch does not join them. Each component exposes a
half-open bounding box, a deterministic row-major ID, and three disjoint
counts. Labels mark exact membership, not filled bounding rectangles.
Selected windows clip the counts but never split the underlying picture
connectivity, so the same ID can appear in both disjoint windows. An unchanged
picture produces no changed components. Existing committed reference and
current images remain unchanged; provisional state is excluded.

The engine may later use these identifiers to select/highlight a changed
picture area and display counts alongside the existing Changes overlay.
Do not infer chronology, physical defects, morphology, material persistence
or process effectiveness from this grouping. IDs are not stable across edits.

The focused witness includes a hand-counted mixed-kind picture with exact
labels, two separated components, clipped regions and diagonal separation;
all 512 binary 3x3 patterns with an independent transitive-closure connectivity
oracle; cross-checks against the existing exact rectangle census; invalid
windows and foreign/malformed images; and a canonical Session committed/pending
and save/reopen/reset control. The source is registered as a separate CPU
CTest target. Runtime qualification is **pending**: DevRig was occupied by
user-priority cleanup/transfer, and no build or foreground test was started.
No native or visual qualification, timing, or actual replacement-color witness
in the canonical Session is claimed. The mixed-pair replacement witness is
hand-authored fictional data only.
