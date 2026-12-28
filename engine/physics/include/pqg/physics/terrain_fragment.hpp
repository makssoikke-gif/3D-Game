#pragma once
#include <cstdint>
namespace pqg::physics {
enum class FragmentState : std::uint8_t { Static, Detached, Settling, Fused };
struct TerrainFragment {
    std::uint64_t id{};
    FragmentState state{FragmentState::Static};
    float mass{};
    float linear_speed{};
    bool material_compatible{false};
};
[[nodiscard]] constexpr bool can_fuse(const TerrainFragment& fragment) noexcept {
    return fragment.state == FragmentState::Settling &&
           fragment.linear_speed < 0.02F && fragment.material_compatible;
}
} // namespace pqg::physics
