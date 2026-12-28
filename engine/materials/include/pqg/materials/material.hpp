#pragma once
#include "pqg/core/types.hpp"
namespace pqg::materials {
enum class MaterialKind : MaterialId { Air = 0, LooseSoil, CompactSoil, Clay, Sand, Stone, TrunkWood, BranchWood, RootWood, Foliage };
struct MaterialProperties {
    MaterialId id{};
    float density{};
    float hardness{};
    float tensile_strength{};
    float shear_strength{};
    float elasticity{};
    float friction{};
    float cohesion{};
};
[[nodiscard]] constexpr MaterialId id(MaterialKind kind) noexcept { return static_cast<MaterialId>(kind); }
} // namespace pqg::materials
