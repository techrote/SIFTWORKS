# Stage H qualification - independent educational disk and site diagnostics

Base: SIFTWORKS draft #1 at 65123cddc14830eda5b0835f77453564a483de59. Process files copied byte-for-byte: chamber_field.cpp 6807bf79832c7b29607607233e1930a896060cc1, chamber_field.hpp bf2056990c048e27c857d05a5a2f09fcbe32ae8f. No engine, process family, Lab, UI or shared CMake changed.

The Stage H field is an invented normalized teaching/game drawing-grid model, not a real wafer/reactor prediction, equipment recipe, control system, or physical calibration. Counts below are synthetic display/accounting tokens; field values must not be interpreted as real material flux or settings.

## Independent native receipt

DevRig MSVC 19.44.35228.0 x64, Release, CPU-only, no foreground or GPU. Built `plasma/qa/stage_h_field_qa.cpp` plus exact `plasma/processes/chamber_field.cpp`. All 80 audited configurations, 84,080 inspected sites and 1,443,728 explicit assertions passed (exit 0). Four drawing radii 4/7/16/32 gave 49/149/797/3209 unique grid sites respectively, each for all four qualitative families. Cases exercise displaced source and sink, 0/51/100 sink slider controls, source off, and source/sink on opposite disk boundaries. Matched comparisons show source ledger invariant under sink-only changes and per-site sink monotonic. Maximum sink at its own site produces zero retained tokens and valid zero conditional direction fractions, even while the rest of the field is lit. Exact spec-copy reconstruction gives identical integer sites/direction counts. X reflection with both offsets reflected preserves each site's source/sink/retained counts and swaps left/right bins exactly. Invalid family, radius, slider and offsets (including integer extremes), outside-disc coordinate reads, and invalid band reads reject.

An independent complete lattice census checks unique row-major coverage, radial classification by distance, recomputed bands and global ledgers. For each site, exact reference counts reconstruct featureSample source/sink/retained shares, relative intensity and conditional arrival fractions. Actual integrated angular fraction equals the retained-share-weighted sum over site-local fractions (not an unweighted average). Site-weighted relative intensity and band-means reconstruct the whole-disk mean. The independently sampled diagnostic calculation is more expansive than the process lane's 441-site witness.

## Integration readiness / limits

This witness is intentionally against the standalone field, not the not-yet-landed canonical consumer. Test ready to be registered by engine owner (or root) below; independent session persistence/restart and UI-vs-CLI map parity still need qualification against actual saved canonical state.

```cmake
add_executable(siftworks-plasma-stage-h-qa qa/stage_h_field_qa.cpp)
target_link_libraries(siftworks-plasma-stage-h-qa PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-stage-h-qa COMMAND siftworks-plasma-stage-h-qa)
```

Prefer deriving one read-only sampled Field on a validated spec update, not every frame; initial site map can iterate row-major site records. Current featureSample lookup is a linear search, so avoid invoking it for every drawn pixel or tick. Selected visible lattice sites should expose retained intensity and the local conditional fractions. A dark selected site should show exactly zero values, while disk and band charts use correct site-weighted means. Don't silently apply field values as rates to the existing process; preserve neutral/off behavior and accounting with explicit virtual opt-in. Source/spec state must be serialized/versioned explicitly if saved by the application, reject invalid settings, and regenerate the field from spec on reload. This QA establishes deterministic field reconstruction only (not actual application persistence or UI/CLI parity). Next qualification: apply this same witness to the new integrated consumer, prove off-state identity and fresh-spec save/reopen and diagnostic consistency, without retesting every previous process unnecessarily.
