// GDD C -- Cornered: Combat as a Failure State.
//
// HARD DESIGN CONSTRAINT (GDD C): there is no attack input in the default
// moveset. The player cannot choose to start a fight from a neutral state.
// If a fight is happening, the systems have already judged that traversal
// failed.
//
// Cornered is a SYSTEMIC state, not a scripted trigger, and the player can
// always see it coming. All four entry conditions must hold simultaneously.
#pragma once

#include "ACTypes.h"

#include <string>
#include <vector>

namespace ac {

// A single evaluation of the world around Alley, supplied by the traversal
// layer each frame. Keeping this a plain struct is what makes the entry rule
// unit-testable at its boundaries (GDD O).
struct CorneredQuery {
    bool momentum_cold = true;           // condition 1
    bool anchor_in_reach = false;        // condition 2 (negated)
    bool hostile_closing_with_los = false;  // condition 3
    bool squeeze_exit_open = false;      // condition 4 (negated)
    bool volume_is_no_hostile = false;   // ministry. Must force impossible.
};

// GDD C: every hostile has a name, a face, and a reason to be there.
struct Hostile {
    std::string name;
    std::string face_id;   // portrait used in Nine's second montage
    std::string reason;    // why they are here. Never "an enemy".
    int order = 0;         // deterministic ordering for simultaneous entry
};

// One recorded Cornered encounter. Feeds Nine's second question (GDD F),
// permanent scarring, and voice drift (GDD C cost model).
struct CorneredRecord {
    int chapter = 0;
    EDistrict district = EDistrict::TheBricks;
    std::vector<Hostile> hostiles;
    bool fought = false;    // did the player use the defensive verb?
    bool broke_out = false; // escaped the encirclement instead
    int exchanges = 0;      // three or four frantic, ugly exchanges. No combos.
};

enum class ECorneredPhase : uint8_t {
    Inactive = 0,
    Entering,   // camera drops, score strips, grade desaturates, ears flatten
    Active,     // traversal button is remapped to the defensive verb
    Resolving,
};

class CorneredSystem {
public:
    // Pure predicate. Deliberately separated from state so the verification
    // suite can hammer it with boundary cases.
    static bool Evaluate(const CorneredQuery& q);

    // Returns true if this call newly entered Cornered.
    // Deterministic under simultaneous hostiles: a single instance, hostiles
    // sorted by their authored order (GDD O unit case).
    bool Update(const CorneredQuery& q, std::vector<Hostile> hostiles,
                int chapter, EDistrict district);

    // The defensive verb. Only callable while Active; returns false otherwise,
    // which is the code-level expression of "there is no attack button".
    bool ApplyDefensive(EDefensiveAction action);

    // Player escaped by breaking the encirclement rather than winning.
    void Break();

    // Encounter ended (hostiles down or player out).
    void Resolve();

    ECorneredPhase Phase() const { return phase_; }
    bool IsActive() const { return phase_ == ECorneredPhase::Active; }
    const CorneredRecord& Current() const { return current_; }
    const std::vector<CorneredRecord>& History() const { return history_; }

    int TotalEncounters() const { return static_cast<int>(history_.size()); }
    int TotalFought() const;
    int TotalExchanges() const;

    // Every distinct face the player has been cornered with, in order.
    // This IS Nine's second montage (GDD F).
    std::vector<Hostile> MontageFaces() const;

    // Presentation drivers while Cornered (GDD C).
    float CameraCrowdIn() const;   // 0..1, 1 = uncomfortable to watch
    float ColorDesaturation() const;
    bool ScoreStrippedToHeldNote() const { return phase_ != ECorneredPhase::Inactive; }

private:
    ECorneredPhase phase_ = ECorneredPhase::Inactive;
    CorneredRecord current_;
    std::vector<CorneredRecord> history_;
    float enter_time_ = 0.f;
};

}  // namespace ac
