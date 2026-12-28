#include "pqg/sdf/distance_field.hpp"

#include <algorithm>
#include <cmath>

namespace pqg::sdf {
namespace {
float length(Vec3 v) noexcept { return std::sqrt(v.x*v.x + v.y*v.y + v.z*v.z); }
}
float sphere_sdf(Vec3 p, Vec3 c, float radius) noexcept {
    return length({p.x-c.x, p.y-c.y, p.z-c.z}) - radius;
}
float box_sdf(Vec3 p, Vec3 c, Vec3 h) noexcept {
    const Vec3 q{std::abs(p.x-c.x)-h.x, std::abs(p.y-c.y)-h.y, std::abs(p.z-c.z)-h.z};
    const Vec3 outside{std::max(q.x, 0.0F), std::max(q.y, 0.0F), std::max(q.z, 0.0F)};
    const float outside_len = length(outside);
    const float inside = std::min(std::max(q.x, std::max(q.y, q.z)), 0.0F);
    return outside_len + inside;
}
float smooth_union(float a, float b, float k) noexcept {
    if (k <= 0.0F) return std::min(a, b);
    const float h = std::clamp(0.5F + 0.5F * (b-a) / k, 0.0F, 1.0F);
    return b * (1.0F-h) + a*h - k*h*(1.0F-h);
}
} // namespace pqg::sdf
