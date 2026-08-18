// GDD B -- the verbs, and the anchor query that feeds Cornered.
//
// The anchor solver is the single most safety-critical query in the game: its
// EMPTY result is what arms the Cornered check (GDD C condition 2), so a bug
// that returns a distant anchor to avoid an empty result would silently
// disable the game's entire thesis. GDD O unit case:
//   "Zero anchors in the forward cone -> returns empty; Momentum decays to
//    Cold; Cornered check arms. Must NOT stall or fall back to a distant
//    anchor."
#pragma once

#include "ACTypes.h"

#include <string>
#include <vector>

namespace ac {

struct Anchor {
    Vec3 pos;
    ESurface surface = ESurface::Brick;
    bool squeeze_gap = false;   // a gap no dog can follow through
    bool occluded = false;      // blocked this frame by a dynamic object
    std::string id;
};

struct AnchorQueryParams {
    float reach = 650.f;             // cm. Generous: feline precision fantasy.
    float forward_cone_degrees = 155.f;  // wide, but not behind you
    float min_reach = 40.f;
};

struct AnchorResult {
    bool found = false;
    Anchor anchor;
    float distance = 0.f;
};

// Resolution when a leap's target is occluded mid-flight. Never a T-pose,
// never a fall through geometry (GDD O).
enum class ELeapResolution : uint8_t { Reached, ClingOnOccluder, ControlledDrop };

class Traversal {
public:
    void SetAnchors(std::vector<Anchor> anchors) { anchors_ = std::move(anchors); }
    const std::vector<Anchor>& Anchors() const { return anchors_; }

    // Nearest valid anchor within reach and inside the forward cone.
    // Returns not-found rather than reaching further. This is deliberate.
    AnchorResult Query(const Vec3& from, const Vec3& facing,
                       const AnchorQueryParams& p = {}) const;

    // Is there an unblocked Squeeze exit in reach? (Cornered condition 4.)
    bool SqueezeExitOpen(const Vec3& from, const AnchorQueryParams& p = {}) const;

    // What happens when the target is occluded mid-leap.
    static ELeapResolution ResolveLeap(bool target_occluded, bool occluder_clingable);

    // GDD B: Drop costs time, not health. Cats do not take fall damage.
    static float DropRecoverySeconds(float fall_height_cm);
    static int FallDamage(float) { return 0; }

private:
    std::vector<Anchor> anchors_;
};

// GDD B world effects: pursuit AI loses direct-path solutions at Warm and
// switches to prediction at Hot, where it can no longer catch you.
enum class EPursuitMode : uint8_t { DirectPath = 0, Search = 1, Predict = 2, Lost = 3 };
const char* ToString(EPursuitMode);

EPursuitMode SolvePursuit(EMomentumTier tier, bool has_line_of_sight);

}  // namespace ac
