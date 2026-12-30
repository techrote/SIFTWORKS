# SIFTWORKS

**A 3D granular factory puzzle.** Route real heaps of grit through gates, moving chutes and flexible catchers. A factory diagram can't tell you whether damp feed will bridge the hopper, whether a screen will clog, or whether the last handful will miss the receiving tray. Watch the material, then adjust the machine.

**Status:** The first Split Hopper game mode is in source. Portable host tests pass; the CUDA/HIP and Vulkan playthrough remains to be qualified. The original simulator is unchanged in its default launch mode. An upstream download is not a SIFTWORKS build.

## First playable: The Split Hopper

You get **2,925 citron sand and 2,925 cobalt grit particles**, held behind two independent gates. Citrons go west, cobalt goes east. Set the chute angle before opening a gate, watch the heap, then change the angle for the next charge. The gates and chute move native collision grains on existing kinematic grips. They are not dynamically driven by the sand.

- **Q / W / E**: tilt west, level, tilt east. **1 / 2**: toggle a gate, or use the sliders for a partial opening.
- Right-drag to orbit, scroll to zoom, **Space** to pause, **R** to retry.
- Deliver 82% of each charge to its own receiver within 42 simulated seconds, with at most 10% of either charge in the wrong bin. A grain counts only after it sits in a receiver at low speed for 0.30 seconds of consecutive samples. The HUD tracks remaining, misrouted and spilled material separately.

After compiling, run `sand-sim.exe --siftworks 1`. The default executable invocation still starts the Granularity editor.

Expand into real production: distinct material behavior, separation, compliant catchers and staged buffers. A crusher earns its place only when genuinely broken feedstock can run through the next station. No timer grants product, and decorative particles don't count.

- [Game design and milestones](docs/SIFTWORKS-ROADMAP.md)
- [Build and engine reference](docs/SIFTWORKS-BUILD.md)
- [Development journal](docs/SIFTWORKS-JOURNAL.md)
- [Original Granularity README](GRANULARITY.md) and [artist guide](docs/START.md)

Seeded from [techrote/Granularity-Hyper](https://github.com/techrote/Granularity-Hyper/tree/cbdf62260417525539e553c23d2a40378c68aca9), itself based on [Granularity by msa206](https://github.com/msa206/Granularity). Original authorship and history are retained. See [GPL-3.0-only](LICENSE), the [limited linking permission](LICENSING.md), [third-party notices](THIRD_PARTY.txt) and [example asset terms](examples/CC0-1.0.txt).
