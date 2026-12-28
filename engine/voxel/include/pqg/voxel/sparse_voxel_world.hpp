#pragma once

#include <cstddef>
#include <unordered_map>

#include "pqg/core/types.hpp"
#include "pqg/voxel/voxel_brick.hpp"

namespace pqg::voxel {

struct BrickCoord {
    std::int32_t x{};
    std::int32_t y{};
    std::int32_t z{};
    friend constexpr bool operator==(const BrickCoord&, const BrickCoord&) = default;
};

struct BrickCoordHash {
    [[nodiscard]] std::size_t operator()(const BrickCoord& p) const noexcept;
};

class SparseVoxelWorld {
public:
    [[nodiscard]] Voxel* find_voxel(Int3 world_voxel);
    [[nodiscard]] const Voxel* find_voxel(Int3 world_voxel) const;
    Voxel& edit_voxel(Int3 world_voxel);
    void erase_empty_brick(BrickCoord coord);
    [[nodiscard]] std::size_t brick_count() const noexcept { return bricks_.size(); }
    [[nodiscard]] static BrickCoord brick_of(Int3 world_voxel) noexcept;
    [[nodiscard]] static Int3 local_of(Int3 world_voxel) noexcept;

private:
    std::unordered_map<BrickCoord, VoxelBrick, BrickCoordHash> bricks_;
};

} // namespace pqg::voxel
