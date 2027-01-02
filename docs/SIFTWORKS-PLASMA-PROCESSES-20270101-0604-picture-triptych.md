# Picture triptych: sampled palette recurrence

This independent CPU feature compares three explicitly supplied, compatible fictional pictures at identical integer coordinates. It distinguishes same colour at all three samples, first transition only, second transition only, returned colour, and three distinct sampled colours. Unlike endpoint-only net overlays, a returned colour is visible; unlike connected groups, no adjacency or topology is inferred. These are palette matches, not physical material continuity or process history. The severity plane is ignored, and no real-world fabrication parameters, control, process recipe or machine interface is introduced.

Regions count the given ordered nonoverlapping column windows. Gaps remain included in the full picture census. The API rejects incompatible shapes or specimen names, invalid sections and malformed windows. No Session mutation, canonical UI or persistence change.

DevRig MSVC 19.44 x64 /std:c++20 /O2 /W4: standalone native witness passed 1,044 checks (all 512 possible palette triples, independent set-cardinality oracle, reversal, gaps, invalid inputs, maximum 512x512 grid, no mutation). Existing warnings from unchanged Lab sources are not changed. The witness is also registered in Process CTest; full CTest and interactive UI are not rerun for this narrowly scoped diagnostic. No foreground computer use.
