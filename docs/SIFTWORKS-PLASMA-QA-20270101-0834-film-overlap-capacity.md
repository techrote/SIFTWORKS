# 2027-01-01 08:34 UTC — independent maximum-size fictional film-colour picture overlap QA

Exact cumulative draft #3 base `4f3867a0e68a9ed56b6d1738c2e588a2e1f05fbf`.
The new read-only overlap graph has an existing process-owned exhaustive small-grid
oracle and real saved snapshot witness. This QA does not repeat those. It exercises
the maximum legal 512×512 palette-picture size, where a dense all-pairs matrix
would be impractical, with an independent closed-form analytic oracle:

- Alternate full horizontal before and vertical after stripes: 256 nodes per side,
  65,536 distinct links; 65,536 each shared, before-only and after-only coordinates.
  Every one of the 65,536 sorted links is exactly one coordinate, each node has
  512 coordinates and 256 peers. Three asymmetric disjoint windows use global
  node IDs, count only their included columns and never bridge omitted columns.
- Identical checkerboards: 131,072 singleton patches on each side, all 131,072
  one-coordinate, one-peer identity links checked in row-major order.
- Complement checkerboards: 131,072 singleton patches per side with no shared
  coordinates or links; every node has exactly zero peers.
- Valid, distinct severity storage cannot change this palette-colour graph;
  invalid aligned severity and invalid window ranges refuse.

Exact 27 source Git blobs fetched and independently verified before compilation.
Linux Cloud CPU GCC 14.2, C++20 optimized warnings-as-errors: **475,674 checks PASS**.
One observed call each took 51 ms (stripes), 197 ms (checker identity), and 16 ms
(disjoint); variable shared Cloud CPU timings are observations, not guarantees.
No interpolated/real material, metrology, hardware, process recipe, equipment
control or ordinary native Windows/UI performance claim. This is a virtual grid
capacity witness. No production source changes. Engine owner can register
the focused QA in CMake separately where useful.

Reproduce from repository root:

```sh
g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror -I plasma \
  plasma/qa/film_overlap_capacity_qa.cpp plasma/model/lab.cpp -o /tmp/sift-film-capacity
/tmp/sift-film-capacity
```
