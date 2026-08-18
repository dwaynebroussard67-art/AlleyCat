#include "Momentum.h"

#include <algorithm>

namespace ac {

Momentum::Momentum(MomentumConfig cfg) : cfg_(cfg) {}

void Momentum::Reset() {
    tier_ = EMomentumTier::Cold;
    chain_ = 0;
    grounded_ = true;
    grounded_time_ = 0.f;
    since_anchor_ = 0.f;
    hot_time_ = 0.f;
    time_in_tier_ = 0.f;
    last_grip_ = 1.f;
    wet_pending_ = 0;
}

void Momentum::SetTier(EMomentumTier t) {
    if (t == tier_) return;
    tier_ = t;
    time_in_tier_ = 0.f;
}

void Momentum::SetDeadZone(bool dead) {
    dead_zone_ = dead;
    if (dead) {
        // GDD G: "Momentum cannot be built inside it. There is nowhere to run
        // and nothing chasing you. That is the entire point."
        chain_ = 0;
        hot_time_ = 0.f;
        SetTier(EMomentumTier::Cold);
    }
}

void Momentum::OnAnchorTaken(ESurface surface) {
    if (dead_zone_) return;
    last_grip_ = SurfaceGrip(surface);
    // Low-grip surfaces (wet canal concrete) are worth less of a link: a
    // slipped anchor still counts, but it does not build a chain as fast.
    // Two wet anchors are worth roughly one dry one.
    //
    // BUG FIX: this half-credit counter was previously a function-local
    // `static thread_local`, i.e. process-global state shared by every
    // Momentum instance. Two concurrent sessions (or two playtests in one
    // process) silently contaminated each other's chain counts, which made
    // playthroughs non-reproducible. Caught by the end-to-end playtest
    // returning different results for identical inputs. It is per-instance now.
    if (last_grip_ >= 0.5f) {
        chain_ += 1;
        wet_pending_ = 0;
    } else if (++wet_pending_ >= 2) {
        wet_pending_ = 0;
        chain_ += 1;
    }
    since_anchor_ = 0.f;
    grounded_ = false;
    grounded_time_ = 0.f;
}

void Momentum::OnGrounded() {
    grounded_ = true;
    // Touching ground does not instantly kill the chain -- a cat lands and
    // keeps going. It starts the Cold countdown (GDD B: "grounded >3s").
}

void Momentum::OnAirborne() {
    grounded_ = false;
    grounded_time_ = 0.f;
}

void Momentum::OnRead() {
    // GDD B, the deliberate tension: knowing requires standing still.
    chain_ = 0;
    hot_time_ = 0.f;
    SetTier(EMomentumTier::Cold);
    grounded_ = true;
    grounded_time_ = cfg_.cold_grounded_seconds;
}

void Momentum::OnCling(float seconds) {
    // The game's built-in "think" button. Bleeds, does not zero.
    const float bleed = std::max(0.f, seconds);
    since_anchor_ += bleed * 1.5f;
    if (bleed > 0.9f && chain_ > 0) chain_ -= 1;
}

void Momentum::Tick(float dt) {
    if (dt <= 0.f) return;
    time_in_tier_ += dt;
    since_anchor_ += dt;

    if (dead_zone_) {
        chain_ = 0;
        hot_time_ = 0.f;
        SetTier(EMomentumTier::Cold);
        return;
    }

    if (grounded_) {
        grounded_time_ += dt;
    }

    // Chain decays if you stop linking anchors.
    if (since_anchor_ > cfg_.chain_grace_seconds && chain_ > 0) {
        chain_ = 0;
    }

    // Grounded too long is Cold, unconditionally (pillar 1: standing still
    // must never be viable).
    const bool forced_cold = grounded_ && grounded_time_ >= cfg_.cold_grounded_seconds;

    EMomentumTier want = EMomentumTier::Cold;
    if (!forced_cold) {
        if (chain_ >= cfg_.hot_anchors && !grounded_) {
            want = EMomentumTier::Hot;
        } else if (chain_ >= cfg_.warm_anchors) {
            want = EMomentumTier::Warm;
        }
    }

    // Sailing: sustained Hot. Tracked before hysteresis so a brief dip does
    // not silently reset the accumulation.
    if (tier_ == EMomentumTier::Hot || tier_ == EMomentumTier::Sailing) {
        hot_time_ += dt;
    } else {
        hot_time_ = 0.f;
    }
    if (want == EMomentumTier::Hot && hot_time_ >= cfg_.sailing_hot_seconds) {
        want = EMomentumTier::Sailing;
    }
    if (tier_ == EMomentumTier::Sailing && want == EMomentumTier::Hot) {
        // Stay sailing while the chain holds; only a real break drops you.
        want = EMomentumTier::Sailing;
    }

    if (want == tier_) return;

    // Hysteresis: a tier that just opened cannot close immediately.
    // O/Unit: "Oscillation at a tier boundary -> audio must never stutter."
    const bool downgrade = static_cast<int>(want) < static_cast<int>(tier_);
    if (downgrade && time_in_tier_ < cfg_.hysteresis_seconds && !forced_cold) {
        return;
    }
    SetTier(want);
}

float Momentum::CameraDistanceScale() const {
    switch (tier_) {
        case EMomentumTier::Cold: return 0.86f;    // camera pulls in
        case EMomentumTier::Warm: return 1.00f;    // eases back
        case EMomentumTier::Hot: return 1.14f;
        case EMomentumTier::Sailing: return 1.26f;
    }
    return 1.f;
}

float Momentum::FovBonusDegrees() const {
    switch (tier_) {
        case EMomentumTier::Cold: return 0.f;
        case EMomentumTier::Warm: return 2.5f;
        case EMomentumTier::Hot: return 9.0f;      // FOV widens, edges bloom
        case EMomentumTier::Sailing: return 13.0f;
    }
    return 0.f;
}

float Momentum::AudioCityDuck() const {
    switch (tier_) {
        case EMomentumTier::Cold: return 0.0f;     // ambient city dominant
        case EMomentumTier::Warm: return 0.20f;    // low bass pulse enters
        case EMomentumTier::Hot: return 0.55f;     // drum layer locks in
        case EMomentumTier::Sailing: return 0.94f; // wind and score only
    }
    return 0.f;
}

}  // namespace ac
