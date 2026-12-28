#include "pqg/voxel/sparse_voxel_world.hpp"

namespace pqg::voxel {
namespace {
std::int32_t floor_div(std::int32_t value, std::int32_t divisor) noexcept {
    const auto q = value / divisor;
    const auto r = value % divisor;
    return (r != 0 && value < 0) ? q - 1 : q;
}
std::int32_t positive_mod(std::int32_t value, std::int32_t divisor) noexcept {
    const auto r = value % divisor;
    return r < 0 ? r + divisor : r;
}
}

std::size_t BrickCoordHash::operator()(const BrickCoord& p) const noexcept {
    std::uint64_t h = static_cast<std::uint32_t>(p.x);
    h ^= static_cast<std::uint64_t>(static_cast<std::uint32_t>(p.y)) * 0x9E3779B185EBCA87ULL;
    h ^= static_cast<std::uint64_t>(static_cast<std::uint32_t>(p.z)) * 0xC2B2AE3D27D4EB4FULL;
    h ^= h >> 30U; h *= 0xBF58476D1CE4E5B9ULL;
    h ^= h >> 27U; h *= 0x94D049BB133111EBULL;
    h ^= h >> 31U;
    return static_cast<std::size_t>(h);
}

BrickCoord SparseVoxelWorld::brick_of(Int3 p) noexcept {
    constexpr auto edge = static_cast<std::int32_t>(kBrickEdge);
    return {floor_div(p.x, edge), floor_div(p.y, edge), floor_div(p.z, edge)};
}

Int3 SparseVoxelWorld::local_of(Int3 p) noexcept {
    constexpr auto edge = static_cast<std::int32_t>(kBrickEdge);
    return {positive_mod(p.x, edge), positive_mod(p.y, edge), positive_mod(p.z, edge)};
}

Voxel* SparseVoxelWorld::find_voxel(Int3 p) {
    const auto coord = brick_of(p);
    auto it = bricks_.find(coord);
    if (it == bricks_.end()) return nullptr;
    const auto local = local_of(p);
    return &it->second.at(static_cast<std::uint8_t>(local.x),
                          static_cast<std::uint8_t>(local.y),
                          static_cast<std::uint8_t>(local.z));
}

const Voxel* SparseVoxelWorld::find_voxel(Int3 p) const {
    const auto coord = brick_of(p);
    const auto it = bricks_.find(coord);
    if (it == bricks_.end()) return nullptr;
    const auto local = local_of(p);
    return &it->second.at(static_cast<std::uint8_t>(local.x),
                          static_cast<std::uint8_t>(local.y),
                          static_cast<std::uint8_t>(local.z));
}

Voxel& SparseVoxelWorld::edit_voxel(Int3 p) {
    const auto coord = brick_of(p);
    auto [it, inserted] = bricks_.try_emplace(coord);
    (void)inserted;
    const auto local = local_of(p);
    return it->second.at(static_cast<std::uint8_t>(local.x),
                         static_cast<std::uint8_t>(local.y),
                         static_cast<std::uint8_t>(local.z));
}

void SparseVoxelWorld::erase_empty_brick(BrickCoord coord) {
    const auto it = bricks_.find(coord);
    if (it != bricks_.end() && it->second.is_empty()) bricks_.erase(it);
}

} // namespace pqg::voxel
