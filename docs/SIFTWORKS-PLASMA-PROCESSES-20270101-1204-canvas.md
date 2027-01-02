# 1 January 2027 12:04 UTC — Fresh fictional palette canvas reframe

Exact cumulative draft #3 base `49acc2c79f7fc76f0329d84721092cb374aef07d`, tree `07e3b26ebe8112387d27f3ab8a5da5bec35248f3`. Process-owned fresh-picture authoring primitive, not a new live process, physics law or geometry interpretation.

The existing fresh authoring primitives cover stencil, clipboard, bucket and motif operations but cannot change the picture dimensions. `examples/fresh_picture_canvas.hpp` adds a dimension-bounded integer canvas frame expressed in the **old picture coordinates**. It can pad a gallery, crop empty margins, or preview a reviewed occupied-pixel crop. Negative origin adds space on that side; the old picture is copied at exact integer coordinates. It does not interpolate, scale, translate an active sample, or assume that a newly reframed sample behaves like the previous one.

- Preview reports the complete retained and discarded palette counts, transparent padding and occupied discarded count. The original picture is immutable. All retained plus discarded colours reconcile to the old census; padding accounts for the new census.
- Default acceptance refuses any occupied-pixel loss. Explicitly reviewed occupied crop requires the separate policy; acceptance recomputes from the exact same whole source. Out-of-bounds sizes, no overlap, invalid colour/source, any aligned severity plane (including zero), overflow-sized origins and invalid policy are refused.
- Only independent fresh reference import is supported. No live Session mutation, history reconstruction, source/sink ledger injection, or new saved schema. Preserve application-owned confirmation and live-work/sequence/pending guards. Potential app integration: optional fresh Canvas Bounds preview (old dimensions, new dimensions, signed origin, retained/discarded counts, prominent occupied-loss warning), then explicit confirm and canonical fresh import. Never apply to a changing Session. No physical units, fabrication geometry recommendations, calibration, actual chemistry or equipment.

## Actual focused qualification

Native GNU C++20 CPU directly linked to the full existing process/model implementation:

```sh
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Wno-error=unused-variable -Iplasma plasma/model/lab.cpp plasma/processes/*.cpp plasma/examples/*.cpp plasma/processes/tests/fresh_picture_canvas_witness.cpp -o sift-canvas
./sift-canvas
```

`Virtual fresh picture canvas PASS 26806 checks, 625 intersecting small frames, padded gallery 592 cells; ordinary committed toy edits 12.`

The 26,806 assertions include individual pixels, per-colour reconciliations and bounds checks, not 26,806 independent scenarios. A separate destination-order oracle covered every intersecting frame in the small 3×3 chart; exact hand-specified expansion/crop cases, malformed geometry, overflow, stale exact source/title and policy refusal passed. At maximum 512×512, shifting the framed chart by one row and column retained 261,121 occupied pixels and identified 1,023 discarded plus replacement empty-padding pixels; default acceptance refused.

The actual existing fresh layer gallery was expanded from 72×44 to 80×47, with 592 added Empty pixels and no loss of occupied colours. Canonical fresh reference import began with zero ledger/history; normalized ordinary toy operation performed 12 actual accepted changes and remained balanced. Save/reopen was byte-identical before operation, continuation identical after, and reset restored the expanded authored reference. This is evidence of the existing fictional engine's normal operation, not equivalence or optimization for real fabrication. Only the previously known unrelated nanogrowth unused-variable warning occurred. CMake registration is provided; Windows/GUI, CTest, GPU and physical work were not run.
