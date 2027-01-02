# SIFTWORKS independent QA — 2026-12-31 18:34 UTC

Exact draft #3 `87cf6a179d5df126748e38cb451c77ebfed894ec`, tree `c0322521b4076e154bb87ecf4693529ac5c70969`. Fresh remote checkout. QA-only new `plasma/qa/chamber_field_input_qa.py` and this receipt; no app, model, process, CMake, CI or runtime edits. All coordinates and weights are fictional normalized drawing-laboratory state, not real equipment settings or calibrated physics.

## New independent question

The latest engine revision made the chamber card independently scrollable, including the toy-field drawing and its pointer hit region. The engine's 810 generic portable assertions prove viewport extents and clamping, not the actual Windows field hit/input branch or marker drawing. This independent test uses a fail-closed extraction of the exact current `fieldMap`, nested `WM_LBUTTONDOWN` field pointer branch, and source/sink marker lambda from `plasma/app/windows.cpp`. It compiles them against the actual canonical Session and model/process sources, with a minimal portable rectangle/point/fill shim. No statements are made about GDI rasterization, physical Win32 input, modal windows, DPI, foreground or hardware.

Across small/medium/large toy disks (radii 4, 12, 32), chamber heights 150/220/600 and top/intermediate/bottom scroll requests, the positive independent oracle uses the center of each explicitly painted logical cell; it then checks exact source location, preservation of the other marker, Shift-sink and Ctrl-sink-off. Diagonal outside-disk, clipped and rectangle exterior clicks must preserve the entire serialized Session. After one actual committed native software turn, every visible central-column pixel is exercised with attempted sink editing and verified against the complete pre-edit save.

## Results and actionable engine finding

Native cloud GCC C++20 **4,074 assertions and 118 visible fresh-cell edit arms passed the input/refusal contract**; the script's default mode reports a pre-existing marker-specific visual discrepancy. The hit geometry matches the painted logical cell and accepted input accurately, but **the marker's 2-pixel minimum expands outside that logical cell when the map uses 1 pixel per cell**. The exact source lambda paints width and height `std::max(2,unit)`, whereas the field cell itself is one pixel square. At compact heights with a radius-32 saved field this overdraws the neighboring coordinate; at the right disk edge it may draw outside the map. The extracted actual code produces 12 discrepant marker arms, 36 extra un-clipped rectangle pixels, 30 extras within the viewport clip and 10 visible pixels outside the map. This is a source-coupled pixel-rectangle proof, not a claim about user-visible GDI output.

Strict marker regression mode exits **2** with those exact metrics. An isolated candidate experiment changes only the extracted temporary lambda width/height to `unit,unit`, leaving the checkout's application source unchanged. The same strict test then passes with **4,062 assertions, 118 visible edit arms, zero overdraw and zero pixels outside the map**. (The 12 extra assertions in the original report correspond to classifying each overdraw case.) This is a display/input correspondence fix proposal for the engine lane, not a committed engine repair. A different marker glyph is fine if it clearly distinguishes its actual logical site and does not misrepresent its neighbors; choose after actual native visibility review.

Reproduce:
```sh
python3 plasma/qa/chamber_field_input_qa.py
python3 plasma/qa/chamber_field_input_qa.py --strict-marker  # expected exit 2 at current head
python3 plasma/qa/chamber_field_input_qa.py --strict-marker --candidate-exact-marker
```

Compiler invocation occurs in a fresh temporary directory; no toolchain bootstrap. No real Windows window or owner desktop has been seized. The native ordinary scroll buttons, wheel, pointer editing, modeless and modal UI paths, and actual DPI/minimum-window rendering remain separately outstanding. Next QA should exercise the real Windows app after an engine-owned repair, while retaining the 810 generic viewport checks and avoiding redundant canonical history/cache cases.
