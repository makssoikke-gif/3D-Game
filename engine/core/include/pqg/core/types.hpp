#pragma once
#include <cstdint>
namespace pqg {
using Seed = std::uint64_t;
using MaterialId = std::uint16_t;
struct Int3 { std::int32_t x{}; std::int32_t y{}; std::int32_t z{}; friend constexpr bool operator==(const Int3&, const Int3&) = default; };
struct Vec3 { float x{}; float y{}; float z{}; };
} // namespace pqg
