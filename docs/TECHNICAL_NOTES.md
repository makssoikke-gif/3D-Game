# Technical notes

## Sparse voxel bricks

The first implementation uses 8³ voxel bricks in a sparse hash map. Negative world coordinates use mathematical floor division, so voxel (-1, 0, 0) maps to brick (-1, 0, 0) and local x=7. Empty-brick eviction is explicit; callers should invoke it after clearing a region.

## SDF convention

Signed distance is negative inside and positive outside. Implemented primitives are sphere and axis-aligned box, plus smooth union. Terrain meshing and SDF/voxel material reconciliation are not yet implemented.

## Voxel wood bonds

The initial bond network stores directional strength limits and accumulated damage. It is a data model, not yet a full deformable-body solver. Runtime cluster extraction, bond neighbourhood generation, integration and collision coupling remain future work.

## Terrain fragments

The fragment state enum defines the intended lifecycle. Contact resolution, rigid-body integration and stable fusion are not yet implemented.
