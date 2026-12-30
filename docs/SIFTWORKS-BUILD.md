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

## Compact standalone Windows CUDA/GDI game

This target needs the ordinary x64 VS Developer Command Prompt, CMake 3.29+, Ninja, a compatible CUDA Toolkit and driver, but **no Vulkan SDK or submodule build**. It does not change the upstream editor. The target links the existing solver and scene code directly, renders real sampled particle positions and uses the very same sorting state and actuators as the source viewer mode. The offscreen witness exercises the same key handler and renderer as the interactive window.

From a configured developer shell (set the actual CUDA toolkit path, and choose the architecture for your GPU):

```powershell
cmake -S standalone -B build/siftworks-play -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CUDA_ARCHITECTURES=75 -DCUDAToolkit_ROOT=C:/path/to/CUDA
cmake --build build/siftworks-play
.\build\siftworks-play\siftworks-play.exe
```

Run the native offscreen verification from a disposable working folder:

```powershell
$exe = (Resolve-Path .\build\siftworks-play\siftworks-play.exe).Path
New-Item -ItemType Directory -Force build\visual-witness | Out-Null
Push-Location build\visual-witness
try { $p = Start-Process $exe -ArgumentList '--witness' -WindowStyle Hidden -PassThru -Wait; Get-Content sift-view-witness.txt; if ($p.ExitCode -ne 0) { throw "Witness failed $($p.ExitCode)" } } finally { Pop-Location }
```

The witness writes actual starting, partial-flow, paused, accepted-west, fulfilled, and contaminated East renders as BMPs and a text report. The native witness checks both finite charges and independent gates, a correct order, intentionally wrong amber routing, and reset. The stand-alone camera has a cutaway that suppresses only rendering selected cast frame grains, never stock, actuated plates or collisions; Tab shows the complete machine. No simulated or graphical frame rate claim is implied by offscreen witness runtime. Pause on focus loss prevents unattended live grain advancement.
## Transfer Hall native two-stage game

The standalone Windows viewer now offers F1 (original Split Hopper) and F2 (Transfer Hall; starts paused). Use existing chute/feed controls. Load each upper buffer and allow it to settle, close feed gates, then open 5 (west) and 6 (east) independently. The lower trays score only physical slow particles that previously settled in the matching upper buffer. Premature discharge creates a visible bypass count, cannot fulfill the order, and can fail the production deadline. The 64-second staged timer is separate from the original challenge. Press R for exact retry.

## Screen House native size separation

F3 starts the third machine paused. Open feeds with 1/2 (3/4 for metered flow); W levels the rack, Q rocks it slightly to disturb trapped fines, E tips it to dispatch the coarse fraction into the reject tray. Fines should visibly fall through the physical screen before tipping. The 64-second order requires 82% recovery of each finite charge with no more than 2% in the wrong tray; a live retained/racked counter and separate accepted/moving/spilled/wrong counts show whether the screen is ready to dump. The rack is kinematic, not dynamically driven by grains. No filter deletes, changes or reroutes particles according to type.

The rack consists of physical pinned spheres in 29 bars at 44 mm pitch, diameter 22 mm (nominal 22 mm aperture). Fine diameter is 16 mm and coarse diameter is 46 mm. Both have matching contact properties. Run the standalone viewer with `--sieve-witness` from a writable disposable directory; it writes six actual GDI frames and `sieve-witness.txt`, proving retained coarse, trapped fine recovery on rocking, correct size separation, and premature-dump contamination/deadline failure. See the journal for observations. Native CUDA backend is tested; this is not manual keyboard or Vulkan qualification.

For a real CUDA transfer witness, run the same standalone executable from writable scratch with \`--transfer-witness\` rather than \`--witness\`. It exercises real action handlers, physically staged feed/discharge, conservation, reset and F1/F2 switch, plus deliberate premature-discharge and deadline failure. It saves six actual 1280x900 GDI frames and \`sift-transfer.txt\`. The host test also checks per-ID buffer provenance; only native CUDA can establish actual grain transport. See the journal for exact observed results.

### Screen House eccentric drive

5 toggles gentle mode and 6 toggles boost; both command level screen and apply a 4 Hz elliptical travel to the actual pinned screen grips, not a visual animation. Gentle amplitudes are 10 mm lateral and 8 mm vertical; boost doubles both. W levels and disables the drive, E tilts and disables it, and strength ramps at 3 units/s. The HUD's resting rack counter deliberately excludes moving particles (especially all the bouncing coarse stock during boost). Wait for a settled reading before dumping; the action changes actual coarse contacts without sorting by type.

Run the standalone executable with --shake-witness to compare equal-time static and gentle screening, then boost, stop and dispatch. Actual GDI stills include the active boost and final segregated bins. This is scripted native simulation, not a claim of manual or Vulkan qualification. The other three witness flags remain available; no upstream editor behavior changes.

### Screen House rework batch

From F3, V starts a fresh optional rework batch; V again restores a fresh standard Screen House. The ordinary primary rack and feed are retained, raised above a second actual 22 mm-slotted rack, solid sliding shutter and lower fine catch. 7 toggles the shutter; 8 toggles a separate eccentric secondary rack (only drives with the shutter open). Stop the secondary drive with 8 so coarse stock can settle and the existing 82% / 2% quality order can finish. The particle count is unchanged. A fine must first have completed low-speed dwell in the upper wrong receiver, then independently dwell in the lower reclaim catch to earn credit. Direct lower catch arrivals are tracked as bypass; coarse entering it is wrong. The recovered counter is a subset of accepted fines; the original F3 mode is unchanged. The rework variant is intentionally a distinct machine configuration, not a mid-run scene swap. R restores full stock and closed shutter. `--reclaim-witness` generates four real before/after GDI frames and a conserved-stock receipt. No shader or native solver change.
