#include <cassert>
#include "pqg/core/seed.hpp"
#include "pqg/voxel/voxel_brick.hpp"
#include "pqg/world/world_config.hpp"
int main() {
    pqg::SeededRng a(12345), b(12345);
    for (int i = 0; i < 32; ++i) assert(a.next_u64() == b.next_u64());
    pqg::voxel::VoxelBrick brick;
    assert(brick.is_empty());
    brick.at(1, 2, 3).material = 5;
    brick.at(1, 2, 3).density = 255;
    assert(!brick.is_empty());
    assert(brick.at(1, 2, 3).material == 5);
    constexpr pqg::world::WorldConfig config{};
    static_assert(config.width_metres == 8.0F);
    static_assert(config.height_metres == 50.0F);
    static_assert(config.target_voxels_per_metre == 64);
}
