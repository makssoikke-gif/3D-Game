#include <cassert>
#include <cmath>

#include "pqg/core/seed.hpp"
#include "pqg/generation/terrain_generator.hpp"
#include "pqg/sdf/distance_field.hpp"
#include "pqg/voxel/sparse_voxel_world.hpp"
#include "pqg/world/change_journal.hpp"
#include "pqg/world/save_codec.hpp"
#include "pqg/world/world_config.hpp"
#include "pqg/vegetation/voxel_bonds.hpp"
#include "pqg/physics/terrain_fragment.hpp"

int main() {
    pqg::SeededRng a(12345), b(12345);
    for (int i = 0; i < 32; ++i) assert(a.next_u64() == b.next_u64());

    pqg::voxel::VoxelBrick brick;
    assert(brick.is_empty());
    brick.at(1, 2, 3).material = 5;
    brick.at(1, 2, 3).density = 255;
    assert(!brick.is_empty());

    pqg::voxel::SparseVoxelWorld sparse;
    assert(sparse.find_voxel({-1, 0, 0}) == nullptr);
    auto& negative = sparse.edit_voxel({-1, 0, 0});
    negative.material = 2;
    negative.density = 255;
    assert(sparse.find_voxel({-1, 0, 0})->material == 2);
    assert(sparse.brick_count() == 1);
    assert((pqg::voxel::SparseVoxelWorld::brick_of({-1, 0, 0}) == pqg::voxel::BrickCoord{-1, 0, 0}));

    assert(std::abs(pqg::sdf::sphere_sdf({0, 0, 0}, {0, 0, 0}, 2.0F) + 2.0F) < 0.0001F);
    assert(std::abs(pqg::sdf::sphere_sdf({3, 0, 0}, {0, 0, 0}, 2.0F) - 1.0F) < 0.0001F);
    assert(pqg::sdf::smooth_union(1.0F, 2.0F, 0.0F) == 1.0F);

    constexpr pqg::world::WorldConfig config{};
    static_assert(config.width_metres == 8.0F);
    static_assert(config.height_metres == 50.0F);
    static_assert(config.target_voxels_per_metre == 64);

    pqg::generation::TerrainGenerator terrain_a(config);
    pqg::generation::TerrainGenerator terrain_b(config);
    const auto sample_a = terrain_a.sample(2.0F, 3.0F);
    const auto sample_b = terrain_b.sample(2.0F, 3.0F);
    assert(sample_a.height == sample_b.height);
    assert(sample_a.material == sample_b.material);

    pqg::vegetation::VoxelBondNetwork tree;
    const auto root = tree.add_node({{0, 0, 0}, 8, 0});
    const auto trunk = tree.add_node({{0, 1, 0}, 6, 0});
    tree.add_bond(root, trunk, 10.0F, 5.0F, 4.0F);
    assert(tree.active_bond_count() == 1);
    assert(!tree.apply_bond_load(0, 2.0F, 1.0F));
    assert(tree.apply_bond_load(0, 12.0F, 0.0F));
    assert(tree.active_bond_count() == 0);

    pqg::physics::TerrainFragment fragment{1, pqg::physics::FragmentState::Settling, 2.0F, 0.01F, true};
    assert(pqg::physics::can_fuse(fragment));

    pqg::world::ChangeJournal journal;
    journal.seed = config.seed;
    journal.record({pqg::world::ChangeKind::RemoveVoxel, {1, 2, 3}, 0, 0, 0});
    assert(journal.changes.size() == 1);
    const auto encoded = pqg::world::encode_save(journal);
    pqg::world::ChangeJournal restored;
    assert(pqg::world::decode_save(encoded, restored));
    assert(restored.seed == journal.seed);
    assert(restored.changes.size() == 1);
    assert((restored.changes[0].position == pqg::Int3{1, 2, 3}));
    auto truncated = encoded;
    truncated.pop_back();
    assert(!pqg::world::decode_save(truncated, restored));
    return 0;
}
