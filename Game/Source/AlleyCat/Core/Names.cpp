#include "Names.h"

#include <algorithm>

namespace ac {

namespace {

// GDD D table, plus the ambient Names that fill out the 9 settings.
const std::vector<NameDef> kNames = {
    {ENameId::Player, "Player", "Ch.2 - street corner crew", 2, ENameSource::Other,
     "Dialogue: unlocks charm routes; NPCs volunteer information unprompted.",
     "Nobody believes anything you say when it matters. Ch.8 fails harder."},

    {ENameId::Baller, "Baller", "Ch.3 - the pawn-lot ferrets", 3, ENameSource::Other,
     "Economy: prices drop citywide; doors open on money alone.",
     "Whiskers stops asking you for help. He assumes you're bought."},

    {ENameId::Legend, "Legend", "Ch.5 - the crowd after the job", 5, ENameSource::Other,
     "Traversal: +Momentum retention, longer Sailing windows.",
     "Hostiles escalate permanently. You are worth attacking now."},

    {ENameId::BigDog, "Big Dog", "Ch.7 - the Cane Corso himself", 7, ENameSource::Other,
     "Authority: minor enforcers stand down without a fight.",
     "The ninth setting. Taking this is the game's darkest branch."},

    {ENameId::Nobody, "Nobody", "Ch.4 - Alley, to himself", 4, ENameSource::Self,
     "Stealth-adjacent: the city's read on you cools rapidly.",
     "Self-applied. Double strength. Does not come off."},

    {ENameId::Stray, "Stray", "Ch.1 - ambient, the Bricks", 1, ENameSource::Other,
     "Minor: the city under-reads you; slightly better information.",
     "The weakest Name in the game. Everyone forgets it. So does the collar."},

    {ENameId::Favorite, "Favorite", "Ch.4 - Marlo", 4, ENameSource::Other,
     "Authority: Big Dog's people service the collar on request.",
     "It is the leash, said out loud, and you agreed to it."},

    {ENameId::Ghost, "Ghost", "Ch.8 - Alley, at his lowest", 8, ENameSource::Self,
     "The city cannot hold a Read on you at all.",
     "Self-applied. Double strength. Nobody can find you. Including Whiskers."},
};

}  // namespace

const std::vector<NameDef>& AllNames() { return kNames; }

const NameDef& GetNameDef(ENameId id) {
    for (const auto& d : kNames) {
        if (d.id == id) return d;
    }
    static const NameDef none{};
    return none;
}

NameEffect BaseEffect(ENameId id) {
    NameEffect e;
    switch (id) {
        case ENameId::Player:
            e.charm_routes = 3;
            e.truth_penalty = 0.55f;
            break;
        case ENameId::Baller:
            e.price_multiplier = 0.35f;
            break;
        case ENameId::Legend:
            e.momentum_retention = 0.80f;
            e.sailing_window = 2.0f;
            e.hostile_escalation = 0.45f;
            break;
        case ENameId::BigDog:
            e.authority = 3;
            e.hostile_escalation = 0.20f;
            e.truth_penalty = 0.80f;
            break;
        case ENameId::Nobody:
            // Balance: base is set so that the SELF-APPLIED doubling (0.90) is
            // felt at full strength without hitting the aggregate clamp. If a
            // self-applied Name clamps on its own, the doubling rule -- the
            // mechanical statement of the game's thesis -- becomes invisible.
            e.read_cooling = 0.45f;
            break;
        case ENameId::Stray:
            e.read_cooling = 0.10f;
            break;
        case ENameId::Favorite:
            e.authority = 1;
            e.truth_penalty = 0.30f;
            break;
        case ENameId::Ghost:
            // Self-applied. Doubles to exactly 1.0: the city cannot hold a
            // Read on him at all. Nobody can find him, including Whiskers.
            e.read_cooling = 0.50f;
            break;
        default:
            break;
    }
    return e;
}

bool NameSystem::Take(ENameId id, int chapter) {
    if (id == ENameId::None || Has(id)) return false;
    const NameDef& d = GetNameDef(id);
    taken_.push_back(TakenName{id, d.source, chapter});
    // A Name that was previously let pass and is later taken is no longer
    // refused -- optionality was spent.
    refused_.erase(std::remove(refused_.begin(), refused_.end(), id), refused_.end());
    return true;
}

NameSystem::ERemoveResult NameSystem::Remove(ENameId id, int chapter) {
    auto it = std::find_if(taken_.begin(), taken_.end(),
                           [id](const TakenName& t) { return t.id == id; });
    if (it == taken_.end()) return ERemoveResult::NotHeld;

    // GDD D: the game does not tell you how to remove a Name until Ch.8.
    if (chapter < 8) return ERemoveResult::TooEarly;

    // GDD D, hard rule: self-applied Names cannot be removed by any in-game
    // action available before the FINAL chapter. "You believe it absolutely."
    if (it->source == ENameSource::Self && chapter < 9) {
        return ERemoveResult::SelfAppliedLocked;
    }

    taken_.erase(it);
    return ERemoveResult::Removed;
}

void NameSystem::LetPass(ENameId id) {
    if (Has(id)) return;
    if (std::find(refused_.begin(), refused_.end(), id) == refused_.end()) {
        refused_.push_back(id);
    }
    // Deliberately grants nothing else. A moral system that pays out for
    // virtue is just a differently-shaped reward loop.
}

bool NameSystem::Has(ENameId id) const {
    return std::any_of(taken_.begin(), taken_.end(),
                       [id](const TakenName& t) { return t.id == id; });
}

bool NameSystem::HasAnySelfApplied() const {
    return std::any_of(taken_.begin(), taken_.end(), [](const TakenName& t) {
        return t.source == ENameSource::Self;
    });
}

int NameSystem::UnetchedSettings() const {
    // Nine settings on the band: eight diamonds and the empty ninth.
    const int kSettings = 9;
    return std::max(0, kSettings - static_cast<int>(taken_.size()));
}

NameEffect NameSystem::Aggregate() const {
    NameEffect out;
    for (const auto& t : taken_) {
        NameEffect e = BaseEffect(t.id);
        // GDD D: a Name Alley gives himself has DOUBLE the mechanical strength
        // of any Name given by another character.
        const float k = (t.source == ENameSource::Self) ? 2.0f : 1.0f;
        out.momentum_retention += e.momentum_retention * k;
        out.sailing_window     += e.sailing_window * k;
        out.price_multiplier   += e.price_multiplier * k;
        out.charm_routes       += static_cast<int>(e.charm_routes * k);
        out.authority          += static_cast<int>(e.authority * k);
        out.read_cooling       += e.read_cooling * k;
        out.hostile_escalation += e.hostile_escalation * k;
        out.truth_penalty      += e.truth_penalty * k;
    }
    // GDD O unit case: "All Names taken -> modifiers clamp; no overflow."
    out.price_multiplier = std::min(out.price_multiplier, 0.80f);
    out.read_cooling     = std::min(out.read_cooling, 1.0f);
    out.truth_penalty    = std::min(out.truth_penalty, 1.0f);
    out.hostile_escalation = std::min(out.hostile_escalation, 2.0f);
    out.charm_routes     = std::min(out.charm_routes, 8);
    out.authority        = std::min(out.authority, 6);
    return out;
}

uint32_t NameSystem::Bitmask() const {
    uint32_t m = 0;
    for (const auto& t : taken_) {
        m |= (1u << static_cast<uint32_t>(t.id));
    }
    return m;
}

std::vector<std::string> NameSystem::EtchedBand() const {
    std::vector<std::string> out;
    for (const auto& t : taken_) out.push_back(GetNameDef(t.id).label);
    return out;
}

}  // namespace ac
