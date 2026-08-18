// GDD E -- The Collar: Recognition, Not Reputation.
//
// PILLAR 4: The city has an opinion. The collar makes Alley recognisable
// everywhere. You cannot hide. You can only change what people are
// recognising. Fails if: reputation feels like an invisible number.
//
// This is deliberately NOT a scalar faction meter. Every NPC performs a Read
// that resolves to one of five postures, computed from Names taken, cumulative
// Cornered encounters, chapter state, and district.
#pragma once

#include "ACTypes.h"
#include "Names.h"

#include <string>
#include <vector>

namespace ac {

struct CollarState {
    // Eight diamonds, one empty ninth setting. Visible from the very first
    // frame and never explained until chapter 7.
    int diamonds = 8;
    bool ninth_filled = false;
    float grime = 0.f;   // 0 = just serviced, 1 = filthy. Dulls the stones.
    bool worn = true;    // false only in the Stay ending
};

// Inputs to a Read. Everything an NPC can perceive in one glance.
struct ReadContext {
    int chapter = 1;
    EDistrict district = EDistrict::TheBricks;
    int cornered_total = 0;
    int cornered_fought = 0;
    bool inside_ministry = false;
    bool post_ch6 = false;      // Known is unlocked by Ch.6
    bool npc_knows_alley = false;  // Sister Ovid, Whiskers, the Scribe
};

class Collar {
public:
    Collar() = default;

    // GDD E: staged in chapters 1, 4 and 7 as a recurring, escalating scene of
    // ownership. Alley cannot refuse it.
    void Service(int chapter);
    void AddGrime(float amount);

    // Fills the ninth setting from the inside -- the Fight ending only.
    void FillNinthSetting();
    // Comes off from the outside, by someone else's hands -- the Stay ending.
    void RemoveFromOutside();

    const CollarState& State() const { return state_; }
    const std::vector<int>& ServiceChapters() const { return serviced_; }

    // The Read. Deterministic and total: there is no null / missing posture.
    // GDD O unit case: "Player enters a district with no prior state ->
    // defaults to Unreadable, not to null."
    ECollarRead Read(const NameSystem& names, const ReadContext& ctx) const;

    // Information quality actually delivered to the player for a lead.
    int InformationYield(const NameSystem& names, const ReadContext& ctx) const;

    // Human-readable NPC behaviour for the resolved Read (GDD E table).
    static const char* Behaviour(ECollarRead);

private:
    CollarState state_;
    std::vector<int> serviced_;
};

}  // namespace ac
