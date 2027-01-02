# Virtual workflow void-access census

The existing H/I `measureWorkflow` returns an additional `voidAccess` measurement alongside the established material/face/origin counters. It describes three exact, already-committed palette pictures (original, preparation checkpoint, final coating picture), not a predictive model or process control.

- Orthogonal Empty paths connect to the top image edge. Compute connectivity across the whole image; count only coordinates belonging to each measurement window.
- Count open and enclosed Empty cells in each of the three snapshots.
- Distinguish filled cells from retained Empty cells that lose access after a colour addition. Distinguish the latter's provenance: originally open, originally enclosed then opened, or newly emptied then closed.
- Existing full-picture compatibility and monotonic change checks still reject an incompatible third image even outside selected windows. No new geometry mutation, settings, units, calibration, physical interpretation or serialization.

The hand-checkable two-chamber picture yields 19 prep-open cells, two open cells filled, ten final-open, seven closed-but-empty; one other Empty cell was always enclosed. Of the seven newly closed cells, two were previously enclosed, one was newly emptied, four were previously open. A second witness excludes the sealing coordinate from its selected window while retaining the actual cavity classification. The unchanged-coating control has zero newly closed and zero filled cells. An incompatible third image is rejected.

The real canonical saved gallery sequence also completes with 62 committed film cells and zero newly closed Empty cells; the measurement agrees with actual committed film counts, is nonmutating, and is identical after exact save/reopen. This run demonstrates no closure in the canonical trial; the positive closure evidence is a separate constructed picture, not a claimed simulation outcome.

Focused GCC C++20 -O1 native compilation of the canonical model/processes/examples plus witness; **43 checks twice**, identical output, both exit zero. CTest registration is provided. The Win32 presentation does not yet display these new counters; no GUI/full CMake/CI/hardware claim is made. The next engine lane can expose this additive regional census in the existing workflow detail/report without introducing a separate model.

```sh
g++ -std=c++20 -O1 -I plasma plasma/processes/tests/workflow_void_access_witness.cpp plasma/model/lab.cpp plasma/processes/*.cpp plasma/examples/*.cpp -o /tmp/siftwork-void
/tmp/siftwork-void
```
