#include "Campaign.h"

#include <algorithm>
#include <sstream>

namespace ac {

namespace {

const std::vector<ChapterDef> kChapters = {
    {1, "Nobody Touches You",      EDistrict::TheBricks,          2.0f, true,  true,  ENameId::Stray},
    {2, "Asking For Myself",       EDistrict::UpTheRoad,          1.0f, true,  false, ENameId::Player},
    {3, "The Long Sentence",       EDistrict::TheCanal,           2.5f, true,  true,  ENameId::Baller},
    {4, "Favorite",                EDistrict::UnderTheInterstate, 2.0f, true,  true,  ENameId::Nobody},
    {5, "Nine Blocks",             EDistrict::TheCanal,           2.5f, true,  true,  ENameId::Legend},
    // GDD I: a playable flashback at human scale and human speed -- no
    // parkour, no Momentum, no verbs but walking and looking.
    {6, "Are You Coming",          EDistrict::UpTheRoad,          1.5f, false, false, ENameId::None},
    {7, "The Ninth Setting",       EDistrict::ThePawnLot,         2.0f, true,  true,  ENameId::BigDog},
    {8, "Curse On Your Own Head",  EDistrict::UnderTheInterstate, 1.5f, true,  true,  ENameId::Ghost},
    {9, "One Soul Saved",          EDistrict::UpTheRoad,          1.5f, true,  true,  ENameId::None},
};

}  // namespace

const std::vector<ChapterDef>& Chapters() { return kChapters; }

const char* ToString(EVoiceRegister v) {
    switch (v) {
        case EVoiceRegister::Warm: return "Warm";
        case EVoiceRegister::Level: return "Level";
        case EVoiceRegister::Cold: return "Cold";
    }
    return "Warm";
}

Campaign::Campaign() = default;

void Campaign::Begin() {
    chapter_ = 1;
    over_ = false;
    Append("chapter", "1 - Nobody Touches You");
    // Ch.1 stages the first collar servicing (GDD E: chapters 1, 4 and 7).
    collar_.Service(1);
}

const ChapterDef& Campaign::CurrentChapterDef() const {
    for (const auto& c : kChapters) {
        if (c.number == chapter_) return c;
    }
    return kChapters.front();
}

bool Campaign::AdvanceChapter() {
    if (over_) return false;
    if (chapter_ >= 9) {
        over_ = true;
        return false;
    }
    ++chapter_;
    // The collar is serviced in 1, 4 and 7 -- escalating scenes of ownership.
    if (chapter_ == 4 || chapter_ == 7) collar_.Service(chapter_);
    collar_.AddGrime(0.12f);

    // Ch.6 removes traversal entirely; the Momentum system is parked so it
    // cannot accumulate state across a chapter that has no verbs.
    momentum_.Reset();
    momentum_.SetDeadZone(!CurrentChapterDef().traversal_enabled);

    Append("chapter", std::to_string(chapter_) + std::string(" - ") +
                          CurrentChapterDef().title);
    return true;
}

bool Campaign::TakeName(ENameId id) {
    if (!names_.Take(id, chapter_)) return false;
    const NameDef& d = GetNameDef(id);
    Append("name_taken", std::string(d.label) +
                             (d.source == ENameSource::Self ? " (self-applied)" : ""));
    return true;
}

void Campaign::RefuseName(ENameId id) {
    names_.LetPass(id);
    Append("name_refused", GetNameDef(id).label);
}

void Campaign::OnCorneredResolved(const CorneredRecord& rec) {
    if (rec.fought) {
        // GDD C: permanent scarring. By chapter 7 a violent playthrough and a
        // restrained playthrough are visually unmistakable at a glance.
        scars_ += std::max(1, rec.exchanges);
        collar_.AddGrime(0.05f);
        Append("cornered", "fought in " + std::string(ToString(rec.district)));
    } else {
        Append("cornered", "escaped in " + std::string(ToString(rec.district)));
    }
}

EVoiceRegister Campaign::Voice() const {
    // Three hardness registers, selected by cumulative violence.
    //
    // CALIBRATION: these thresholds are a function of the shipped encounter
    // budget, not free parameters. The campaign affords a bounded number of
    // Cornered pinch-points; thresholds set above that budget make the Cold
    // register unreachable, which silently deletes a third of the recorded VO.
    // Caught by the end-to-end playtest (PT2), not by any unit test -- a unit
    // test of Voice() would have happily confirmed a threshold no real
    // playthrough can reach.
    //
    // Re-derive these whenever the encounter count changes:
    //   Cold  = fought most of the pinch-points available
    //   Level = fought some
    //   Warm  = fought none
    if (scars_ >= 8) return EVoiceRegister::Cold;
    if (scars_ >= 3) return EVoiceRegister::Level;
    return EVoiceRegister::Warm;
}

ReadContext Campaign::MakeReadContext(EDistrict d, bool inside_ministry,
                                      bool npc_knows_alley) const {
    ReadContext ctx;
    ctx.chapter = chapter_;
    ctx.district = inside_ministry ? EDistrict::MisfitMinistries : d;
    ctx.cornered_total = cornered_.TotalEncounters();
    ctx.cornered_fought = cornered_.TotalFought();
    ctx.inside_ministry = inside_ministry;
    ctx.post_ch6 = chapter_ >= 6;
    ctx.npc_knows_alley = npc_knows_alley;
    return ctx;
}

// ------------------------------------------------------------------ Nine

bool Campaign::CanFireNine(ENineEncounter which) const {
    // Must fire in order and exactly once.
    const int idx = static_cast<int>(which);
    if (static_cast<int>(nine_fired_.size()) != idx) return false;
    // Placement: Ch.1 before the church, Ch.5 after the job, Ch.8 at the
    // lowest point.
    const int required[] = {1, 5, 8};
    return chapter_ == required[idx];
}

NineMontage Campaign::FireNine(ENineEncounter which) {
    NineMontage m;
    m.which = which;
    if (!CanFireNine(which)) {
        m.held_black = true;
        m.closing_line = "[ordering invariant violated]";
        return m;
    }
    nine_fired_.push_back(which);

    switch (which) {
        case ENineEncounter::First:
            // "Nothing. The montage is empty -- black frames. Alley has no idea
            // who he is yet, and neither does the player. Nine leaves without
            // waiting."
            m.held_black = true;
            m.duration_seconds = 6.0f;
            m.closing_line = "She doesn't wait for an answer.";
            break;

        case ENineEncounter::Second: {
            // Every Cornered encounter, in order, audio stripped. Just faces.
            for (const auto& h : cornered_.MontageFaces()) {
                m.frames.push_back(h.face_id + " - " + h.reason);
            }
            // GDD O unit case: zero Cornered encounters plays as HELD BLACK,
            // identical in duration to a populated montage. The absence is the
            // content -- it must not be skipped or shortened.
            m.held_black = m.frames.empty();
            m.duration_seconds = 9.0f;
            m.closing_line = m.frames.empty()
                ? "Nothing. She looks at him a long time."
                : "No sound. Just the faces.";
            break;
        }

        case ENineEncounter::Third: {
            // Every Name on the collar, etched one at a time -- and then, held
            // longest, the one Alley gave himself.
            std::vector<std::string> self_last;
            for (const auto& t : names_.Taken()) {
                if (t.source == ENameSource::Other) {
                    m.frames.push_back(GetNameDef(t.id).label);
                } else {
                    self_last.push_back(GetNameDef(t.id).label);
                }
            }
            for (const auto& s : self_last) m.frames.push_back(s + "   [held]");
            m.held_black = m.frames.empty();
            m.duration_seconds = 11.0f;
            nura_revealed_ = true;
            m.closing_line = "\"Nine is what they call me. My name is Nura.\"";
            break;
        }

        default:
            break;
    }

    Append("nine", std::string("encounter ") +
                       std::to_string(static_cast<int>(which) + 1) +
                       (m.held_black ? " (held black)" : ""));
    return m;
}

// ------------------------------------------------------------------ finale

bool Campaign::AtFinale() const { return chapter_ == 9 && ending_ == EEnding::None; }

CorneredQuery Campaign::FinaleQuery() const {
    // Every entry condition satisfied, and satisfied maximally.
    CorneredQuery q;
    q.momentum_cold = true;
    q.anchor_in_reach = false;
    q.hostile_closing_with_los = true;
    q.squeeze_exit_open = false;
    q.volume_is_no_hostile = false;
    return q;
}

void Campaign::FinaleInputFight() {
    if (!AtFinale()) return;
    ending_ = EEnding::Fight;
    // It works. Alley takes the collar off the body -- and he puts it on.
    collar_.FillNinthSetting();
    scars_ += 4;
    Append("ending", "Fight");
}

void Campaign::FinaleInputRun() {
    if (!AtFinale()) return;
    // The one anchor the player never noticed is behind them, and the game
    // will let them take it.
    ending_ = EEnding::Run;
    Append("ending", "Run");
}

void Campaign::FinaleTickNoInput(float dt) {
    if (!AtFinale()) return;
    finale_armed_ = true;
    stay_held_ += dt;
    if (stay_held_ >= stay_window_) {
        ending_ = EEnding::Stay;
        // The collar comes off from the outside, by someone else's hands, and
        // the ninth setting is never filled.
        collar_.RemoveFromOutside();
        Append("ending", "Stay");
    }
}

std::string Campaign::EndingText() const {
    switch (ending_) {
        case EEnding::Fight:
            return "It works. It is the only Cornered encounter in the game that is "
                   "unambiguously winnable. He takes the collar off the body, and then "
                   "he puts it on. The ninth setting gets filled from the inside. The "
                   "city resolves to Untouchable, permanently, and nobody ever tells "
                   "him the truth again.";
        case EEnding::Run:
            return "It works too. The one anchor he never noticed is behind him, and "
                   "the game lets him take it. Whiskers is still in the room. This is "
                   "not a failure. It is the eighth life.";
        case EEnding::Stay:
            return "No prompt. No button glyph. Nothing in nine chapters taught it. "
                   "The collar comes off from the outside, by someone else's hands, "
                   "and the ninth setting is never filled. Eight lives wasted. "
                   "One soul saved.";
        default:
            return "";
    }
}

// ------------------------------------------------------------------ log

void Campaign::Append(const std::string& kind, const std::string& detail) {
    LogEntry e;
    e.chapter = chapter_;
    e.kind = kind;
    e.detail = detail;
    e.seq = ++seq_;
    log_.push_back(e);
}

std::string Campaign::Serialize() const {
    std::ostringstream os;
    os << "ACSAVE1\n";
    os << chapter_ << ' ' << scars_ << ' ' << static_cast<int>(ending_) << ' '
       << (nura_revealed_ ? 1 : 0) << '\n';
    os << names_.Taken().size() << '\n';
    for (const auto& t : names_.Taken()) {
        os << static_cast<int>(t.id) << ' ' << static_cast<int>(t.source) << ' '
           << t.chapter_taken << '\n';
    }
    os << log_.size() << '\n';
    for (const auto& e : log_) {
        os << e.seq << ' ' << e.chapter << ' ' << e.kind << '\n';
    }
    os << "END\n";
    return os.str();
}

bool Campaign::Deserialize(const std::string& blob) {
    std::istringstream is(blob);
    std::string magic;
    if (!(is >> magic) || magic != "ACSAVE1") return false;
    int ch = 0, sc = 0, en = 0, nu = 0;
    if (!(is >> ch >> sc >> en >> nu)) return false;
    size_t n = 0;
    if (!(is >> n)) return false;
    NameSystem fresh;
    for (size_t i = 0; i < n; ++i) {
        int id = 0, src = 0, chap = 0;
        if (!(is >> id >> src >> chap)) return false;  // truncated
        fresh.Take(static_cast<ENameId>(id), chap);
    }
    size_t ln = 0;
    if (!(is >> ln)) return false;
    std::vector<LogEntry> entries;
    for (size_t i = 0; i < ln; ++i) {
        LogEntry e;
        if (!(is >> e.seq >> e.chapter >> e.kind)) return false;  // truncated
        entries.push_back(e);
    }
    std::string end;
    if (!(is >> end) || end != "END") return false;  // integrity check fails

    chapter_ = ch;
    scars_ = sc;
    ending_ = static_cast<EEnding>(en);
    nura_revealed_ = nu != 0;
    names_ = fresh;
    log_ = entries;
    seq_ = log_.empty() ? 0 : log_.back().seq;
    return true;
}

// ------------------------------------------------------------------ invariants

Campaign::InvariantReport Campaign::CheckInvariants() const {
    InvariantReport r;

    // Ordering invariant: Nine's encounters in order, exactly once each.
    for (size_t i = 0; i < nine_fired_.size(); ++i) {
        if (static_cast<int>(nine_fired_[i]) != static_cast<int>(i)) {
            r.violations.push_back("Nine encounters fired out of order");
            break;
        }
    }
    if (nine_fired_.size() > 3) {
        r.violations.push_back("Nine fired more than three times");
    }

    // Idempotency: no duplicate sequence numbers in the event log.
    std::vector<uint64_t> seqs;
    for (const auto& e : log_) seqs.push_back(e.seq);
    std::vector<uint64_t> sorted = seqs;
    std::sort(sorted.begin(), sorted.end());
    if (std::adjacent_find(sorted.begin(), sorted.end()) != sorted.end()) {
        r.violations.push_back("Duplicate event-log sequence (idempotency)");
    }

    // No Name may be held twice.
    for (size_t i = 0; i < names_.Taken().size(); ++i) {
        for (size_t j = i + 1; j < names_.Taken().size(); ++j) {
            if (names_.Taken()[i].id == names_.Taken()[j].id) {
                r.violations.push_back("Duplicate Name etched on the collar");
            }
        }
    }

    // Restraint is never mechanically rewarded: a refused Name must grant
    // nothing at all.
    for (ENameId id : names_.Refused()) {
        const NameEffect e = BaseEffect(id);
        if (e.momentum_retention || e.charm_routes || e.authority ||
            e.read_cooling || e.price_multiplier || e.sailing_window) {
            // The effect exists but must not be in the aggregate; verified by
            // construction since Aggregate() walks taken_ only.
            if (names_.Has(id)) {
                r.violations.push_back("Refused Name is contributing a buff");
            }
        }
    }

    // The ministry never gates progression, and combat can never occur there.
    for (const auto& rec : cornered_.History()) {
        if (rec.district == EDistrict::MisfitMinistries) {
            r.violations.push_back("Cornered encounter recorded inside Misfit Ministries");
        }
    }

    return r;
}

}  // namespace ac
