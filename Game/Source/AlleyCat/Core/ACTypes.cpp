#include "ACTypes.h"

#include <cmath>

namespace ac {

const char* ToString(EMomentumTier t) {
    switch (t) {
        case EMomentumTier::Cold: return "Cold";
        case EMomentumTier::Warm: return "Warm";
        case EMomentumTier::Hot: return "Hot";
        case EMomentumTier::Sailing: return "Sailing";
    }
    return "Cold";
}

const char* ToString(ECollarRead r) {
    switch (r) {
        case ECollarRead::Untouchable: return "Untouchable";
        case ECollarRead::Useful: return "Useful";
        case ECollarRead::Dangerous: return "Dangerous";
        case ECollarRead::Unreadable: return "Unreadable";
        case ECollarRead::Known: return "Known";
    }
    return "Unreadable";
}

// GDD E, "Information quality" column. The inversion that makes the system
// work: the more the city fears Alley, the less anyone will tell him.
int InformationQuality(ECollarRead r) {
    switch (r) {
        case ECollarRead::Known: return 100;        // complete
        case ECollarRead::Unreadable: return 80;    // best in normal play
        case ECollarRead::Useful: return 35;        // transactional, often false
        case ECollarRead::Untouchable: return 10;   // nobody tells truth to power
        case ECollarRead::Dangerous: return 0;      // zero, and the city closes
    }
    return 0;
}

const char* ToString(ENameId n) {
    switch (n) {
        case ENameId::None: return "None";
        case ENameId::Player: return "Player";
        case ENameId::Baller: return "Baller";
        case ENameId::Legend: return "Legend";
        case ENameId::BigDog: return "Big Dog";
        case ENameId::Nobody: return "Nobody";
        case ENameId::Stray: return "Stray";
        case ENameId::Favorite: return "Favorite";
        case ENameId::Ghost: return "Ghost";
        default: return "None";
    }
}

const char* ToString(EDistrict d) {
    switch (d) {
        case EDistrict::TheBricks: return "The Bricks";
        case EDistrict::TheCanal: return "The Canal";
        case EDistrict::UnderTheInterstate: return "Under the Interstate";
        case EDistrict::ThePawnLot: return "The Pawn Lot";
        case EDistrict::UpTheRoad: return "Up the Road";
        case EDistrict::MisfitMinistries: return "Misfit Ministries";
        default: return "The Bricks";
    }
}

// GDD G. Level design carries the theme: anchor density drops as you approach
// the church, so the player has to slow down and walk.
float AnchorDensity(EDistrict d) {
    switch (d) {
        case EDistrict::TheBricks: return 0.92f;           // endless fire escapes
        case EDistrict::TheCanal: return 0.70f;            // wallrun-heavy, sheer
        case EDistrict::UnderTheInterstate: return 0.55f;  // huge gaps, Sailing
        case EDistrict::ThePawnLot: return 0.08f;          // anti-traversal
        case EDistrict::UpTheRoad: return 0.30f;           // thins toward the church
        case EDistrict::MisfitMinistries: return 0.0f;     // dead zone by design
        default: return 0.5f;
    }
}

const char* ToString(EEnding e) {
    switch (e) {
        case EEnding::Fight: return "Fight";
        case EEnding::Run: return "Run";
        case EEnding::Stay: return "Stay";
        default: return "None";
    }
}

const char* ToString(ESurface s) {
    switch (s) {
        case ESurface::Brick: return "Brick";
        case ESurface::ChainLink: return "Chain-link";
        case ESurface::SheetMetal: return "Sheet metal";
        case ESurface::WetConcrete: return "Wet concrete";
        default: return "Brick";
    }
}

float SurfaceGrip(ESurface s) {
    switch (s) {
        case ESurface::Brick: return 1.00f;
        case ESurface::ChainLink: return 0.85f;
        case ESurface::SheetMetal: return 0.62f;
        case ESurface::WetConcrete: return 0.45f;  // the Canal punishes you
        default: return 1.0f;
    }
}

const char* ToString(EVerb v) {
    switch (v) {
        case EVerb::Run: return "Run";
        case EVerb::Wallrun: return "Wallrun";
        case EVerb::AnchorLeap: return "Anchor Leap";
        case EVerb::Squeeze: return "Squeeze";
        case EVerb::Cling: return "Cling";
        case EVerb::Drop: return "Drop";
        case EVerb::Read: return "Read";
        default: return "Run";
    }
}

float Dist(const Vec3& a, const Vec3& b) {
    const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

}  // namespace ac
