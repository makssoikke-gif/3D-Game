#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include "pqg/core/types.hpp"
namespace pqg::voxel {
inline constexpr std::uint8_t kBrickEdge = 8;
inline constexpr std::size_t kBrickVoxelCount = static_cast<std::size_t>(kBrickEdge) * kBrickEdge * kBrickEdge;
struct Voxel { MaterialId material{}; std::uint8_t density{}; std::uint8_t damage{}; std::uint8_t flags{}; };
class VoxelBrick {
public:
    [[nodiscard]] static constexpr std::size_t index(std::uint8_t x, std::uint8_t y, std::uint8_t z) noexcept {
        return static_cast<std::size_t>(x) + static_cast<std::size_t>(kBrickEdge) * (static_cast<std::size_t>(y) + static_cast<std::size_t>(kBrickEdge) * z);
    }
    [[nodiscard]] const Voxel& at(std::uint8_t x, std::uint8_t y, std::uint8_t z) const noexcept;
    [[nodiscard]] Voxel& at(std::uint8_t x, std::uint8_t y, std::uint8_t z) noexcept;
    [[nodiscard]] bool is_empty() const noexcept;
private:
    std::array<Voxel, kBrickVoxelCount> voxels_{};
};
} // namespace pqg::voxel
