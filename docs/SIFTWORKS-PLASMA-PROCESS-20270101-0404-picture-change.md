# Picture change rectangles — Process Laboratory, 2027-01-01 04:04 UTC

Base: `98f1f66aeab49293ece9281c131c9e99464de006` on draft #3.
This increment is an educational, fictional palette-picture inspection contract.
It is **not** a physical surface, process measurement, equipment model, operating
parameter, simulation-law change, or evidence of physical device performance.

## Purpose

The existing committed picture edge census measures neighbouring colour pairs.
For a useful complementary display, authors need to locate the changed *cells*,
without comparing two pictures by eye or drawing one graphics primitive per
identical changed pixel. `picture_change_rectangles.hpp` reads the existing
canonical Session reference/current picture and returns a bounded exact overlay.
No app, model, persistence, or process-law edits.

Each rectangle records a half-open extent and the ordered before/after colours.
Horizontal runs with one ordered colour-change pair are maximal within the
selected window; identical extents/pairs in consecutive rows merge vertically.
This is deterministic, not a minimum rectangle cover. Rectangles never overlap
and contain only changed coordinates. Independent per-window changed counts and
an ordered pair matrix partition adjacent windows exactly; gapped windows omit
unselected columns. Rectangular extents are local to each window. Up to three
ordered nonoverlapping windows are supported, full-grid [0,width) included.
Invalid, foreign-label, or mismatched snapshots and bad windows are refused.
The observer exposes actual committed-history count and pending-state presence;
it excludes provisional changes and does not mutate the Session. It describes
only these two colour snapshots, not intervening history or material identity.

Useful next engine-side seam (without changing the source here): consume
`observePictureChanges(s, windows)` for a highlight/value legend, preserving
the actual before/after cells, visual clipping and independent pending label.
Do not draw a whole-window fill or infer a physical feature from the rectangle
compression. Worst case is one rectangle per changed cell, so a display should
clip its rendering to the actual viewport.

## Native receipt

MSVC 19.44.35228 on isolated DevRig, standalone Process CMake target
`siftworks-plasma-picture-change-check`, Release / NMake Makefiles:
`ctest --test-dir <build> -R "^siftworks-plasma-picture-change$" --output-on-failure -V`.
All 66 inherited production C++/hpp raw Git blobs matched exact base before
build. First run: 55,744 checks, 1/1 CTest passed. Extended maximum-dimension
fixture: **317,890 checks**, 1/1 CTest passed, 0.26s test / 0.53s CTest wall
on this run (not production performance). The largest 512x512 alternating
colour fixture returns 262,144 distinct single-cell rectangles; the uniform
changed fixture reduces to precisely one rectangle. A small hand-counted 5x3
fixture verifies three rectangles with two different ordered pairs. All 512
binary change patterns on a 3x3 picture are reconstructed by independent
coverage and verified under one and partitioned windows. Matched foreign,
malformed, empty, negative, overlapping and out-of-bounds controls reject.

Actual existing canonical toy Session commit changes 130 colour cells,
represented by exactly nine rectangles, with provisional snapshots unchanged.
Save is byte-identical upon observation, reload restores the exact rectangle
list, reset yields an empty overlay. No physical measurements, Win32 or GPU
render claims; no full integrated CMake/CI matrix run. Registration is in the
process-owned CMakeLists and the specific standalone target was tested.