# Stage G: canonical virtual beam modes (engine integration, 2026-12-31)
 
Base: 20d70659edee35f39fccaace77b4537f593213d5. Reuses independent Stage G BeamExchange and masked InP terrace; preserves A-F models and QA. All eleven named process modes have an operable shared session (plus reference/contrast controls).
 
## Operator walkthrough
- Choose **Beam terrace** / console `beam`: fresh illustrative 24x20 sample.
- Select **IBE removal** / `ibe` for actual protected-mask-aware solid removal, or **IBD transfer** / `ibd` for Film deposited from a finite donor separate from sample geometry.
- Source slider is integer cell-packet activity, not a machine setting. Zero emits nothing. Aim slider partitions target-off (<25), wall-facing (25-49) and sample-facing (50+). Signed lattice tilt is five bins (-2 to +2) across spread slider. For removal the donor control has no role; wall-facing prevents removal. These are abstract cell models, not recipes or physical calibration.
- Step/run changes actual shared material cells; chamber ledger separates issued, shadow blocked, wall, escaped, donor released/off/empty, placed or removed. Source stock and donor inventory are independently finite; reset restores both.
- Save/reopen persists the active mode and normalized controls; beam history records the encoded aim, donor state, tilt and emitted count. It reconstructs the separate source/target ledger and sample geometry from the same canonical history and rejects disagreement. After emitting, switching to a dissimilar mode requires reset (save first), preventing silent loss of donor history; switch freely in a fresh compatible terrace. Non-beam modes retain their existing rules.
- No external equipment, calibration, process recipes, physical units, GPU or Main-PC claims.
 
## Engineering journal
BeamExchange remains the single implementation of the model. New canonical Lab transaction validates only legal cell transitions and conserved packet totals, and updates ordinary Lab counters as well as recording beam-specific state. Lab snapshot version 5 and session version 6 are additive; earlier versions keep their existing number of controls and formats. A beam snapshot requires the session wrapper to recover donor history.
 
The first build reached all pre-existing tests but CMake regeneration during build (new witness added) left the new executable missing. Final run is performed after a clean configure and all targets built. Integrated beam witness checks actual removal/deposition, source/target-off, wall, shadow, signed aim, conservation, continuation, and reset-gated transition.
 
Remaining H/I: broader comparative exhibit polish and independent verification, any roadmap-bounded Stage H/I deliverables not established by this integration. No claims of calibrated process accuracy or actual tool control.
