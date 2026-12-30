# SIFTWORKS legacy factory roadmap

> Historical plan and implementation foundation only. The owner pivoted future SIFTWORKS to the [Oxford-inspired plasma wafer lab epic](SIFTWORKS-PLASMA-EPIC.md) on 30 December 2026; legacy factory runtime and evidence remain unchanged.

## The point

There is a physical problem in plain sight: a pile arcs off the chute, slumps after a burst, or jams under a low gate. Predict what will happen, adjust a few meaningful controls, and learn from the next handful. The satisfaction is a cheap machine that works because the player understands the material. Use dressed steel, cast ribs, replaceable mesh, spill trays and warm work lights against the dark factory. Avoid busy signage, fake flows and interchangeable bays. Start with hand-authored rooms, not another VFX preset pack.

## 0. Establish the baseline

Build unmodified Granularity on DevRig for its actual GPU. Run a small native scene and trace live versus authored collider poses, stable particle IDs, native material IDs and readback. Start around 20k to 50k simulated grains per room as a measurement range, not a performance promise. Isolate build and GPU capture from player sessions, and distinguish actual build/results from inferred capability.

## 1. The Split Hopper

- Stock is finite and mechanically retained above a movable gate. One gate control and one swivelling chute control suffice. Show chute orientation, not a guaranteed trajectory.
- Use collision geometry for both motions; size the lips and travel so a visible miss is possible. Begin kinematic and do not claim that grain loads move the actuator.
- Frame gate, chute, both bins and spill tray in a legible three-quarter camera. Show required, settled, airborne/spill and remaining stock. Let failure explain what actually happened.
- Score native grain position, material and a short settled dwell in a receiver. Stable IDs prevent bounced particles from double counting. Track all stock including spills; do not use render upres. Equal-radius stock is enough for v1. Document and verify mass accounting before changing radii or density rules.
- Prove a real success, a plausible overflow or out-of-order release, and a quick reset. A sealed gate must hold stock. A late chute switch must change physical distribution, not a scripted outcome. Publish one directly launchable evaluation build when this loop works.

## 2. Give a second material a reason to exist

Contrast a free-flowing dry charge with higher rolling resistance or cohesive native stock. Give sticky feed a real reason to use a larger aperture, slower duty cycle or different tilt. A screen only counts as size separation if grain diameters and collider resolution actually allow sorting at play scale. If not, demonstrate a real rolling/friction separator and label it accurately. Try a deforming catch bag held by stock grips; contrast it with an open, rigid or ruptured receiver where the solver can prove the behavior. Each new room teaches a different reason to reconsider an operation, not simply a larger quota.

## 3. Intermediate stock and player-authored machines

Connect two stations using actual staged buffers and measured input. A controller can set mechanical actions but cannot conjure output. Sensors observe physical bin or hopper contents. Demonstrate a fast risky approach and deliberately stable flow. Probe a later crusher only if a moving jaw actually breaks bonded stock and the fragments can feed another station. Two-way force and recipe-level material conversion are experiments, not facts about the base. An editable station layout should produce different physical outcomes when the player moves a chute, changes a gate limit or moves an obstacle.

## 4. Finish the works

Polish a coherent progression of distinct production stations plus an editable setup. Make retry fast, preserve a clean restart and save layouts apart from reference scenes with versioned data. Start with legible world feedback; a compact HUD explains wins and failures. Deliver a portable Windows evaluator with source, build instructions and reproducible milestone checks. Keep Granularity's original editor, exports and examples independently functional.

## Engineering guardrails and delegation

- Particle data is authoritative. Visual upres, emitters for ambient decoration, cursor previews and elapsed time do not grant product.
- Begin with low-frequency bounded receiver snapshots where adequate; profile solve, render, readback and scoring separately. Don't stall every rendered frame for a whole-world copy. GPU reductions are a later option when a measured bottleneck warrants them.
- Use robust tolerances and dwell rather than asserting universal bitwise GPU determinism. Validate the stock mechanics with targeted existing tests; test player-facing changes through the new game entry point and one contrasting failure/reset.
- One internal implementor owns each productive scheduled wake. Read the live branch and journal, resume the isolated work, leave the largest coherent playable increment and an exact receipt, and verify publication to the tracked draft. Do not start duplicate workers on a live reservation. Avoid repeated route sweeps, unrelated changes and sprawling engine rewrites. Keep the game its own mode or entry point. Work through reversible blockers rather than waiting on an unrelated task.
