#pragma once

#include <functional>

#include "pqg/core/types.hpp"

namespace pqg::sdf {

// Positive values are outside; negative values are inside.
struct DistanceField {
    using Sampler = std::function<float(Vec3)>;
    Sampler sample;

    [[nodiscard]] float distance(Vec3 p) const { return sample ? sample(p) : 1.0e6F; }
};

[[nodiscard]] float sphere_sdf(Vec3 p, Vec3 centre, float radius) noexcept;
[[nodiscard]] float box_sdf(Vec3 p, Vec3 centre, Vec3 half_extent) noexcept;
[[nodiscard]] float smooth_union(float a, float b, float smoothing) noexcept;

} // namespace pqg::sdf
