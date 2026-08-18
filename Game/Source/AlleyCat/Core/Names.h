// GDD D -- The Name System.
//
// "Only the one who made a thing has the right to name it."
//
// PILLAR 3: Names are mechanics. Labels other characters put on you are
// literal, powerful buffs -- sticky, and they change what you are.
// Fails if: labels read as a cosmetic morality meter.
//
// This replaces XP, skill trees and gear ENTIRELY. There is no other
// progression system in the game.
#pragma once

#include "ACTypes.h"

#include <string>
#include <vector>

namespace ac {

// The real, felt buff a Name grants. Not cosmetic. Not a small percentage.
// "Something the player will feel on the next rooftop."
struct NameEffect {
    float momentum_retention = 0.f;  // + seconds of chain grace
    float sailing_window = 0.f;      // + seconds before Sailing decays
    float price_multiplier = 0.f;    // - fraction off citywide prices
    int   charm_routes = 0;          // + dialogue routes unlocked
    int   authority = 0;             // minor enforcers stand down
    float read_cooling = 0.f;        // city's read on you cools faster
    float hostile_escalation = 0.f;  // COST: you are worth attacking now
    float truth_penalty = 0.f;       // COST: nobody believes you when it counts
};

NameEffect BaseEffect(ENameId);

struct NameDef {
    ENameId id = ENameId::None;
    const char* label = "None";
    const char* offered_by = "";
    int chapter = 0;
    ENameSource source = ENameSource::Other;
    const char* buff_text = "";
    const char* cost_text = "";
};

const NameDef& GetNameDef(ENameId);
const std::vector<NameDef>& AllNames();

// A Name currently etched into the collar band.
struct TakenName {
    ENameId id = ENameId::None;
    ENameSource source = ENameSource::Other;
    int chapter_taken = 0;
};

class NameSystem {
public:
    // Offer/accept. Returns false if already held.
    bool Take(ENameId id, int chapter);

    // GDD D: "A taken Name is extremely difficult to remove, and the game does
    // not tell you how until chapter 8." Self-applied Names cannot be removed
    // by ANY in-game action available before the final chapter.
    enum class ERemoveResult { Removed, NotHeld, SelfAppliedLocked, TooEarly };
    ERemoveResult Remove(ENameId id, int chapter);

    // GDD D: refusal grants NOTHING. There is no hidden "refusal bonus".
    // What refusal grants is optionality, which the endgame reads.
    void LetPass(ENameId id);

    bool Has(ENameId id) const;
    bool HasAnySelfApplied() const;
    const std::vector<TakenName>& Taken() const { return taken_; }
    const std::vector<ENameId>& Refused() const { return refused_; }

    // The endgame reads the count of UNETCHED space on the collar.
    // "The reward for restraint is that you still have room to become
    // something." Eight diamonds, nine settings.
    int UnetchedSettings() const;

    // Aggregate buff. Self-applied Names count DOUBLE (GDD D, hard rule).
    NameEffect Aggregate() const;

    // Bitmask over ENameId for dialogue-graph variant assertions (GDD O).
    uint32_t Bitmask() const;

    // What is visibly etched on the model, in the order taken.
    std::vector<std::string> EtchedBand() const;

private:
    std::vector<TakenName> taken_;
    std::vector<ENameId> refused_;
};

}  // namespace ac
