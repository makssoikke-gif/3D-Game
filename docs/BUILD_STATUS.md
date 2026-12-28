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
- Vulkan instance, Android surface, physical-device and graphics/present queue selection.
- Vulkan logical device with swapchain, image views, depth buffer, render pass, graphics pipeline and frame synchronization.
- Runtime GLSL-to-SPIR-V shader compilation and embedding in the native library.
- Animated first 3D preview scene: sky clear, green ground plane, four stylized voxel trees and a rotating stone sample.
- GitHub Actions jobs for native CMake tests and Android debug APK assembly.

## Not implemented yet

- Touch camera controls and player movement.
- Procedural terrain generation rendered into the Vulkan scene.
- Tree meshes generated from the voxel vegetation system.
- Terrain SDF/voxel reconciliation and surface meshing.
- Runtime terrain destruction and rigid-body solver.
- Voxel wood deformation integration and connected-cluster extraction.
- Full biome generation, foliage variation, lighting and shadows.
- On-device profiling and physical-device APK validation.

## Verification status

The first Vulkan scene and shader build pipeline are committed, but the latest Android build must complete successfully before an APK is distributed. GitHub Actions build success proves compilation and packaging only; installation and runtime rendering still need to be checked on a physical Android device.
