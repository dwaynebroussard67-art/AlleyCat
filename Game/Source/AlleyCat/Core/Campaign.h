// GDD I -- Chapter Breakdown, GDD F -- Nine's Question, GDD I.2 -- The Ending.
//
// Nine chapters. Eight of them are lives wasted. The ninth is the one that
// isn't.
//
// This class is the spine that binds Momentum, Cornered, Names and the Collar
// into a campaign, and it owns the invariants the verification plan asserts
// (GDD O, systemic level).
#pragma once

#include "ACTypes.h"
#include "Collar.h"
#include "Cornered.h"
#include "Momentum.h"
#include "Names.h"

#include <string>
#include <vector>

namespace ac {

struct ChapterDef {
    int number = 0;
    const char* title = "";
    EDistrict district = EDistrict::TheBricks;
    float est_hours = 0.f;
    bool traversal_enabled = true;   // Ch.6 flashback removes it
    bool combat_possible = true;     // Ch.2 has none
    ENameId name_offered = ENameId::None;
};

const std::vector<ChapterDef>& Chapters();

// GDD C cost model: Alley's narration is recorded in three hardness registers.
// The mix is selected by cumulative violence. He gets colder to listen to.
enum class EVoiceRegister : uint8_t { Warm = 0, Level = 1, Cold = 2 };
const char* ToString(EVoiceRegister);

// One entry in the append-only event log. Save integrity and idempotency
// (GDD O) are defined against this log.
struct LogEntry {
    int chapter = 0;
    std::string kind;   // "name_taken", "cornered", "nine", "ending", ...
    std::string detail;
    uint64_t seq = 0;
};

// GDD F: the montage is assembled at runtime from the player's own telemetry.
struct NineMontage {
    ENineEncounter which = ENineEncounter::First;
    bool held_black = false;          // the absence IS the content
    std::vector<std::string> frames;  // faces, then names
    float duration_seconds = 0.f;
    std::string closing_line;
};

class Campaign {
public:
    Campaign();

    // --- flow ---------------------------------------------------------------
    void Begin();
    bool AdvanceChapter();       // false when the campaign is over
    int CurrentChapter() const { return chapter_; }
    const ChapterDef& CurrentChapterDef() const;
    bool IsOver() const { return over_; }

    // --- subsystems ---------------------------------------------------------
    Momentum& Mom() { return momentum_; }
    const Momentum& Mom() const { return momentum_; }
    CorneredSystem& Cornered() { return cornered_; }
    const CorneredSystem& Cornered() const { return cornered_; }
    NameSystem& Names() { return names_; }
    const NameSystem& Names() const { return names_; }
    Collar& CollarRef() { return collar_; }
    const Collar& CollarRef() const { return collar_; }

    // --- actions ------------------------------------------------------------
    bool TakeName(ENameId id);
    void RefuseName(ENameId id);

    // Records a resolved Cornered encounter's consequences: scarring, voice
    // drift, and the city's hardening read.
    void OnCorneredResolved(const CorneredRecord& rec);

    // GDD F. Ordering invariant: the three encounters must fire in order and
    // exactly once. A skipped or repeated encounter is a release blocker.
    bool CanFireNine(ENineEncounter which) const;
    NineMontage FireNine(ENineEncounter which);
    int NineFiredCount() const { return static_cast<int>(nine_fired_.size()); }
    bool NuraRevealed() const { return nura_revealed_; }

    // --- consequence --------------------------------------------------------
    int Scars() const { return scars_; }
    EVoiceRegister Voice() const;
    ReadContext MakeReadContext(EDistrict d, bool inside_ministry = false,
                                bool npc_knows_alley = false) const;

    // --- the ending (GDD I.2) ----------------------------------------------
    // The finale is engineered as the most complete Cornered state in the game.
    bool AtFinale() const;
    CorneredQuery FinaleQuery() const;

    // Three inputs are live. Stay has no prompt and no button glyph: it is
    // expressed as the ABSENCE of input for longer than feels survivable.
    void FinaleInputFight();
    void FinaleInputRun();
    void FinaleTickNoInput(float dt);
    float StayWindowSeconds() const { return stay_window_; }
    float StayHeld() const { return stay_held_; }
    EEnding Ending() const { return ending_; }
    std::string EndingText() const;

    // --- log / save ---------------------------------------------------------
    const std::vector<LogEntry>& Log() const { return log_; }
    void Append(const std::string& kind, const std::string& detail);
    std::string Serialize() const;
    // Returns false on a corrupt or truncated log: the caller must roll back
    // to the last chapter snapshot. Never a silent partial load (GDD O).
    bool Deserialize(const std::string& blob);

    // --- invariants (GDD O, systemic) --------------------------------------
    struct InvariantReport {
        std::vector<std::string> violations;
        bool Ok() const { return violations.empty(); }
    };
    InvariantReport CheckInvariants() const;

private:
    Momentum momentum_;
    CorneredSystem cornered_;
    NameSystem names_;
    Collar collar_;

    int chapter_ = 0;
    bool over_ = false;
    int scars_ = 0;
    bool nura_revealed_ = false;
    std::vector<ENineEncounter> nine_fired_;
    std::vector<LogEntry> log_;
    uint64_t seq_ = 0;

    EEnding ending_ = EEnding::None;
    float stay_window_ = 11.0f;  // tuned in Polish; see GDD M.1
    float stay_held_ = 0.f;
    bool finale_armed_ = false;
};

}  // namespace ac
