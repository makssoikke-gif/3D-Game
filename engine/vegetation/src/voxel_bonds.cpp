#include "pqg/vegetation/voxel_bonds.hpp"

#include <algorithm>
#include <stdexcept>

namespace pqg::vegetation {

std::uint32_t VoxelBondNetwork::add_node(WoodVoxelNode node) {
    if (nodes_.size() >= UINT32_MAX) throw std::length_error("too many wood voxel nodes");
    nodes_.push_back(node);
    return static_cast<std::uint32_t>(nodes_.size() - 1U);
}

void VoxelBondNetwork::add_bond(std::uint32_t a, std::uint32_t b,
                                float stiffness, float tensile_limit,
                                float shear_limit) {
    if (a >= nodes_.size() || b >= nodes_.size() || a == b) {
        throw std::out_of_range("invalid voxel bond endpoints");
    }
    bonds_.push_back({a, b, std::max(stiffness, 0.0F),
                      std::max(tensile_limit, 0.0F),
                      std::max(shear_limit, 0.0F), 0.0F, false});
}

bool VoxelBondNetwork::apply_bond_load(std::size_t index,
                                       float tensile_load, float shear_load) {
    if (index >= bonds_.size()) throw std::out_of_range("invalid voxel bond index");
    auto& bond = bonds_[index];
    if (bond.broken) return true;
    const float tensile_ratio = bond.tensile_limit > 0.0F
        ? std::max(tensile_load, 0.0F) / bond.tensile_limit
        : (tensile_load > 0.0F ? 2.0F : 0.0F);
    const float shear_ratio = bond.shear_limit > 0.0F
        ? std::max(shear_load, 0.0F) / bond.shear_limit
        : (shear_load > 0.0F ? 2.0F : 0.0F);
    const float ratio = std::max(tensile_ratio, shear_ratio);
    if (ratio > 1.0F) bond.damage = std::min(1.0F, bond.damage + (ratio - 1.0F) * 0.25F);
    if (ratio >= 2.0F || bond.damage >= 1.0F) bond.broken = true;
    return bond.broken;
}

std::size_t VoxelBondNetwork::active_bond_count() const noexcept {
    std::size_t count = 0;
    for (const auto& bond : bonds_) if (!bond.broken) ++count;
    return count;
}

} // namespace pqg::vegetation
