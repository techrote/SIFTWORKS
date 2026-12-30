# Build and engineering reference

Base: Granularity-Hyper commit `cbdf62260417525539e553c23d2a40378c68aca9`. The game is a separate launch mode in the original Windows C++20 viewer. Consult the [upstream build guide](SOURCE.txt) and [artist guide](START.md).

## Windows x64

Install VS 2022 with Desktop development with C++ and Windows SDK, CMake 3.29+, Ninja, CUDA Toolkit 13.2, Vulkan SDK with `glslc` and a compatible current driver. Pin the public Git submodules from this repository:

```powershell
git clone --recurse-submodules https://github.com/techrote/SIFTWORKS.git
cd SIFTWORKS
```

Upstream `build.bat` defaults to SM 89. **Use SM 75 for DevRig's GTX 1650 Super**, not the raw default. From a VS x64 developer shell with the correct SDKs available:

```powershell
cmake -S . -B build-siftworks-sm75 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl -DCMAKE_CUDA_ARCHITECTURES=75
cmake --build build-siftworks-sm75 --target sand-sim siftworks-check siftworks-native
.\build-siftworks-sm75\bin\sand-sim.exe --siftworks 1
```

If CMake selects the wrong compiler, explicitly point `CMAKE_CUDA_COMPILER` to CUDA 13.2's `nvcc.exe` in a fresh build folder. AMD is separate via upstream HIP SDK/ROCm and [SOURCE.txt](SOURCE.txt); no verified CPU or browser fallback. Blender is optional and not part of this game loop.

## Explore first

| Area | Native baseline | Proposed work |
| --- | --- | --- |
| Sim state | `src/sim.h`: step, reset, snapshots and stable IDs | Receiver dwell, mass accounting and game reset semantics |
| Materials | `Material`, `constitutive.h`, `solids.cuh` | Station recipes as measurable physical outcomes |
| Motion | `colliders.cuh`, `mesh.cpp`, poses/deformation, grips and collider impulse readback | Prove live gate/chute motion; clips are not interactive actuation |
| Fracture | `fracture_test.cpp`, `SimEvent`, broken-link observations | Prove a crusher's output feeds the next machine |
| Presentation | `main.cpp`, `renderer.cpp`, `ui.cpp`, `scene.cpp`, `upres.cpp` | Game camera and controls, with no visual-only stock credited |
| Projects | `project.cpp`, `state_io.h`, timeline | Versioned game layouts and clean retry; editor scrub is not live branching |

After a full native build, run `ctest --test-dir build-siftworks-sm75 -N` and select only relevant checks, e.g. `ctest --test-dir build-siftworks-sm75 -R "colliders|identity|advanced-materials" --output-on-failure`. Record exact source, GPU, stock size, resolution, frame/step timings and the observed result. Separate solver tests, scripted native input and actual hands-on results. Keep source/test assets and sanitized observations, not user profiles, generated caches or private files.

## Split Hopper checks

```powershell
ctest --test-dir build-siftworks-sm75 -R "^siftworks-host$" --output-on-failure
.\build-siftworks-sm75\bin\siftworks-native.exe
```

The second command uses a real CUDA/HIP device without a Vulkan window. It measures closed-gate retention, independently actuated feed, opposing chute directions, both-charge completion and actual reset. These are checks **to run**, not device results. The working order is West and gate 1, settle; close gate 1, move East and open gate 2. A short settle before gate movement minimizes change to the initial charge. In the rendered mode also try an intentionally wrong turn, pause mid-flow and retry to the exact starting charge.

A Windows compiler/GPU is unnecessary for the portable checks:
```sh
g++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic src/siftworks_test.cpp -o /tmp/siftworks-check
/tmp/siftworks-check
g++ -std=c++20 -Wall -Wextra -Werror -pedantic -fsyntax-only src/siftworks_gpu.cpp
```
These commands test room construction and sample classification; they cannot establish that stock flows through the designed hardware.
