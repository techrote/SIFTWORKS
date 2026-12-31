# Stage H: canonical toy field coupling, 2026-12-31

This is a fictional, dimensionless software teaching/game model. The field shapes, cell counts, controls and angular lobes do not represent actual tools, recipes, calibration or measured flux.

## Delivered

- Broad dome, flat plate, diffuse cloud and directed spot now change the actual launch columns and coarse direction of canonical transport, rather than simply decorating the chamber. The field is optional and off by default. The process lane disk remains untouched; the app projects its retained three-direction weights onto the section, conserving every integer weight.
- The canonical packet budget and material acceptance laws stay unchanged when a nonzero field is selected. Source minus sink equals retained on the separate field ledger; these are weights, not packet inventory. A completely dark field has no emission or history mutation. Existing packet inventory still tracks acceptance, blocking, rejection and escape.
- Reference etch/film, named ICP/RIE/PE and continuous PECVD/ICPCVD work with the field. Specialized staged, polishing, growth and beam modes remain available via the unchanged field-off laws. No claim of physical process equivalence or 3-D feature transport: the disk is projected along one axis.
- The projection is built once per authored field or specimen, not via per-pixel linear featureSample lookups. The model builds a compact cumulative distribution at the start of a step and binary-selects the launch column/lobe per packet. The legacy off path retains draw order and save wrapper v1-v6. The field-enabled v7 wrapper stores the authored field values; geometry, RNG and ledger remain in the existing model snapshot. Reset then select/change field; changing it after emitted history is refused. Fresh beam/nano specimens automatically return to their own specialized field-off modes.
- Console: field off, field dome, field plate, field cloud, field spot. An optional eight-value suffix gives fictional radius, source x/y, sink x/y, source/sink and spread weights. wafer shows the actual disk and all projected column L/N/R weights; normal status includes disk source/sink/retained, angular sums, relative band means and independent geometry ledger.
- Native Windows: choose a family in the new dedicated row. Click a disk site to move the source, Shift-click to place an illustrative sink, Ctrl-click to turn sink off; reset first for changes. Gold and magenta site markers identify the authored positions. Save/Open carries the field with the actual material history. Other numeric field parameters can be authored in the console then opened in the native application.
- Retained weight controls launch distribution and coarse direction; area-averaged field intensity does not silently rescale the finite packet budget. This is a limitation and an explicit useful comparison control. Future Stage I work should prioritize feature-aware local witnesses, user-facing matched contrast presets and clearer per-region material readouts rather than equating this toy to measured transport.

## Native CPU-only qualification

MSVC 19.44 / Release x64 isolated DevRig: complete 22/22 CTest suite green, including independent Stage H 80 configurations, 84,080 sites, 1,443,728 assertions. Canonical session witness verifies integer weight conservation, dark no-op, actual distinct geometry, field-off byte equality, guards, exact save/reopen and ten further matched deterministic steps; sealed control remains balanced. Seven matched mirrored-source/sink experiments use the same seed and numerical emission count per pair:

| mode | left/right accepted | emitted each |
|---|---:|---:|
| Reference etch | 133/199 | 1008 |
| ICP-RIE | 301/378 | 1512 |
| RIE | 251/362 | 1512 |
| PE | 113/148 | 1512 |
| Reference film | 724/705 | 1008 |
| PECVD | 712/673 | 1008 |
| ICPCVD | 657/672 | 1008 |

Every pair produced distinct actual sections and balanced stock. Native --witness returned 0 and produced two 1200x760 GDI contrast captures from actual shared Actions/Session and an authored v7 reopen. CLI also authored a field, displayed actual site and column weights, ran 12 steps, saved, reopened, ran 12 more, reset and disabled the field. No foreground desktop, GPU or real tool used. Native visual captures are local qualification receipts, not release assets.
