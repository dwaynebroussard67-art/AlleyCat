#include "Cornered.h"

#include <algorithm>

namespace ac {

bool CorneredSystem::Evaluate(const CorneredQuery& q) {
    // GDD O, unit case: "Player triggers Cornered inside Misfit Ministries ->
    // MUST BE IMPOSSIBLE. The volume is flagged no-hostile."
    // Checked first and unconditionally so no combination of the other four
    // inputs can ever override it.
    if (q.volume_is_no_hostile) return false;

    return q.momentum_cold            // 1. Momentum tier is Cold
        && !q.anchor_in_reach         // 2. no valid anchor within reach
        && q.hostile_closing_with_los // 3. hostile inside closing radius + LOS
        && !q.squeeze_exit_open;      // 4. no unblocked Squeeze exit
}

bool CorneredSystem::Update(const CorneredQuery& q, std::vector<Hostile> hostiles,
                            int chapter, EDistrict district) {
    const bool should = Evaluate(q) && !hostiles.empty();

    if (!should) {
        if (phase_ == ECorneredPhase::Entering || phase_ == ECorneredPhase::Active) {
            // Conditions lapsed (an anchor spawned, a hostile lost LOS).
            // The player got out without fighting -- that is a win, and it is
            // recorded as a non-fight so it never counts toward scarring.
            Resolve();
        }
        return false;
    }

    if (phase_ == ECorneredPhase::Active || phase_ == ECorneredPhase::Entering) {
        return false;  // single instance, no double-entry
    }

    // Deterministic hostile ordering for simultaneous entry from both ends of
    // a corridor (GDD O unit case).
    std::sort(hostiles.begin(), hostiles.end(),
              [](const Hostile& a, const Hostile& b) {
                  if (a.order != b.order) return a.order < b.order;
                  return a.name < b.name;
              });

    current_ = CorneredRecord{};
    current_.chapter = chapter;
    current_.district = district;
    current_.hostiles = std::move(hostiles);
    phase_ = ECorneredPhase::Entering;
    enter_time_ = 0.f;
    // The traversal button remaps here. The player is told in the language of
    // the game rather than a tutorial popup that something has gone wrong.
    phase_ = ECorneredPhase::Active;
    return true;
}

bool CorneredSystem::ApplyDefensive(EDefensiveAction action) {
    if (phase_ != ECorneredPhase::Active) {
        // This is the enforcement point for the hard constraint. Violence is
        // unreachable unless the world has physically cornered you.
        return false;
    }
    if (action == EDefensiveAction::Break) {
        Break();
        return true;
    }
    // Three or four frantic, ugly exchanges. No combos, no flourish.
    current_.exchanges = std::min(current_.exchanges + 1, 4);
    current_.fought = true;
    return true;
}

void CorneredSystem::Break() {
    if (phase_ != ECorneredPhase::Active) return;
    current_.broke_out = true;
    Resolve();
}

void CorneredSystem::Resolve() {
    if (phase_ == ECorneredPhase::Inactive) return;
    phase_ = ECorneredPhase::Resolving;
    history_.push_back(current_);
    current_ = CorneredRecord{};
    phase_ = ECorneredPhase::Inactive;
}

int CorneredSystem::TotalFought() const {
    int n = 0;
    for (const auto& r : history_) if (r.fought) ++n;
    return n;
}

int CorneredSystem::TotalExchanges() const {
    int n = 0;
    for (const auto& r : history_) n += r.exchanges;
    return n;
}

std::vector<Hostile> CorneredSystem::MontageFaces() const {
    // "Every Cornered encounter the player has entered, in order, with the
    // audio stripped out. Just the faces." (GDD F)
    std::vector<Hostile> out;
    for (const auto& r : history_) {
        for (const auto& h : r.hostiles) out.push_back(h);
    }
    return out;
}

float CorneredSystem::CameraCrowdIn() const {
    return phase_ == ECorneredPhase::Active ? 1.0f : 0.f;
}

float CorneredSystem::ColorDesaturation() const {
    return phase_ == ECorneredPhase::Active ? 0.78f : 0.f;
}

}  // namespace ac
