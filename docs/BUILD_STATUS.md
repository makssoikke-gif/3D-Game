# Build status

## Implemented in source

- C++20 portable core and CMake project.
- Deterministic SplitMix64 seed generator.
- Sparse 8×8×8 voxel bricks with correct negative-coordinate addressing.
- SDF sphere/box primitives and smooth union.
- Deterministic terrain column sampling.
- Material property data model.
- Voxel wood node/bond data model with accumulated damage and breakage.
- Terrain fragment lifecycle and compatible-fusion predicate.
- Versioned little-endian save journal codec with validation.
- Android Gradle/NDK project scaffold targeting arm64-v8a.
- Initial Vulkan instance bootstrap and physical-device enumeration.
- GitHub Actions workflow for native CMake build and tests.

## Not implemented yet

- Terrain SDF/voxel reconciliation and surface meshing.
- Runtime terrain destruction and rigid-body solver.
- Voxel wood deformation integration and connected-cluster extraction.
- Tree and full biome generation.
- Vulkan Android surface, swapchain, graphics pipeline and actual scene rendering.
- On-device profiling and APK validation.

A successful native CI run and an Android APK build are required before calling this a tested Android build.
