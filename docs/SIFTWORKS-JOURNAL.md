# Development journal

## Seed checkpoint

- Donor `cbdf62260417525539e553c23d2a40378c68aca9`, with tracked source/history, upstream docs, license and notices retained.
- Concept: finite stock and legible granular machinery, with outcomes measured from actual particles.
- Seed adds plans only; a game binary, gameplay and device qualification are not claimed.
- Next: source-matched SM 75 build, then a physical gate/chute and settled receiver in one playable Split Hopper.

## Split Hopper native-source checkpoint

- Added a separate `--siftworks 1` viewer mode. It has two independently metered feed gates, three chute positions, visible actuator states, a three-quarter camera, native pause/retry and a live sorting panel.
- The room contains 17,366 simulated sphere samples, including 5,850 movable grains. All hardware is pinned except the three plates driven by native grips; the grain solver makes all flow and contacts. Actuation is kinematic, not two-way. Two different native friction and rolling settings are visible as citron and cobalt stock.
- Scores are derived only from low-frequency native snapshots with stable IDs, disjoint receiver volumes and a low-speed dwell. Missing/duplicate IDs invalidate a sample and clear its streak; a grain that leaves or is shaken loose no longer counts. The timer begins with gate actuation, not camera movement or setup.
- **Observed locally:** GCC C++20 portable checks passed for scene count/bounds, deterministic construction, materials and fixed/actuated assignments, control slew, identity guard, dwell, balanced acceptance, wrong-bin/spill/departure, deadline and clean retry. Native witness source passes host syntax checking. These are not CUDA or Vulkan observations.
- **Still unverified:** no SM75 native executable or DevRig playthrough yet. The native room witness is available but deliberately opt-in. First run it on a shared CUDA/Vulkan toolchain, then play the full positive and wrong-side cases and tune physical lips/slope/dwell if evidence requires it. Do not broaden to additional bays while that path is unproven. Retain the upstream editor and optional Blender tooling untouched.


## Standalone visible machine, 30 December 04:17 UTC

- Base was `6d87fdebcc5d07dd019cc1f9600b9d2bb02d9ba2`. The separate compact Windows front end links the real Granularity CUDA solver directly; no Vulkan SDK download, editor changes or synthetic stock. The same keyboard action handler services the witness and actual window. Both gate target and live physical grip travel are shown, with a 40% metering option, separate stock/settled/contamination/spill/moving counts, elapsed timer, quota bars, native pause/focus-loss and retry.
- DevRig GTX 1650 Super SM75, VS 2022, CUDA 12.8.93 and standalone CMake build passed. Actual final offscreen GDI capture & controller witness exit 0. At gate40%, opposite hopper held 2,925; pause preserved exact simulation tick and reset restored both full charges. Correct order met target at 912 simulation ticks (15.2 s): 2,909/2,556 settled vs 2,925 each, zero wrong, 15/13 spilled, zero bad particles. Wrong chute routed 2,909 citron grains into the East receiver while cobalt stayed at 2,925, zero bad particles. Full witness wall time 3.63 s is not a graphical FPS benchmark.
- First capture showed clipped bin floors and obscured amber stock. Revised actual projection reveals both charges and both complete receiver footprints, with a just-described cutaway that removes selected *visual* cast frame particles only, leaving all native collisions unchanged. Inspected actual start, partial-flow, successful and wrong-bin GDI captures at 1280x820. Full machine view and pause also captured; wrong counts are highlighted, not hidden by success thresholds.
- No default editor, native solver, recipe geometry, identity accounting, thresholds or successful snapshot definition changed. Physical actuation is still kinematic. Native viewer build and input-handler/render witness are real, but the OS window has not been driven manually and the original Vulkan and AMD modes have not been qualified here.
- **Next:** make a second genuinely different processing bay using physical metering, a buffer and timed valve transfer, not another copy of the same sorting room. Extend actual stock accounting to connect stages before building a large factory. Hands-on control feel and window presentation are still outstanding.
## Transfer Hall: real intermediate buffer and dispatch, 30 December 05:17 UTC

- F2 selects the second native machine in the standalone viewer; F1 returns to the preserved original Split Hopper; each starts paused with exactly 2,925 grains per material. Transfer Hall raises the sorting assembly over two separate physical sliding buffer floors (grips 3/4), cast uprights and lower dispatch trays. Use 1/2 or 3/4 to load the buffers at the appropriate chute tilt, let stock settle, close feeds, then use 5/6 independently to discharge. All stock paths use ordinary CUDA sphere contacts; no duplicate stock, teleportation, or simulated throughput counter.
- **Identity accounting:** only grains previously observed at low speed for >=0.30 s in the matching upper buffer can be credited in their final bin. A grain reaching a final bin without that evidence is counted as bypass, not fulfilment; a wrong bin remains contamination. Invalid/missing/duplicate readbacks invalidate interim provenance. The HUD reports buffer, wrong, held, moving, spill, bypass and actual/target feed/discharge. Existing 82% quota per material is unchanged; staged order has a 64 s production timer.
- Real DevRig CUDA 12.8.93 / GTX1650 Super SM75 / MSVC 19.44 witness exit 0. At t1836 both buffers contained 2,904/2,911 and zero credited final grains; actual bypass 3/1 and spills 18/13. West discharge at t2436 moved 2,904 to dispatch while cobalt stayed 2,911 in its closed buffer. Independent east discharge completed at t2520 with 2,904/2,480 accepted, zero contamination, 431 cobalt still moving, 18/13 spilled and 3/1 bypass; quota fulfilment is not total material settlement. All categories sum exactly to each finite 2,925 stock at each sampled witness checkpoint; zero nonfinite particles.
- Matched premature open west buffer: identical native controls routed 2,892 physically into the west dispatch bin but bypassed buffer dwell; zero credited, opposite hopper still full; failed at production deadline, t3912 total simulation ticks (includes setup). No bad particles. Reset and F1/F2 switch restored both independent scenes. Host accounting/physical grip contract passed on MSVC, including staged dwell and bypass. Native action-handler/offscreen GDI frames of genuine loaded buffer, separated west dispatch, fulfilled and failed reviewed; no claim of foreground keyboard play or full Vulkan/HIP qualification.
- First actual test revealed several grains pass around the upper receiver, even with discharge closed. Kept native losses visible and added identity provenance instead of increasing tolerance or silently scoring them. Supports and labelled buffer mechanisms improve physical readability. A few spill/bypass particles remain; this is intentional accounting, not perfect containment. Original editor and solver untouched.
- **Next:** a genuinely different downstream material-process station, e.g. native size-dependent sieve with finite reject receiver and a recoverable clog/backpressure mechanism. Avoid another simple drop gate. Actual foreground play and full Vulkan/HIP remain open.

## Next entry

- Player-visible effect and exact candidate:
- One real working case; one contrasting failure or control:
- GPU/native checks and visual status:
- Failure or surprise worth retaining:
- Next concrete dependency:
