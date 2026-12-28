#include "pqg/core/seed.hpp"
namespace pqg {
std::uint64_t SeededRng::next_u64() noexcept {
    state_ += 0x9E3779B97F4A7C15ULL;
    std::uint64_t z = state_;
    z = (z ^ (z >> 30U)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27U)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31U);
}
float SeededRng::next_unit_float() noexcept {
    constexpr float scale = 1.0F / 16777216.0F;
    return static_cast<float>(next_u64() >> 40U) * scale;
}
} // namespace pqg
