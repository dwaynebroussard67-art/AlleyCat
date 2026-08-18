// ALLEY CAT -- authored story beats.
//
// Pure data + a session runner. This is the playable spine of the campaign:
// nine chapters of beats that drive the SAME Momentum / Cornered / Name /
// Collar cores that Unreal compiles. Nothing here re-implements a rule; every
// beat asks the systems what happened.
#pragma once

#include "ACTypes.h"
#include "Campaign.h"
#include "Traversal.h"

#include <string>
#include <vector>

namespace ac {

enum class EBeatKind : uint8_t {
    Narration,   // Alley's first-person VO. Register drifts with violence.
    Route,       // a traversal decision: which way across the city
    Talk,        // an informant. Yield is gated by the collar Read.
    NameOffer,   // take it or let it pass
    Nine,        // the black cat asks her question
    Cornered,    // the systems judged that traversal failed
    Finale,      // three inputs are live
    ChapterEnd,
};

struct Option {
    std::string id;
    std::string label;
    std::string hint;        // what the player can see coming. Never hidden.
    EVerb verb = EVerb::Run;
    int anchors = 0;         // anchors this route chains
    bool costs_all_momentum = false;
    bool is_squeeze = false;
    ESurface surface = ESurface::Brick;
};

struct Beat {
    EBeatKind kind = EBeatKind::Narration;
    int chapter = 1;
    EDistrict district = EDistrict::TheBricks;
    std::string speaker;     // "" = Alley's narration
    std::vector<std::string> lines;
    std::vector<Option> options;

    // Talk beats
    std::string lead_good;   // what a high-yield Read gets you
    std::string lead_poor;   // what fear gets you
    std::string lead_none;

    // NameOffer beats
    ENameId name = ENameId::None;

    // Nine beats
    ENineEncounter nine = ENineEncounter::First;

    // Cornered beats
    std::vector<Hostile> hostiles;
    bool inside_ministry = false;
    bool no_anchor_here = false;  // the volume genuinely has no way out
};

const std::vector<Beat>& StoryBeats();

// ---------------------------------------------------------------------------
// A playable session. Owns a Campaign and walks the beat list.
// ---------------------------------------------------------------------------
struct Frame {
    int chapter = 0;
    std::string chapter_title;
    std::string district;
    std::string speaker;
    std::vector<std::string> lines;
    std::vector<Option> options;
    EBeatKind kind = EBeatKind::Narration;

    // live systems readout -- the game never shows these as numbers to the
    // player, but the debug HUD and the verification harness both need them.
    std::string momentum;
    int chain = 0;
    std::string collar_read;
    int info_yield = 0;
    std::vector<std::string> etched;
    int unetched = 0;
    int scars = 0;
    std::string voice;
    bool cornered = false;
    bool montage_black = false;
    std::vector<std::string> montage;
    std::string ending;
    std::string ending_text;
    float stay_progress = 0.f;
    bool over = false;
};

class Session {
public:
    Session();

    void Start();
    // Apply a choice by option id. Empty string = "continue".
    void Choose(const std::string& option_id);
    // Finale only: the player did nothing for dt seconds.
    void Wait(float dt);

    Frame Current() const;
    Campaign& Camp() { return campaign_; }
    const Campaign& Camp() const { return campaign_; }

private:
    void EnterBeat();
    void Advance();
    const Beat& Now() const;

    Campaign campaign_;
    Traversal traversal_;
    size_t index_ = 0;
    bool started_ = false;

    // Talk beats are two-phase: ask first, hear the answer second. The Read is
    // performed at the moment of asking, so HOW you ask changes what you get.
    bool talk_answered_ = false;
    bool talk_pushed_ = false;

    // per-beat scratch
    std::vector<std::string> extra_lines_;
    std::vector<std::string> montage_;
    bool montage_black_ = false;
    int last_yield_ = 0;
};

}  // namespace ac
