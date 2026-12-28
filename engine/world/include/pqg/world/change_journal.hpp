#pragma once

#include <cstdint>
#include <vector>

#include "pqg/core/types.hpp"

namespace pqg::world {

enum class ChangeKind : std::uint8_t { SetVoxel, RemoveVoxel, DamageVoxel };

struct WorldChange {
    ChangeKind kind{};
    Int3 position{};
    MaterialId material{};
    std::uint8_t density{};
    std::uint8_t damage{};
};

struct ChangeJournal {
    Seed seed{};
    std::uint32_t generator_version{1};
    std::uint32_t schema_version{1};
    std::vector<WorldChange> changes;

    void record(WorldChange change) { changes.push_back(change); }
};

} // namespace pqg::world
