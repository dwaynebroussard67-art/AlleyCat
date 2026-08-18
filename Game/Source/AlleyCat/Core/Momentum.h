// GDD B -- Core Loop: Momentum.
//
// PILLAR 1: "Momentum is safety. A moving cat cannot be caught."
// Fails if: players find standing still viable.
//
// Momentum is NOT surfaced as a number to the player. It is surfaced through
// camera FOV, audio layers and fur. This class owns the truth; the presentation
// layer (UE) reads the tier and drives those channels.
#pragma once

#include "ACTypes.h"

namespace ac {

struct MomentumConfig {
    // Chain counts that open each tier (GDD B table).
    int warm_anchors = 2;
    int hot_anchors = 6;

    // Grounded for longer than this drops you to Cold (GDD B: "grounded >3s").
    float cold_grounded_seconds = 3.0f;

    // Sailing requires sustained Hot across a district gap.
    float sailing_hot_seconds = 4.0f;

    // O/Unit: "Hysteresis band prevents flicker; audio layers must never
    // stutter." A tier that just opened cannot close for this long.
    float hysteresis_seconds = 0.60f;

    // Chain decays if you do not hit a new anchor within this window, even in
    // the air -- prevents parking on a wall to bank a tier.
    float chain_grace_seconds = 1.75f;
};

class Momentum {
public:
    explicit Momentum(MomentumConfig cfg = {});

    void Reset();

    // --- inputs from the movement layer -------------------------------------
    // A traversal anchor was successfully taken (leap, wallrun link, squeeze).
    void OnAnchorTaken(ESurface surface = ESurface::Brick);
    // Feet touched walkable ground.
    void OnGrounded();
    // Left the ground.
    void OnAirborne();
    // GDD B: Read "explicitly costs all Momentum".
    void OnRead();
    // GDD B: Cling "bleeds Momentum".
    void OnCling(float seconds);
    // Entering the ministry: Momentum cannot be built inside it (GDD G).
    void SetDeadZone(bool dead);

    void Tick(float dt);

    // --- outputs ------------------------------------------------------------
    EMomentumTier Tier() const { return tier_; }
    int ChainCount() const { return chain_; }
    bool IsGrounded() const { return grounded_; }
    bool InDeadZone() const { return dead_zone_; }
    float TimeInTier() const { return time_in_tier_; }

    // Presentation drivers, all derived -- no separate authored curves.
    float CameraDistanceScale() const;  // 1.0 at Cold, pulls back when fast
    float FovBonusDegrees() const;
    float AudioCityDuck() const;        // 0 = city audible, 1 = near-silence

    // GDD B: pursuit AI loses direct-path solutions at Warm, cannot catch at Hot.
    bool PursuitCanSolveDirectPath() const { return tier_ == EMomentumTier::Cold; }
    bool CanBeOutrunByPursuit() const { return tier_ >= EMomentumTier::Hot; }

    // Cornered requires Cold (GDD C, condition 1).
    bool CorneredConditionMet() const { return tier_ == EMomentumTier::Cold; }

    // Sailing is where Alley's VO monologues live.
    bool IsSailing() const { return tier_ == EMomentumTier::Sailing; }

private:
    void SetTier(EMomentumTier t);

    MomentumConfig cfg_;
    EMomentumTier tier_ = EMomentumTier::Cold;
    int chain_ = 0;
    bool grounded_ = true;
    bool dead_zone_ = false;
    float grounded_time_ = 0.f;
    float since_anchor_ = 0.f;
    float hot_time_ = 0.f;
    float time_in_tier_ = 0.f;
    float last_grip_ = 1.f;
    int wet_pending_ = 0;   // half-credit accumulator for low-grip surfaces
};

}  // namespace ac
