#pragma once

#include <cstdint>
#include <vector>

#include "pqg/core/types.hpp"

namespace pqg::vegetation {

struct VoxelBond {
    std::uint32_t a{};
    std::uint32_t b{};
    float stiffness{1.0F};
    float tensile_limit{1.0F};
    float shear_limit{1.0F};
    float damage{};
    bool broken{false};
};

struct WoodVoxelNode {
    Int3 position{};
    MaterialId material{};
    std::uint8_t damage{};
};

class VoxelBondNetwork {
public:
    [[nodiscard]] std::uint32_t add_node(WoodVoxelNode node);
    void add_bond(std::uint32_t a, std::uint32_t b, float stiffness,
                  float tensile_limit, float shear_limit);
    [[nodiscard]] bool apply_bond_load(std::size_t bond_index,
                                       float tensile_load, float shear_load);
    [[nodiscard]] const std::vector<WoodVoxelNode>& nodes() const noexcept { return nodes_; }
    [[nodiscard]] const std::vector<VoxelBond>& bonds() const noexcept { return bonds_; }
    [[nodiscard]] std::size_t active_bond_count() const noexcept;

private:
    std::vector<WoodVoxelNode> nodes_;
    std::vector<VoxelBond> bonds_;
};

} // namespace pqg::vegetation
