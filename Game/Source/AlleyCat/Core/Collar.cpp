#include "Collar.h"

#include <algorithm>

namespace ac {

void Collar::Service(int chapter) {
    // A maintenance ritual Alley cannot refuse. The diamonds brighten when the
    // Big Dog's people service the collar.
    state_.grime = 0.f;
    serviced_.push_back(chapter);
}

void Collar::AddGrime(float amount) {
    state_.grime = std::min(1.f, std::max(0.f, state_.grime + amount));
}

void Collar::FillNinthSetting() {
    state_.ninth_filled = true;
    state_.diamonds = 9;
    state_.worn = true;
}

void Collar::RemoveFromOutside() {
    // The ninth setting is never filled.
    state_.worn = false;
    state_.ninth_filled = false;
}

ECollarRead Collar::Read(const NameSystem& names, const ReadContext& ctx) const {
    // GDD E: Known is available ONLY at Misfit Ministries and ONLY after Ch.6.
    // It is the reward state and it is gated hard.
    if (ctx.inside_ministry && ctx.post_ch6 && ctx.chapter >= 6) {
        return ECollarRead::Known;
    }
    // Characters who knew Alley before the collar read the animal, not the
    // title -- but only in a place with nothing chasing him.
    if (ctx.npc_knows_alley && ctx.inside_ministry) {
        return ECollarRead::Known;
    }

    const NameEffect eff = names.Aggregate();

    // Violence is what makes a city afraid of you. Cumulative and permanent:
    // "the city's read hardens" (GDD C cost model).
    float fear = 0.f;
    fear += static_cast<float>(ctx.cornered_fought) * 0.22f;
    fear += static_cast<float>(ctx.cornered_total - ctx.cornered_fought) * 0.05f;
    fear += eff.hostile_escalation * 0.30f;
    fear += static_cast<float>(eff.authority) * 0.18f;

    // Names that cool the read: the self-applied stealth branch.
    fear -= eff.read_cooling * 0.85f;

    // The Pawn Lot is flat and exposed: everyone sees you coming, and the
    // ferrets trade on fear. Up the Road, nobody cares who you are.
    switch (ctx.district) {
        case EDistrict::ThePawnLot: fear += 0.18f; break;
        case EDistrict::UpTheRoad: fear -= 0.22f; break;
        case EDistrict::MisfitMinistries: fear -= 0.60f; break;
        default: break;
    }

    // Fame is the other axis. A collar with names etched on it is legible;
    // a bare collar is a question mark.
    const int etched = static_cast<int>(names.Taken().size());
    const float fame = static_cast<float>(etched) * 0.20f
                     + static_cast<float>(eff.charm_routes) * 0.06f;

    // Resolve. Order matters: fear dominates fame, because a frightened animal
    // does not stop to admire your reputation.
    if (fear >= 0.55f) return ECollarRead::Dangerous;
    if (eff.authority >= 2 || fame >= 0.75f) return ECollarRead::Untouchable;
    if (eff.charm_routes > 0 || eff.price_multiplier > 0.f) return ECollarRead::Useful;
    if (fame >= 0.35f) return ECollarRead::Useful;

    // Default. Never null, never a missing-posture fallback.
    // Uncertainty produces honesty -- and it is the best state in normal play.
    return ECollarRead::Unreadable;
}

int Collar::InformationYield(const NameSystem& names, const ReadContext& ctx) const {
    const ECollarRead r = Read(names, ctx);
    int q = InformationQuality(r);

    // GDD D cost: "Nobody believes anything you say when it matters."
    // Truth penalty degrades what you can extract even from a willing source.
    const NameEffect eff = names.Aggregate();
    q = static_cast<int>(static_cast<float>(q) * (1.f - 0.5f * eff.truth_penalty));

    // A filthy collar reads as a cat who has fallen out of favour, which
    // ironically loosens tongues.
    q += static_cast<int>(state_.grime * 8.f);

    return std::max(0, std::min(100, q));
}

const char* Collar::Behaviour(ECollarRead r) {
    switch (r) {
        case ECollarRead::Untouchable:
            return "Defers, avoids eye contact, clears a path.";
        case ECollarRead::Useful:
            return "Approaches. Wants something. Trades.";
        case ECollarRead::Dangerous:
            return "Withdraws. Warns others. Doors close ahead of you.";
        case ECollarRead::Unreadable:
            return "Hesitates. Doesn't know which script to run.";
        case ECollarRead::Known:
            return "Uses his name, not his title.";
    }
    return "Hesitates. Doesn't know which script to run.";
}

}  // namespace ac
