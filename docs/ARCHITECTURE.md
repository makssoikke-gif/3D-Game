# PQG architecture — foundation 0.1

## Accepted decisions

- World volume: hybrid SDF + sparse voxel material data.
- Terrain destruction: hybrid static terrain plus detached dynamic fragments.
- Tree simulation: voxel-based wood structure, grouped into physical clusters.
- Persistence: deterministic world seed plus versioned edits/change journal.
- First map target: 8 × 8 m, about 50 m vertical; base spatial cell: 1 m.

## Core ownership

The world model is authoritative. Physics changes world/voxel state; geometry is derived and rebuilt only in dirty regions. The renderer is never the source of truth for simulation.

### Terrain

SDF describes continuous terrain shape and cave boundaries. Sparse voxel bricks carry material IDs and local physical attributes where discrete edits and material boundaries are required. Empty bricks are not allocated. A future mesher will consume both representations using an explicit reconciliation rule.

A nominal 64-voxel-per-metre detail level is a local high-detail target, not a dense allocation requirement for the entire world.

### Trees

Wood and foliage are voxel materials. Adjacent wood voxels can have directional bonds with stiffness, tensile/shear limits, and accumulated damage. Connected voxel regions are grouped into physical clusters; a branch break splits clusters rather than creating one rigid body per voxel. Root-to-soil attachment is a separate anchoring relation, never material fusion.

### Terrain fragment lifecycle

STATIC → DETACHED → SETTLING → FUSED (only for compatible material and after stability checks).

### Deterministic generation and persistence

A save records the world seed, generator version, simulation/schema version, and a journal of edits. Generation must be deterministic for a fixed seed and generator version. Changes are replayed over generated baseline data. Schema migrations are required when formats change.

## Runtime scheduling

- Fixed-step physics, initially targeted at 60 Hz.
- Rendering runs independently and interpolates simulation state.
- Jobs operate on immutable snapshots or explicitly owned regions.
- Dirty-region queues schedule remeshing.
- Distant/inactive vegetation uses cheaper representations.
- Performance targets are validated on physical Android devices.

## Milestones

1. Portable C++20 core and deterministic tests.
2. Android NDK application shell and Vulkan device/swapchain setup.
3. World coordinates, sparse voxel bricks, SDF sampling and terrain meshing.
4. Seeded terrain generation and save journal.
5. Ground connectivity, detachment, settling and fusion.
6. Voxel tree generation, directional bonds and cluster splitting.
7. Cross-system root/soil interaction.
8. Android profiling and LOD/memory optimization.
