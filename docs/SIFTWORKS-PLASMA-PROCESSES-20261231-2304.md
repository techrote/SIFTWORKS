# Process laboratory checkpoint - 2026-12-31 23:04 UTC

Exact draft #3 starting point: 7706441121270976f5280d1e43d37c73a60e789e. Fresh Picture now has draft-local Undo/Redo in the engine. This separate process-example increment supplies a read-only **fictional palette-edit observation**, without changing those controls, the live Session, saved state, geometry engine, process laws, settings, or equipment.

## Observation and optional viewer handoff
A restored pixel and an untouched pixel look identical in a final drawing. The new examples::observePictureEdits(source, strokes) reports original and final palette colour, number of covering stroke footprints, exact colour matches, number of actual colour changes, and a one-based label for the last actual change (0 = never changed). Same-colour writes do not claim credit; mirrored overlap counts once; a matched filter sees the preceding draft. The aggregate untouched / covered-but-unchanged / restored / net-changed categories partition the image. Overwritten is a separate overlapping census of pixels with two or more actual colour changes. A viewer can offer a colour-coded optional overlay with these counts, especially useful to understand why an edit appears to do nothing or disappears after another stroke. Do not imply physical material transport, history, performance, manufacturing or calibration. This is not a second undo engine or persistent model: it observes the ordered stroke list and returns a derived picture. The existing explicit accept/cancel and reference checks remain authoritative.

Invalid source, any severity plane, invalid later stroke, or too many strokes refuse before constructing output; no clipping or mutation. The existing bounded integer stencil geometry and palette are reused. The witness compares against the canonical preview's exact ordered prefixes, not another draft implementation. It independently counts coordinate changes via successive canonical pictures, compares footprint/match flags, final palette and aggregate partitions, and includes an exact small hand chart distinguishing restored, overwritten, filtered and untouched cells.

## Native evidence
DevRig MSVC 2022 BuildTools 17.14.40, x64 C++20 /O2 /MT: **290 focused checks passed** in the actual compiled CPU witness. Hand chart: three untouched, three covered-but-unchanged, one restored, one net change, and two overwritten. Mirrored centre counts once. At the exact 64-stroke bound, the selected coordinate changes 64 times, records index 64 and restores its original colour; invalid late width, invalid enum, any severity plane, and 65 strokes refuse. A distinct mixed ellipse/diamond/rectangle specimen is matched coordinate-by-coordinate to the existing canonical prefixes. Empty input remains identical. Source stays immutable. Existing unchanged whole suite intentionally not rerun. No app or GUI/GPU claim, no physical process recipes or optimization.

Reproduce in normal x64 Visual Studio Developer Command Prompt:
    cl /nologo /EHsc /std:c++20 /O2 /MT /utf-8 /Iplasma plasma\model\lab.cpp plasma\processes\*.cpp plasma\examples\*.cpp plasma\processes\tests\picture_edit_observation_witness.cpp /Fe:picture-edit-witness.exe
    picture-edit-witness.exe

Registered in the process-specific CMake test list; native direct build is the actual witness, not evidence of a full CMake/CI or GUI run.
