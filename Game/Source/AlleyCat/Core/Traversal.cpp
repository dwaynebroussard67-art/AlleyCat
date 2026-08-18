#include "Traversal.h"

#include <cmath>

namespace ac {

namespace {

float Dot2(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y; }

Vec3 Normalize2(const Vec3& v) {
    const float len = std::sqrt(v.x * v.x + v.y * v.y);
    if (len < 1e-4f) return Vec3(1.f, 0.f, 0.f);
    return Vec3(v.x / len, v.y / len, 0.f);
}

}  // namespace

AnchorResult Traversal::Query(const Vec3& from, const Vec3& facing,
                              const AnchorQueryParams& p) const {
    AnchorResult best;
    const Vec3 f = Normalize2(facing);
    const float cos_limit = std::cos(p.forward_cone_degrees * 0.5f * 3.14159265f / 180.f);

    for (const auto& a : anchors_) {
        if (a.occluded) continue;
        const float d = Dist(from, a.pos);
        if (d > p.reach || d < p.min_reach) continue;

        const Vec3 to = Normalize2(Vec3(a.pos.x - from.x, a.pos.y - from.y, 0.f));
        if (Dot2(f, to) < cos_limit) continue;

        if (!best.found || d < best.distance) {
            best.found = true;
            best.anchor = a;
            best.distance = d;
        }
    }
    // NOTE: no fallback. If nothing is in reach the result is empty, the
    // Cornered check arms, and that is the intended behaviour.
    return best;
}

bool Traversal::SqueezeExitOpen(const Vec3& from, const AnchorQueryParams& p) const {
    for (const auto& a : anchors_) {
        if (!a.squeeze_gap || a.occluded) continue;
        if (Dist(from, a.pos) <= p.reach) return true;
    }
    return false;
}

ELeapResolution Traversal::ResolveLeap(bool target_occluded, bool occluder_clingable) {
    if (!target_occluded) return ELeapResolution::Reached;
    return occluder_clingable ? ELeapResolution::ClingOnOccluder
                              : ELeapResolution::ControlledDrop;
}

float Traversal::DropRecoverySeconds(float fall_height_cm) {
    // Time, which in a chase is the same currency as health.
    const float h = std::max(0.f, fall_height_cm);
    return std::min(1.6f, 0.12f + h / 1400.f);
}

const char* ToString(EPursuitMode m) {
    switch (m) {
        case EPursuitMode::DirectPath: return "DirectPath";
        case EPursuitMode::Search: return "Search";
        case EPursuitMode::Predict: return "Predict";
        case EPursuitMode::Lost: return "Lost";
    }
    return "Lost";
}

EPursuitMode SolvePursuit(EMomentumTier tier, bool has_line_of_sight) {
    switch (tier) {
        case EMomentumTier::Cold:
            // Enforcers can path directly to you. Cornered checks are live.
            return has_line_of_sight ? EPursuitMode::DirectPath : EPursuitMode::Search;
        case EMomentumTier::Warm:
            // Pursuit AI loses direct-path solutions.
            return has_line_of_sight ? EPursuitMode::Search : EPursuitMode::Lost;
        case EMomentumTier::Hot:
            // Switches to prediction; you can outrun any pursuit.
            return has_line_of_sight ? EPursuitMode::Predict : EPursuitMode::Lost;
        case EMomentumTier::Sailing:
            return EPursuitMode::Lost;
    }
    return EPursuitMode::Lost;
}

}  // namespace ac
