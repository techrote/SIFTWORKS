# SIFTWORKS

> **Active project direction (30 December 2026):** SIFTWORKS is pivoting to an Oxford Instruments-inspired semiconductor plasma wafer processing laboratory. Read the [active Epic 002](docs/SIFTWORKS-PLASMA-EPIC.md), [research reference](docs/SIFTWORKS-PLASMA-RESEARCH.md), [agent implementation guide](docs/SIFTWORKS-PLASMA-GUIDE.md) and [tracking issue #2](https://github.com/techrote/SIFTWORKS/issues/2). The separate CPU-only native Windows lab now exposes all eleven requested virtual process families, with real mutable numerical specimen state and a shared session; the working granular factory below remains unchanged. The owner activated [three coordinated hourly lanes](docs/SIFTWORKS-PLASMA-LANES.md).

## Scientific Plasma Lab (current product — qualitative numerical model)

Launch `siftworks-plasma.exe` after the separate CPU-only build. The **normal startup is the scientific dashboard**, with persistent Run/Step/Reset/Save/Open and five tabs: Specimens, Processes, Field, Diagnostics and Workflow. Select a tab to expose its existing controls; tab navigation does not change the specimen or model. F1 opens the scientific guide; F2 is optional section inspection, not the main workspace. Choose InP ridge, GaN/AlGaN layered mesa, or a sealed control. Compare the fixed reference with live, actually mutated cells. Select Cobra-inspired ICP-RIE, capacitive RIE, or upper-electrode PE; their distinct numerical laws and role sketches drive the next step. ICP has independent bias; RIE couples bias to discharge; PE has no independent wafer bias. Reference etch/film remain selectable on the same specimen. Click Run/Pause, Step, Reset or the active normalized bars; edit mask columns only in a fresh mesa. Save/Open preserves named mode, all mode knobs, actual geometry, stock, RNG and step history; older model-only snapshots open explicitly in reference mode. Hover the section for actual cell identity. Escape pauses, not exits. The standalone CLI also runs on Linux.

**SiC comparison:** choose SiC damaged, undamaged, or sealed. Ordinary SiC and Selective PPDE use the same illustrative transport and base acceptance; only the latter uses actual stored local severity preference. At a fresh reference, use +300 cells for an exact removal endpoint, then Reset and compare the other mode with the same seed. Source packets consumed, initial/live severity, damage depth bins, actual surface top range and material occupancy are measured from state. Damage overlay toggles between severity and material-only rendering. No-source or exhausted stock does not claim endpoint success. The model uses bounded educational severity, not calibrated damage depth or an equipment recipe.

```sh
cmake -S plasma -B build-plasma
cmake --build build-plasma --config Release
ctest --test-dir build-plasma -C Release --output-on-failure
```

The backend uses actual mutable grid occupancy, finite virtual inventories, seeded transport and explicit staged transactions, not Granularity sand. All controls and observables are fictional dimensionless numerical teaching quantities, not physical recipes, equipment settings or calibrated material predictions.

**Other laboratory exhibits:** Cyclic DRIE and its two contrast modes use the Si trenches reference; continuous PECVD and ICPCVD and cyclic ALD use the Coating reference; NanoCVD compares seeded and unseeded growth; IBE removal and IBD transfer use Beam terrace. All eleven named families select real canonical session behavior rather than cosmetic presets. Specialized histories can restrict mode changes: finish a pending cycle or save and reset when the app refuses, rather than silently replacing retained history.

**Compare and inspect:** optional Dome/Plate/Cloud/Spot toy fields actually vary canonical packet launch distributions for supported ordinary modes, with separate source/sink/retained weight accounting. Freeze after etch preserves an immutable etched snapshot for subsequent continuous film comparison; use the measurement layouts, region editing, detail and CSV report controls. Experiment card is advisory only; Coating observation and Activity chronicle show actual history, independently of selected mode. Compare saves reads two compatible saved endpoints and a common measurement layout without replacing the active session. See the [guide](docs/SIFTWORKS-PLASMA-GUIDE.md), [model contract](docs/SIFTWORKS-PLASMA-MODEL.md) and [engine journal](docs/SIFTWORKS-PLASMA-ENGINE-WIP.md).

**Previous baseline evaluator (31 December):** native Windows GUI and console are privately packaged from exact source `0673f29b6c83a1388be40149c8a7aa88fb0fddf8`. Hosted Windows and Ubuntu each passed 38 CTests; native Windows CLI checks 637/637 and offscreen GDI action witness exit 0. Ordinary foreground comparison file-picker, region/cancel and chronicle dialogs still need owner evaluation. Broader staged authoring, sample diversity and measured compute scaling remain open; no GPU acceleration or calibrated hardware prediction is claimed. Private corresponding-source evaluator only, not a public release.

**Current evaluator (1 January):** the [professional scientific dashboard](docs/SIFTWORKS-SCIENTIFIC-DASHBOARD-20270101.md) at `7eab69163f45b4aab4ce6ef4da2f41477f737211` passed 125/125 actual native startup, selectors, navigation and save/reopen checks in an isolated Windows session. All 64 earlier scientific controls remain accessible; simulation law and specimen examples are unchanged. The subsequent [independent QA witness](docs/SIFTWORKS-SCIENTIFIC-QA-20270101-1934.md) records a still-open locale/stream-format persistence issue. Neither test is an equipment calibration or proof of real-world predictive accuracy. The private evaluator is available for owner evaluation; public release and physical validation are not claimed.

## Legacy separately launched granular factory

**A 3D granular factory puzzle.** Route real heaps of grit through gates, moving chutes and flexible catchers. A factory diagram can't tell you whether damp feed will bridge the hopper, whether a screen will clog, or whether the last handful will miss the receiving tray. Watch the material, then adjust the machine.

**Status:** Split Hopper has a separate, playable Windows CUDA/GDI front end and the original optional Vulkan game mode. Actual SM75 CUDA sorting, native input-handler witness and GDI visual captures are qualified; hands-on keyboard play, the original Vulkan window and AMD/HIP remain unqualified. The original simulator is unchanged in its default launch mode.

## First playable: The Split Hopper

You get **2,925 citron sand and 2,925 cobalt grit particles**, held behind two independent gates. Citrons go west, cobalt goes east. Set the chute angle before opening a gate, watch the heap, then change the angle for the next charge. The gates and chute move native collision grains on existing kinematic grips. They are not dynamically driven by the sand.

- **Q / W / E**: tilt west, level, tilt east. **1 / 2**: toggle a gate, or use the sliders for a partial opening.
- Standalone Windows: **3 / 4** toggle a 40% metered gate, **Space** to start/pause, **Tab** switches a visible cutaway (render only) and full machine, **R** restores a paused empty receiver, **Esc** exits. Focus loss pauses. The original Vulkan mode uses right-drag orbit and scroll zoom.
- Deliver 82% of each charge to its own receiver within 42 simulated seconds, with at most 10% of either charge in the wrong bin. A grain counts only after it sits in a receiver at low speed for 0.30 seconds of consecutive samples. The HUD tracks remaining, misrouted and spilled material separately.

After compiling the compact dedicated target, run `build/siftworks-play/siftworks-play.exe`. An alternative is `sand-sim.exe --siftworks 1` after a full upstream Vulkan build. The default simulator executable invocation still starts the Granularity editor.

**F1 / F2 / F3** select Split Hopper, Transfer Hall, and Screen House in the standalone viewer. Screen House is a genuine size separator: 16 mm fines fall through a slotted rack that retains 46 mm grit. Open the mixed feeds, keep the screen level (W), then rock it (Q) to clear trapped fines and tip it (E) to dispatch the retained grit to the reject tray. The rack also has an eccentric drive: **5** toggles gentle shaking, **6** toggles boosted shaking, and **W** stops the drive and levels the rack. Wait for the grains to settle before tipping with E (which also disables the drive). The HUD separates resting rack stock from airborne/moving stock. Only actual settled product counts; premature tipping contaminates the rejects and can fail the order. The target is 82% recovery of each fraction with at most 2% misrouting.

**V** on Screen House selects a fresh rework batch (V again selects fresh standard Screen House). A second slotted rack and a moveable shutter sit beneath the coarse reject receiver. If an early primary dump contaminates the reject load, **7** opens the reclaim shutter, **8** toggles secondary shaking, and **8** again stops it so the coarse fraction can settle. Previously misrouted fines that actually settle in the lower catch are reclaimed toward the existing quality target. Direct bypass is not credited; no grains teleport or respawn.

Expand into real production: distinct material behavior, separation, compliant catchers and staged buffers. A crusher earns its place only when genuinely broken feedstock can run through the next station. No timer grants product, and decorative particles don't count.

- [Game design and milestones](docs/SIFTWORKS-ROADMAP.md)
- [Build and engine reference](docs/SIFTWORKS-BUILD.md)
- [Development journal](docs/SIFTWORKS-JOURNAL.md)
- [Original Granularity README](GRANULARITY.md) and [artist guide](docs/START.md)

Seeded from [techrote/Granularity-Hyper](https://github.com/techrote/Granularity-Hyper/tree/cbdf62260417525539e553c23d2a40378c68aca9), itself based on [Granularity by msa206](https://github.com/msa206/Granularity). Original authorship and history are retained. See [GPL-3.0-only](LICENSE), the [limited linking permission](LICENSING.md), [third-party notices](THIRD_PARTY.txt) and [example asset terms](examples/CC0-1.0.txt).
