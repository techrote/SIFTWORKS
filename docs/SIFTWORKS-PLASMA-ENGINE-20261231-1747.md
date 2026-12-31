# Engine checkpoint — 2026-12-31 17:47 UTC

Scope: native Chamber presentation, toy-lab only. Exact starting source 0cdae4bb8d191e57edae9bfe1951cf6031a689f1.

## Problem and correction

The prior chamber layout used the left/right specimen card height for all chamber modes. At a compact window, the DRIE, Nano, ALD and damage comparison readouts extended below their card (e.g. deep-etch last row reaches 313 pixels, while a frozen-workflow card can be about 180 pixels). Painting the report afterwards could obscure these diagnostic rows, and there was no way to reach them.

The native chamber card now has an independent, clipped vertical viewport with visible Up/Down buttons, percentage and mouse-wheel navigation only over the chamber. Content height is bounded per mode and nano site count; scroll is clamped on window resize; normal mode/sample/field changes, sequence mode advances and opening a saved session reset scroll. Clicks on a toy field use the exact scrolled map rectangle and are restricted to the visible clipped area. The footer consumes only chamber space; the simulation pane and report layout remain unchanged. No source, geometry, stock, scheduler, equipment, state serialization or process law changes.

## Evidence

G++ 14.2 C++20 direct host compile: 810 chamber viewport geometry assertions passed. Independent last-row bounds across all 16 modes, seven compact/large heights, both scroll ends, resize, footer bounds, field disk extents and nano-site count. Registered in plasma CMake. This is portable host geometry evidence, not a Windows GUI execution. Native Windows wheel/button/field click and DPI qualification remains outstanding; no compiler/Windows desktop used by this lane. Next qualification should include min-size and maximized windows, ALD pending phase, five-seed nano, deep mode, and field hit mapping after scrolling, plus exact saved-session comparison. No calibrated physical process values are introduced.
