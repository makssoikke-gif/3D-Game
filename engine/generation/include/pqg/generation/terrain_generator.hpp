#pragma once

#include "pqg/core/seed.hpp"
#include "pqg/core/types.hpp"
#include "pqg/voxel/sparse_voxel_world.hpp"
#include "pqg/world/world_config.hpp"

namespace pqg::generation {

struct TerrainSample {
    float height{};
    MaterialId material{};
};

class TerrainGenerator {
public:
    explicit TerrainGenerator(world::WorldConfig config) : config_(config), rng_(config.seed) {}
    [[nodiscard]] TerrainSample sample(float x, float z) const noexcept;
    void generate_column(voxel::SparseVoxelWorld& world, std::int32_t x,
                         std::int32_t z, std::int32_t min_y,
                         std::int32_t max_y) const;

private:
    world::WorldConfig config_;
    SeededRng rng_;
};

} // namespace pqg::generation
