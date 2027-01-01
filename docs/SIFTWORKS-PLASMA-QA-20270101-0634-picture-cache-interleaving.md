# SIFTWORKS independent QA: interleaved picture-display caches

2027-01-01 06:34 lane. Exact draft #3 source `df6dabcbe842b4287a4778628182ad866f76a96b`.
This is software-only qualification of fictional palette-coordinate displays, not physical
measurements, equipment, fabrication recipes, or calibration.

## New independent witness

`plasma/qa/picture_cache_interleaved_qa.cpp` exercises the public app-facing read-only
Changes, Film and Paired Picture inspectors together, rather than retesting connected-component
segmentation or the latest triptych observer. It derives a direct per-cell change oracle,
independent reflected pair equality/changed flags, Film membership and clipped coordinate
tallies from the actual canonical before/live grids. It cross-checks these independent views
where their selected intervals overlap.

- Whole-window to gapped-window to whole-window edits retain the same committed Lab revision;
  only region-dependent view caches may rebuild. The pair's explicit reflected plan must
  remain unaffected. Rejected overlapping windows leave all saved bytes and cached content intact.
- Two separately reopened native sessions at the same tick and with the same original reference
  perform distinct ordinary fictional actions and produce different committed pictures. Alternating
  A/B/A, changing only A's windows, and switching through an exact reopened A must not leak
  another branch's classes, counts, hover coordinates, provenance or identity.
- Three actual provisional stages retain the original committed picture and reuse view geometry.
  Switching during a provisional state between that session and a separate fresh session refreshes
  the pending label correctly; advancing only the chosen native session commits once. Restoring the
  saved middle provisional state and resuming yields byte-identical final canonical save.
- Draw/inspection operations are nonmutating, and warm repaint must reuse all three caches without
  a redundant rebuild. The distinct view semantics are checked against direct palette data, not
  against another app observer as oracle.

## Evidence

Cloud GCC 14.2.0, C++20, `-O1`, compiled from 50 exact connector-fetched source/header files;
each local Git blob hash matched the immutable baseline. The standalone candidate ran twice:
**457,115 assertions, 26 actual inspections, both exit 0**, identical result line.
No production app, model, process, CMake, CI, or deployment changes. The first draft of the
fixture incorrectly attempted to copy the deliberately noncopyable Session; the fixture was
corrected to use supported exact save/reopen and ordinary window editing, not a production fix.

Reproduction from repository root:

```sh
g++ -std=c++20 -O1 -I plasma plasma/qa/picture_cache_interleaved_qa.cpp plasma/model/lab.cpp plasma/processes/*.cpp plasma/examples/*.cpp -o /tmp/sift-picture-cache-interleaved
/tmp/sift-picture-cache-interleaved
```

No Win32/GDI, foreground, GPU, hardware or physical outcome is claimed. This is a distinct
native CPU check. CTest registration remains an engine-lane integration decision. Next QA:
examine a changed ordinary native interaction or newly landed picture operation, not another
unchanged segmentation, cache matrix, or triptych sweep.
