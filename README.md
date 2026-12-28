# PQG

PQG is an experimental Android-first 3D world simulation built around procedural terrain, hybrid SDF/voxel world data, destructible ground, and voxel-based tree physics.

## Current milestone: foundation (0.1)

This repository contains the first portable C++20 simulation foundation. The Android application shell and Vulkan renderer are planned next; this is not yet a buildable APK.

### Design targets

- First test area: 8 m × 8 m, approximately 50 m vertical space.
- Spatial cell size: 1 m.
- Hybrid terrain representation: SDF surface/shape data plus sparse voxel material data.
- Ground: hybrid destruction; detached connected regions become rigid-body candidates and may settle back into compatible terrain.
- Trees: voxel-based wood and foliage, grouped physical clusters, and breakable voxel bonds.
- Generation: deterministic seed plus versioned change journal.
- Initial performance target: stable 30 FPS on Snapdragon 7s Gen 2 / 8 GB RAM, to be measured rather than assumed.

## Build the portable core

Requires CMake 3.20+ and a C++20 compiler.

```sh
cmake -S . -B build -DPQG_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Android NDK integration, Vulkan rendering, terrain meshing, and runtime physics are not implemented yet.
See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the staged implementation plan.
