#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "pqg/world/change_journal.hpp"

namespace pqg::world {

inline constexpr std::uint32_t kSaveSchemaVersion = 1;
[[nodiscard]] std::vector<std::uint8_t> encode_save(const ChangeJournal& journal);
[[nodiscard]] bool decode_save(std::span<const std::uint8_t> bytes,
                               ChangeJournal& output) noexcept;

} // namespace pqg::world
