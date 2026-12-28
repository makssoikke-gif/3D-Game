#include "pqg/voxel/voxel_brick.hpp"
namespace pqg::voxel {
const Voxel& VoxelBrick::at(std::uint8_t x, std::uint8_t y, std::uint8_t z) const noexcept { return voxels_[index(x, y, z)]; }
Voxel& VoxelBrick::at(std::uint8_t x, std::uint8_t y, std::uint8_t z) noexcept { return voxels_[index(x, y, z)]; }
bool VoxelBrick::is_empty() const noexcept {
    for (const auto& voxel : voxels_) if (voxel.material != 0 && voxel.density != 0) return false;
    return true;
}
} // namespace pqg::voxel
