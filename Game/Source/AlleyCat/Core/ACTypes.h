// ALLEY CAT - engine-agnostic gameplay core.
// This header is compiled BOTH by Unreal and by the standalone test/sim harness.
// It must never include an Unreal header. See Core/README.md.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace ac {

// ---------------------------------------------------------------- momentum
// GDD B. Momentum is not a UI meter; it is the speed and continuity of motion.
// Tiers are surfaced through camera, audio and fur -- legible without a number.
enum class EMomentumTier : uint8_t {
    Cold = 0,     // standing, walking, grounded > 3s
    Warm = 1,     // 2+ chained traversal anchors
    Hot = 2,      // 6+ chained anchors, no ground contact
    Sailing = 3,  // sustained Hot across a district gap
};

const char* ToString(EMomentumTier);

// ---------------------------------------------------------------- collar
// GDD E. The Read is what an NPC thinks Alley IS when they see him.
// Ordering matters for tie-breaks only; do not reorder without updating tests.
enum class ECollarRead : uint8_t {
    Unreadable = 0,   // best information in the game
    Useful = 1,
    Untouchable = 2,
    Dangerous = 3,
    Known = 4,        // ministry only, post-Ch.6. The reward state.
};

const char* ToString(ECollarRead);

// Information quality yielded by a Read, 0..100. GDD E: power is
// anti-correlated with information.
int InformationQuality(ECollarRead);

// ---------------------------------------------------------------- names
// GDD D. Names replace XP, skill trees and gear entirely.
enum class ENameId : uint8_t {
    None = 0,
    Player,    // Ch.2, street corner crew
    Baller,    // Ch.3, pawn-lot ferrets
    Legend,    // Ch.5, the crowd after the job
    BigDog,    // Ch.7, the Cane Corso himself
    Nobody,    // Ch.4, Alley to himself -- SELF-APPLIED
    Stray,     // Ch.1, ambient. Weakest name in the game.
    Favorite,  // Ch.4, Marlo
    Ghost,     // Ch.8, self-applied at the lowest point
    _Count
};

const char* ToString(ENameId);

enum class ENameSource : uint8_t {
    Other = 0,   // given by another character
    Self = 1,    // GDD D: double strength, cannot be removed pre-Ch.9
};

// ---------------------------------------------------------------- districts
enum class EDistrict : uint8_t {
    TheBricks = 0,
    TheCanal,
    UnderTheInterstate,
    ThePawnLot,
    UpTheRoad,
    MisfitMinistries,  // no hostiles, no markers, no fail state, no Momentum
    _Count
};

const char* ToString(EDistrict);

// GDD G: anchor density per district, 0..1. The road to the church is
// deliberately the hardest place in the game to keep Momentum.
float AnchorDensity(EDistrict);

// ---------------------------------------------------------------- flow
enum class EEnding : uint8_t {
    None = 0,
    Fight,  // it works. He puts the collar on.
    Run,    // it works too. Whiskers is still in the room.
    Stay,   // no prompt, no glyph. The collar comes off from the outside.
};

const char* ToString(EEnding);

enum class ENineEncounter : uint8_t {
    First = 0,   // Ch.1, before the church. Empty montage.
    Second = 1,  // Ch.5, after the job. Every Cornered face, silent.
    Third = 2,   // Ch.8, the collar montage, then the Nura reveal.
    _Count
};

// ---------------------------------------------------------------- surfaces
// GDD B: brick, chain-link, sheet metal, wet canal concrete each carry
// distinct grip values and distinct audio.
enum class ESurface : uint8_t {
    Brick = 0,
    ChainLink,
    SheetMetal,
    WetConcrete,
    _Count
};

const char* ToString(ESurface);
float SurfaceGrip(ESurface);

// ---------------------------------------------------------------- verbs
// GDD B. Note the absence of an attack verb: there is no attack input in the
// default moveset (GDD C, hard constraint).
enum class EVerb : uint8_t {
    Run = 0,
    Wallrun,
    AnchorLeap,
    Squeeze,
    Cling,
    Drop,
    Read,      // investigation. Explicitly costs ALL Momentum.
    _Count
};

const char* ToString(EVerb);

// The defensive verb only exists while Cornered. GDD C.
enum class EDefensiveAction : uint8_t {
    Strike = 0,
    Bite,
    Break,   // attempt to break the encirclement (flees back to traversal)
    _Count
};

struct Vec3 {
    float x = 0.f, y = 0.f, z = 0.f;
    Vec3() = default;
    Vec3(float ix, float iy, float iz) : x(ix), y(iy), z(iz) {}
};

float Dist(const Vec3& a, const Vec3& b);

}  // namespace ac
