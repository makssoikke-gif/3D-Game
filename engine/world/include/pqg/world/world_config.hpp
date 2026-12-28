#pragma once
#include <cstdint>
#include "pqg/core/types.hpp"
namespace pqg::world {
struct WorldConfig {
    Seed seed{0x505147ULL};
    std::uint32_t generator_version{1};
    float width_metres{8.0F};
    float depth_metres{8.0F};
    float height_metres{50.0F};
    float cell_size_metres{1.0F};
    std::uint16_t target_voxels_per_metre{64};
};
} // namespace pqg::world
