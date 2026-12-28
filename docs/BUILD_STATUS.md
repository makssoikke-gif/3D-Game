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
- Android Gradle/NDK project targeting arm64-v8a (Android API 26+).
- JNI lifecycle bridge for an Android SurfaceView.
- Vulkan instance creation, Android surface creation, and physical-device enumeration.
- GitHub Actions jobs for native CMake tests and Android debug APK assembly.
- Android debug APK is configured to be uploaded as the `PQG-debug-arm64` workflow artifact.

## Not implemented yet

- Vulkan physical-device selection, graphics/present queue setup, and logical device.
- Swapchain, render pass, graphics pipeline, shaders, and actual scene rendering.
- Terrain SDF/voxel reconciliation and surface meshing.
- Runtime terrain destruction and rigid-body solver.
- Voxel wood deformation integration and connected-cluster extraction.
- Tree and full biome generation.
- On-device profiling and physical-device APK validation.

## Verification policy

A configured workflow is not proof of a successful build. Do not call the Android build tested until the GitHub Actions Android job completes successfully and the resulting APK artifact is available. Device installation and runtime checks are a separate milestone.
