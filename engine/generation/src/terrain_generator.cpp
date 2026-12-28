#include "pqg/generation/terrain_generator.hpp"

#include <algorithm>
#include <cmath>

#include "pqg/materials/material.hpp"

namespace pqg::generation {
TerrainSample TerrainGenerator::sample(float x, float z) const noexcept {
    // Stateless coordinate hash keeps sampling independent of call order.
    const auto ix = static_cast<std::int32_t>(std::floor(x * 3.0F));
    const auto iz = static_cast<std::int32_t>(std::floor(z * 3.0F));
    std::uint64_t h = config_.seed;
    h ^= static_cast<std::uint64_t>(static_cast<std::uint32_t>(ix)) * 0x9E3779B185EBCA87ULL;
    h ^= static_cast<std::uint64_t>(static_cast<std::uint32_t>(iz)) * 0xC2B2AE3D27D4EB4FULL;
    h ^= h >> 30U; h *= 0xBF58476D1CE4E5B9ULL;
    h ^= h >> 27U; h *= 0x94D049BB133111EBULL;
    h ^= h >> 31U;
    const float noise = static_cast<float>(h & 0xFFFFU) / 65535.0F;
    const float waves = std::sin(x * 0.72F) * 0.8F + std::cos(z * 0.61F) * 0.65F;
    const float height = std::clamp(5.0F + waves + (noise - 0.5F) * 0.7F, 1.0F, config_.height_metres - 1.0F);
    const auto material = height > 5.8F
        ? materials::id(materials::MaterialKind::Stone)
        : materials::id(materials::MaterialKind::CompactSoil);
    return {height, material};
}

void TerrainGenerator::generate_column(voxel::SparseVoxelWorld& world, std::int32_t x,
                                       std::int32_t z, std::int32_t min_y,
                                       std::int32_t max_y) const {
    const auto terrain = sample(static_cast<float>(x), static_cast<float>(z));
    const auto top = static_cast<std::int32_t>(std::floor(terrain.height));
    for (auto y = min_y; y <= std::min(top, max_y); ++y) {
        auto& voxel = world.edit_voxel({x, y, z});
        voxel.material = y == top ? terrain.material
            : materials::id(y < top - 3 ? materials::MaterialKind::Clay : materials::MaterialKind::CompactSoil);
        voxel.density = 255;
    }
}
} // namespace pqg::generation
