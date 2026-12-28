# PQG development roadmap

## Current source milestone

Portable C++20 foundation, deterministic seed RNG, sparse 8³ voxel bricks, SDF primitives, deterministic terrain column sampling, and a basic edit journal.

## Next implementation milestones

1. SDF/voxel reconciliation and terrain surface extraction.
2. Connected-component analysis for detachable terrain fragments.
3. Voxel wood bonds, damage propagation, and cluster splitting.
4. Save serialization and replay tests.
5. Android NDK Activity + Vulkan instance/device/swapchain.
6. Render a seeded terrain test scene on Android.
7. Device profiling, memory budgets, and adaptive simulation detail.

## Engineering constraints

- Never allocate a dense full-world voxel array.
- Do not create one rigid body per voxel.
- Keep material fusion distinct from physical contact/anchoring.
- Keep simulation state independent of render meshes.
- Treat generator and save schema versions as compatibility contracts.
- Benchmark on the minimum target device before increasing detail.
