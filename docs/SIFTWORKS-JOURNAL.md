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

## Next entry

- Player-visible effect and exact candidate:
- One real working case; one contrasting failure or control:
- GPU/native checks and visual status:
- Failure or surprise worth retaining:
- Next concrete dependency:
