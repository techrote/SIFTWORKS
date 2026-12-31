# Independent Stage G / NanoCVD QA witness - 2026-12-31

Base: bd834edd46f6d6681273957f65ebb6e8e4b20ee8 (PR #1). All 49 existing plasma source-tree blobs compared byte-for-byte by Git blob hash before building a separate checkout. The independent additions are one witness, one CMake test registration, and this receipt. No process, model, application, or canonical-mode code was modified.

## What the witness establishes

plasma/qa/beam_sparse_donor.cpp exercises a 7x6 asymmetric fictional lattice, distinct from the Stage G primary fixture. A single active donor column exposes exact tilted side-contact ordering: a mask prevents deposition and protects the deeper specimen; removal or transfer on the open counterpart modifies only the expected cell. Reflection with signed tilt preserves the mirrored section and ledger. A boundary miss and reversed sample orientation consume the actual donor packet without producing film. Existing film and unrelated damage are preserved.

Two sparse donor packets and fourteen source packets exercise source-off cursor retention, target-off source consumption, exact two-cell growth, exhausted donor behaviour, per-packet conservation and step partition equivalence. A zero-donor run with 4,103 source units crosses the existing per-call bound of 4,096 and exhausts the source without inventing any film. Invalid tilt leaves section and ledger unchanged.

A separate canonical NanoCVD witness replaces a grown seeded specimen with a same-shape unseeded specimen: no old owners survive, the stock and tick reset, emitted inventory cannot become film without seeds, and save/reopen preserves that state. Selecting the seeded specimen again produces the same saved state as a fresh independent session. This covers specimen replacement rather than re-testing the prior copy-lifetime defect.

## Actual qualification

- Existing candidate's [Plasma CPU model checks, run 52876569468](https://github.com/techrote/SIFTWORKS/actions/runs/52876569468) passed Windows and Ubuntu at the exact base. The separate old [Split Hopper host checks, run 52876569365](https://github.com/techrote/SIFTWORKS/actions/runs/52876569365) passed but are not plasma evidence.
- Separate Win64 MSVC 17.14 Release build of the exact base plus this witness: focused CTest passed; direct witness reported 35 checks PASS.
- Full local build and CTest: 18/18 tests passed, 5.68 s test duration. This includes Stage G primary, new sparse donor witness, canonical Nano, deposition, damage, session and cross-stage witnesses.
- Built QA executable SHA-256: e78a859c856e4c1354373822c0137af12479dc71a5dfc6018bcc2c84d8140ab3.
- The additive patch still requires hosted CI on its own resulting commit. No hosted qualification claim is made for the unpushed patch.

These checks are of dimensionless, fictional lattice models and game/session bookkeeping. They do not establish a physical fabrication result, calibrated process parameters, real recipe, control integration, or hardware behaviour. Stage G remains standalone; its existence is not evidence of an additional canonical mode.

Reproduction from repository root (CPU-only):

    cmake -S plasma -B build-qa
    cmake --build build-qa --config Release
    ctest --test-dir build-qa -C Release --output-on-failure
