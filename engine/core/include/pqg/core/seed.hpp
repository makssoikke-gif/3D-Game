#pragma once
#include <cstdint>
#include "pqg/core/types.hpp"
namespace pqg {
class SeededRng {
public:
    explicit constexpr SeededRng(Seed seed) noexcept : state_(seed) {}
    [[nodiscard]] std::uint64_t next_u64() noexcept;
    [[nodiscard]] float next_unit_float() noexcept;
private:
    Seed state_;
};
} // namespace pqg
