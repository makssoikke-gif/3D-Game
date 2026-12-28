#include "pqg/world/save_codec.hpp"

#include <limits>
#include <type_traits>
#include <utility>

namespace pqg::world {
namespace {
template <typename T>
void append_le(std::vector<std::uint8_t>& out, T value) {
    static_assert(std::is_integral_v<T>);
    using U = std::make_unsigned_t<T>;
    const U bits = static_cast<U>(value);
    for (std::size_t i = 0; i < sizeof(T); ++i) {
        out.push_back(static_cast<std::uint8_t>((bits >> (i * 8U)) & static_cast<U>(0xFFU)));
    }
}

template <typename T>
bool read_le(std::span<const std::uint8_t> bytes, std::size_t& offset, T& value) noexcept {
    static_assert(std::is_integral_v<T>);
    if (offset > bytes.size() || bytes.size() - offset < sizeof(T)) return false;
    using U = std::make_unsigned_t<T>;
    U bits{};
    for (std::size_t i = 0; i < sizeof(T); ++i) {
        bits |= static_cast<U>(bytes[offset++]) << (i * 8U);
    }
    value = static_cast<T>(bits);
    return true;
}
}

std::vector<std::uint8_t> encode_save(const ChangeJournal& journal) {
    if (journal.changes.size() > std::numeric_limits<std::uint32_t>::max()) return {};
    std::vector<std::uint8_t> out;
    out.reserve(24U + journal.changes.size() * 16U);
    append_le(out, static_cast<std::uint32_t>(0x47515050U)); // "PPQG" little-endian marker
    append_le(out, kSaveSchemaVersion);
    append_le(out, journal.seed);
    append_le(out, journal.generator_version);
    append_le(out, static_cast<std::uint32_t>(journal.changes.size()));
    for (const auto& change : journal.changes) {
        append_le(out, static_cast<std::uint8_t>(change.kind));
        append_le(out, change.position.x);
        append_le(out, change.position.y);
        append_le(out, change.position.z);
        append_le(out, change.material);
        append_le(out, change.density);
        append_le(out, change.damage);
    }
    return out;
}

bool decode_save(std::span<const std::uint8_t> bytes, ChangeJournal& output) noexcept {
    std::size_t offset = 0;
    std::uint32_t magic{}, schema{}, generator{}, count{};
    Seed seed{};
    if (!read_le(bytes, offset, magic) || !read_le(bytes, offset, schema) ||
        !read_le(bytes, offset, seed) || !read_le(bytes, offset, generator) ||
        !read_le(bytes, offset, count)) return false;
    if (magic != 0x47515050U || schema != kSaveSchemaVersion) return false;

    constexpr std::size_t record_size = 1U + 4U + 4U + 4U + 2U + 1U + 1U;
    if (count > (bytes.size() - offset) / record_size) return false;

    ChangeJournal decoded;
    decoded.seed = seed;
    decoded.generator_version = generator;
    decoded.schema_version = schema;
    decoded.changes.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        std::uint8_t kind{}, density{}, damage{};
        WorldChange change;
        if (!read_le(bytes, offset, kind) ||
            !read_le(bytes, offset, change.position.x) ||
            !read_le(bytes, offset, change.position.y) ||
            !read_le(bytes, offset, change.position.z) ||
            !read_le(bytes, offset, change.material) ||
            !read_le(bytes, offset, density) ||
            !read_le(bytes, offset, damage)) return false;
        if (kind > static_cast<std::uint8_t>(ChangeKind::DamageVoxel)) return false;
        change.kind = static_cast<ChangeKind>(kind);
        change.density = density;
        change.damage = damage;
        decoded.changes.push_back(change);
    }
    if (offset != bytes.size()) return false;
    output = std::move(decoded);
    return true;
}
} // namespace pqg::world
