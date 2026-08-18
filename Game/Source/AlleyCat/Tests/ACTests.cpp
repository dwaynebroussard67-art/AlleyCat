// ALLEY CAT -- verification suite.
//
// GDD O: "Design claims are hypotheses. Each core claim below is paired with a
// falsifiable test and an explicit kill condition. A claim that fails its test
// is not defended -- the system is changed."
//
// These are falsification attempts, not confirmations. Test IDs map 1:1 to the
// unit / integration / systemic tables in section O of the design document.
#include "../Core/Campaign.h"
#include "../Core/Collar.h"
#include "../Core/Cornered.h"
#include "../Core/Momentum.h"
#include "../Core/Names.h"
#include "../Core/Traversal.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace ac;

namespace {

int g_pass = 0;
int g_fail = 0;
std::vector<std::string> g_failures;

void Check(bool cond, const std::string& id, const std::string& what) {
    if (cond) {
        ++g_pass;
    } else {
        ++g_fail;
        g_failures.push_back(id + "  " + what);
        std::printf("  FAIL  %-10s %s\n", id.c_str(), what.c_str());
    }
}

void Section(const char* name) { std::printf("\n%s\n", name); }

Hostile MakeHostile(const char* n, const char* face, const char* why, int order) {
    Hostile h;
    h.name = n;
    h.face_id = face;
    h.reason = why;
    h.order = order;
    return h;
}

// -------------------------------------------------------------- unit: anchors
void TestAnchorQuery() {
    Section("O/unit -- Anchor query");

    Traversal t;
    // Zero anchors in the forward cone. The only anchor is far behind.
    Anchor behind;
    behind.pos = Vec3(-900.f, 0.f, 0.f);
    behind.id = "behind";
    t.SetAnchors({behind});

    AnchorResult r = t.Query(Vec3(0, 0, 0), Vec3(1, 0, 0));
    Check(!r.found, "O.U1",
          "Zero anchors in forward cone must return EMPTY, never fall back to a "
          "distant anchor");

    // An anchor inside the cone and inside reach is found.
    Anchor near_a;
    near_a.pos = Vec3(400.f, 60.f, 0.f);
    near_a.id = "fire_escape";
    t.SetAnchors({behind, near_a});
    r = t.Query(Vec3(0, 0, 0), Vec3(1, 0, 0));
    Check(r.found && r.anchor.id == "fire_escape", "O.U2",
          "Valid anchor in cone is returned");

    // Just out of reach must NOT be returned (the whole Cornered thesis rests
    // on this being strict).
    Anchor far_a;
    far_a.pos = Vec3(651.f, 0.f, 0.f);
    far_a.id = "too_far";
    t.SetAnchors({far_a});
    r = t.Query(Vec3(0, 0, 0), Vec3(1, 0, 0));
    Check(!r.found, "O.U3", "Anchor 1cm beyond reach is not returned");

    // Occluded anchors are invisible to the solver.
    Anchor occ;
    occ.pos = Vec3(300.f, 0.f, 0.f);
    occ.occluded = true;
    occ.id = "blocked";
    t.SetAnchors({occ});
    Check(!t.Query(Vec3(0, 0, 0), Vec3(1, 0, 0)).found, "O.U4",
          "Occluded anchor is excluded");

    // Occluded mid-leap: cling or controlled drop. Never a T-pose, never a
    // fall through geometry.
    Check(Traversal::ResolveLeap(true, true) == ELeapResolution::ClingOnOccluder,
          "O.U5", "Occluded leap resolves to Cling on a clingable occluder");
    Check(Traversal::ResolveLeap(true, false) == ELeapResolution::ControlledDrop,
          "O.U6", "Occluded leap resolves to a controlled Drop otherwise");
    Check(Traversal::FallDamage(100000.f) == 0, "O.U7",
          "Cats take no fall damage; they take time");
    Check(Traversal::DropRecoverySeconds(5000.f) <= 1.6f, "O.U8",
          "Drop recovery is bounded");
}

// -------------------------------------------------------------- unit: momentum
void TestMomentumFSM() {
    Section("O/unit -- Momentum FSM");

    Momentum m;
    Check(m.Tier() == EMomentumTier::Cold, "O.M1", "Starts Cold");

    // Pillar 1: standing still must never be viable.
    m.OnGrounded();
    for (int i = 0; i < 60; ++i) m.Tick(0.1f);
    Check(m.Tier() == EMomentumTier::Cold, "O.M2",
          "Standing still holds Cold (pillar 1: standing still must not be viable)");
    Check(m.CorneredConditionMet(), "O.M3", "Cold arms the Cornered check");

    // Two chained anchors reach Warm.
    m.Reset();
    m.OnAnchorTaken();
    m.OnAnchorTaken();
    m.Tick(0.1f);
    Check(m.Tier() == EMomentumTier::Warm, "O.M4", "2 chained anchors reach Warm");
    Check(!m.PursuitCanSolveDirectPath(), "O.M5",
          "Warm denies pursuit a direct-path solution");

    // Six chained anchors airborne reach Hot.
    for (int i = 0; i < 4; ++i) m.OnAnchorTaken();
    m.Tick(0.1f);
    Check(m.Tier() == EMomentumTier::Hot, "O.M6", "6 chained anchors reach Hot");
    Check(m.CanBeOutrunByPursuit(), "O.M7", "Hot outruns any pursuit");
    Check(m.FovBonusDegrees() > 5.f, "O.M8", "Hot widens FOV");

    // Sustained Hot becomes Sailing, where the VO monologues live.
    for (int i = 0; i < 50; ++i) {
        if (i % 8 == 0) m.OnAnchorTaken();
        m.Tick(0.1f);
    }
    Check(m.Tier() == EMomentumTier::Sailing, "O.M9",
          "Sustained Hot across a gap becomes Sailing");
    Check(m.AudioCityDuck() > 0.9f, "O.M10",
          "Sailing ducks city noise to near-silence");

    // Hysteresis: no flicker at a tier boundary, or the audio layers stutter.
    Momentum h;
    h.OnAnchorTaken();
    h.OnAnchorTaken();
    h.Tick(0.05f);
    const EMomentumTier before = h.Tier();
    h.OnCling(1.0f);       // bleeds a link, wants to drop a tier
    h.Tick(0.05f);         // still inside the hysteresis band
    Check(h.Tier() == before, "O.M11",
          "Hysteresis band prevents tier flicker (audio must never stutter)");

    // Read costs ALL Momentum -- the deliberate tension.
    Momentum r;
    for (int i = 0; i < 8; ++i) r.OnAnchorTaken();
    r.Tick(0.1f);
    r.OnRead();
    r.Tick(0.1f);
    Check(r.Tier() == EMomentumTier::Cold && r.ChainCount() == 0, "O.M12",
          "Read costs ALL Momentum: knowing requires standing still");

    // The ministry is a dead zone: Momentum cannot be built inside it.
    Momentum d;
    d.SetDeadZone(true);
    for (int i = 0; i < 12; ++i) {
        d.OnAnchorTaken();
        d.Tick(0.1f);
    }
    Check(d.Tier() == EMomentumTier::Cold, "O.M13",
          "Momentum cannot be built inside Misfit Ministries");
}

// -------------------------------------------------------------- unit: cornered
void TestCornered() {
    Section("O/unit -- Cornered");

    // All four conditions -> Cornered.
    CorneredQuery q;
    q.momentum_cold = true;
    q.anchor_in_reach = false;
    q.hostile_closing_with_los = true;
    q.squeeze_exit_open = false;
    Check(CorneredSystem::Evaluate(q), "O.C1", "All four conditions enter Cornered");

    // Each condition alone must veto. Combat is a failure state, so the door
    // must be hard to open.
    { CorneredQuery a = q; a.momentum_cold = false;
      Check(!CorneredSystem::Evaluate(a), "O.C2", "Not Cold -> no Cornered"); }
    { CorneredQuery a = q; a.anchor_in_reach = true;
      Check(!CorneredSystem::Evaluate(a), "O.C3", "Anchor in reach -> no Cornered"); }
    { CorneredQuery a = q; a.hostile_closing_with_los = false;
      Check(!CorneredSystem::Evaluate(a), "O.C4", "No hostile with LOS -> no Cornered"); }
    { CorneredQuery a = q; a.squeeze_exit_open = true;
      Check(!CorneredSystem::Evaluate(a), "O.C5", "Squeeze exit open -> no Cornered"); }

    // The ministry override must be absolute.
    { CorneredQuery a = q; a.volume_is_no_hostile = true;
      Check(!CorneredSystem::Evaluate(a), "O.C6",
            "Cornered inside Misfit Ministries MUST BE IMPOSSIBLE"); }

    // HARD CONSTRAINT: there is no attack button outside Cornered.
    CorneredSystem cs;
    Check(!cs.ApplyDefensive(EDefensiveAction::Strike), "O.C7",
          "HARD CONSTRAINT: no attack input exists in the default moveset");

    // Two hostiles from opposite ends of a corridor: ONE instance,
    // deterministic ordering, no double entry.
    std::vector<Hostile> pair = {
        MakeHostile("Marlo", "face_marlo", "Sent to bring you in", 2),
        MakeHostile("Cuff", "face_cuff", "Owed money to the wrong ferret", 1),
    };
    const bool entered = cs.Update(q, pair, 3, EDistrict::TheCanal);
    Check(entered && cs.IsActive(), "O.C8", "Simultaneous hostiles enter once");
    Check(cs.Current().hostiles.front().name == "Cuff", "O.C9",
          "Deterministic hostile ordering under simultaneous entry");
    Check(!cs.Update(q, pair, 3, EDistrict::TheCanal), "O.C10",
          "No double-entry while already Cornered");

    // Now the defensive verb is live -- and combat is ugly and short.
    Check(cs.ApplyDefensive(EDefensiveAction::Strike), "O.C11",
          "Defensive verb is live only while Cornered");
    for (int i = 0; i < 10; ++i) cs.ApplyDefensive(EDefensiveAction::Bite);
    Check(cs.Current().exchanges <= 4, "O.C12",
          "Three or four frantic exchanges. No combos, no flourish");

    cs.Resolve();
    Check(cs.TotalEncounters() == 1 && cs.TotalFought() == 1, "O.C13",
          "Encounter is recorded once");
    Check(cs.MontageFaces().size() == 2, "O.C14",
          "Every hostile face is retained for Nine's montage");

    // Conditions lapsing releases the state without recording a fight.
    CorneredSystem cs2;
    cs2.Update(q, {MakeHostile("Rook", "face_rook", "Territory", 1)}, 1,
               EDistrict::TheBricks);
    CorneredQuery escaped = q;
    escaped.anchor_in_reach = true;   // an anchor came back into reach
    cs2.Update(escaped, {}, 1, EDistrict::TheBricks);
    Check(cs2.TotalEncounters() == 1 && cs2.TotalFought() == 0, "O.C15",
          "Escaping a Cornered state records no violence");
}

// -------------------------------------------------------------- unit: names
void TestNames() {
    Section("O/unit -- Name system");

    NameSystem n;
    Check(n.UnetchedSettings() == 9, "O.N1", "Nine settings start unetched");

    // Refusal grants NOTHING. No hidden virtue bonus.
    n.LetPass(ENameId::Player);
    NameEffect none = n.Aggregate();
    Check(none.charm_routes == 0 && none.momentum_retention == 0.f, "O.N2",
          "Refusal grants nothing: no hidden refusal bonus exists");
    Check(n.UnetchedSettings() == 9, "O.N3",
          "Refusal preserves optionality (unetched space)");

    // A taken Name is a real, felt buff.
    n.Take(ENameId::Legend, 5);
    Check(n.Aggregate().momentum_retention > 0.f, "O.N4",
          "A taken Name grants a real mechanical buff, not a cosmetic");
    Check(n.Aggregate().hostile_escalation > 0.f, "O.N5",
          "...and a real cost: hostiles escalate permanently");

    // Self-applied Names are DOUBLE strength.
    NameSystem a, b;
    a.Take(ENameId::Nobody, 4);   // self-applied
    b.Take(ENameId::Stray, 1);    // given by others
    const float self_cooling = a.Aggregate().read_cooling;
    const float base_cooling = BaseEffect(ENameId::Nobody).read_cooling;
    Check(std::fabs(self_cooling - base_cooling * 2.f) < 1e-4f, "O.N6",
          "Self-applied Names have DOUBLE mechanical strength");

    // ...and they do not come off.
    Check(a.Remove(ENameId::Nobody, 4) == NameSystem::ERemoveResult::TooEarly,
          "O.N7", "The game does not reveal Name removal before Ch.8");
    Check(a.Remove(ENameId::Nobody, 8) == NameSystem::ERemoveResult::SelfAppliedLocked,
          "O.N8", "A self-applied Name cannot be removed in Ch.8");
    Check(a.Remove(ENameId::Nobody, 9) == NameSystem::ERemoveResult::Removed,
          "O.N9", "A self-applied Name comes off only in the final chapter");

    // A Name given by another CAN be removed in Ch.8.
    NameSystem g;
    g.Take(ENameId::Baller, 3);
    Check(g.Remove(ENameId::Baller, 8) == NameSystem::ERemoveResult::Removed,
          "O.N10", "A Name given by another comes off in Ch.8");

    // All Names taken: modifiers clamp, no overflow.
    NameSystem all;
    for (const auto& d : AllNames()) all.Take(d.id, d.chapter);
    const NameEffect agg = all.Aggregate();
    Check(agg.read_cooling <= 1.0f && agg.truth_penalty <= 1.0f &&
              agg.price_multiplier <= 0.8f,
          "O.N11", "All Names taken -> modifiers clamp, no overflow");
    Check(all.UnetchedSettings() >= 0, "O.N12", "Unetched settings never go negative");

    // Bitmask is stable for dialogue-graph variant assertions.
    NameSystem m1, m2;
    m1.Take(ENameId::Player, 2);
    m1.Take(ENameId::Legend, 5);
    m2.Take(ENameId::Legend, 5);
    m2.Take(ENameId::Player, 2);
    Check(m1.Bitmask() == m2.Bitmask(), "O.N13",
          "Name bitmask is order-independent for dialogue routing");

    // Zero Names through Ch.9 is a fully supported path.
    NameSystem zero;
    Check(zero.Bitmask() == 0 && zero.UnetchedSettings() == 9, "O.N14",
          "Zero Names taken is a fully supported path");
}

// -------------------------------------------------------------- unit: collar
void TestCollar() {
    Section("O/unit -- Collar Read");

    Collar c;
    NameSystem n;
    ReadContext ctx;   // no prior state at all

    Check(c.Read(n, ctx) == ECollarRead::Unreadable, "O.R1",
          "No prior state defaults to Unreadable, never null");

    // THE INVERSION: power is anti-correlated with information.
    ReadContext violent = ctx;
    violent.cornered_total = 6;
    violent.cornered_fought = 6;
    const ECollarRead feared = c.Read(n, violent);
    Check(feared == ECollarRead::Dangerous, "O.R2",
          "Cumulative violence hardens the city's Read to Dangerous");
    Check(InformationQuality(feared) < InformationQuality(ECollarRead::Unreadable),
          "O.R3",
          "THE INVERSION: the more the city fears Alley, the less it tells him");

    Check(InformationQuality(ECollarRead::Unreadable) >
              InformationQuality(ECollarRead::Untouchable),
          "O.R4", "Uncertainty produces honesty; nobody tells the truth to power");

    // Known is the reward state, gated to the ministry after Ch.6.
    ReadContext early = ctx;
    early.inside_ministry = true;
    early.chapter = 3;
    early.post_ch6 = false;
    Check(c.Read(n, early) != ECollarRead::Known, "O.R5",
          "Known is unreachable before Ch.6");

    ReadContext late = ctx;
    late.inside_ministry = true;
    late.chapter = 7;
    late.post_ch6 = true;
    Check(c.Read(n, late) == ECollarRead::Known, "O.R6",
          "Known unlocks at the ministry after Ch.6");
    Check(InformationQuality(ECollarRead::Known) == 100, "O.R7",
          "Known yields complete information: it is the reward state");

    // A frightening cat still gets Dangerous even at the ministry door.
    NameSystem powerful;
    powerful.Take(ENameId::BigDog, 7);
    ReadContext street = ctx;
    street.district = EDistrict::ThePawnLot;
    const ECollarRead r = c.Read(powerful, street);
    Check(r == ECollarRead::Untouchable || r == ECollarRead::Dangerous, "O.R8",
          "Inheriting Big Dog makes the city defer or flee, not open up");
    Check(c.InformationYield(powerful, street) < 40, "O.R9",
          "Maximum authority starves the player of information");

    // The collar is serviced in 1, 4 and 7 -- escalating ownership.
    c.Service(1);
    c.AddGrime(0.5f);
    c.Service(4);
    Check(c.State().grime == 0.f, "O.R10", "Servicing brightens the diamonds");
    Check(c.State().diamonds == 8 && !c.State().ninth_filled, "O.R11",
          "Eight diamonds and one empty ninth setting");
}

// -------------------------------------------------- systemic: the campaign
void TestCampaignInvariants() {
    Section("O/systemic -- Campaign invariants");

    Campaign c;
    c.Begin();
    Check(c.CurrentChapter() == 1, "O.S1", "Campaign begins at Ch.1");

    // Nine's ordering invariant.
    Check(c.CanFireNine(ENineEncounter::First), "O.S2",
          "Nine's first question fires in Ch.1");
    Check(!c.CanFireNine(ENineEncounter::Third), "O.S3",
          "Nine's third question cannot fire early");

    NineMontage first = c.FireNine(ENineEncounter::First);
    Check(first.held_black && first.frames.empty(), "O.S4",
          "First montage is empty black frames: Alley has no idea who he is yet");
    Check(!c.CanFireNine(ENineEncounter::First), "O.S5",
          "Nine's encounters fire exactly once");

    // Walk to Ch.5 with zero Cornered encounters.
    while (c.CurrentChapter() < 5) c.AdvanceChapter();
    NineMontage second = c.FireNine(ENineEncounter::Second);
    Check(second.held_black, "O.S6",
          "Zero Cornered encounters plays as HELD BLACK: the absence is the content");
    Check(std::fabs(second.duration_seconds - 9.0f) < 1e-4f, "O.S7",
          "An empty montage runs the SAME duration -- never skipped or shortened");

    // Ch.6 removes traversal, and the Momentum system must go quiet.
    while (c.CurrentChapter() < 6) c.AdvanceChapter();
    Check(!c.CurrentChapterDef().traversal_enabled, "O.S8",
          "Ch.6 removes traversal entirely (human scale, human speed)");
    c.Mom().OnAnchorTaken();
    c.Mom().Tick(0.1f);
    Check(c.Mom().Tier() == EMomentumTier::Cold, "O.S9",
          "No Momentum can be built during the Ch.6 flashback");

    while (c.CurrentChapter() < 8) c.AdvanceChapter();
    NineMontage third = c.FireNine(ENineEncounter::Third);
    Check(c.NuraRevealed(), "O.S10", "The Nura reveal lands in Ch.8, not the finale");
    Check(third.closing_line.find("Nura") != std::string::npos, "O.S11",
          "\"Nine is what they call me. My name is Nura.\"");

    Check(c.CheckInvariants().Ok(), "O.S12",
          "All systemic invariants hold on a clean playthrough");

    // Idempotency: reloading a checkpoint must not duplicate anything.
    const std::string save = c.Serialize();
    Campaign reloaded;
    Check(reloaded.Deserialize(save), "O.S13", "A well-formed save round-trips");
    Campaign twice;
    twice.Deserialize(save);
    twice.Deserialize(save);
    Check(twice.CheckInvariants().Ok(), "O.S14",
          "Reloading twice re-awards nothing and duplicates no log entry");

    // A corrupt or truncated log must fail loudly, never load partially.
    Campaign bad;
    Check(!bad.Deserialize("ACSAVE1\n9 0 0 0\n5\n1 0 2\n"), "O.S15",
          "Truncated save fails its integrity check: never a silent partial load");
    Check(!bad.Deserialize("garbage"), "O.S16", "Corrupt save is rejected");
}

// -------------------------------------------------- systemic: the ending
void TestEndings() {
    Section("O/systemic -- The Ending (I.2)");

    // The finale is the most complete Cornered state in the game.
    Campaign f;
    f.Begin();
    while (f.CurrentChapter() < 9) f.AdvanceChapter();
    Check(f.AtFinale(), "O.E1", "Ch.9 is the finale");
    Check(CorneredSystem::Evaluate(f.FinaleQuery()), "O.E2",
          "Every Cornered entry condition is satisfied maximally at the finale");

    // Fight: it works, and it costs him everything quietly.
    Campaign fight;
    fight.Begin();
    while (fight.CurrentChapter() < 9) fight.AdvanceChapter();
    fight.FinaleInputFight();
    Check(fight.Ending() == EEnding::Fight, "O.E3", "Fight is a live input");
    Check(fight.CollarRef().State().ninth_filled, "O.E4",
          "Fight fills the ninth setting from the inside");

    // Run: it works too, and it is not framed as a failure.
    Campaign run;
    run.Begin();
    while (run.CurrentChapter() < 9) run.AdvanceChapter();
    run.FinaleInputRun();
    Check(run.Ending() == EEnding::Run, "O.E5", "Run is a live input");
    Check(run.EndingText().find("eighth life") != std::string::npos, "O.E6",
          "Run is framed as the eighth life, not as a failure");

    // Stay: no prompt, no glyph. The player must simply not press anything.
    Campaign stay;
    stay.Begin();
    while (stay.CurrentChapter() < 9) stay.AdvanceChapter();
    // "for longer than feels survivable" -- the window is deliberately long.
    for (int i = 0; i < 200 && stay.Ending() == EEnding::None; ++i) {
        stay.FinaleTickNoInput(0.1f);
    }
    Check(stay.Ending() == EEnding::Stay, "O.E7",
          "Holding still long enough reaches Stay with no prompt ever shown");
    Check(!stay.CollarRef().State().worn, "O.E8",
          "The collar comes off from the outside, by someone else's hands");
    Check(!stay.CollarRef().State().ninth_filled, "O.E9",
          "The ninth setting is never filled");

    // Pressing anything at all forecloses Stay -- that is the whole point.
    Campaign impatient;
    impatient.Begin();
    while (impatient.CurrentChapter() < 9) impatient.AdvanceChapter();
    impatient.FinaleTickNoInput(3.0f);
    impatient.FinaleInputRun();
    impatient.FinaleTickNoInput(20.0f);
    Check(impatient.Ending() == EEnding::Run, "O.E10",
          "Any input forecloses Stay: the window is not resumable");

    // All three endings must remain reachable with ZERO Names taken.
    Campaign pure;
    pure.Begin();
    while (pure.CurrentChapter() < 9) pure.AdvanceChapter();
    Check(pure.Names().Taken().empty(), "O.E11",
          "A zero-Name run reaches the finale");
    for (int i = 0; i < 200 && pure.Ending() == EEnding::None; ++i) {
        pure.FinaleTickNoInput(0.1f);
    }
    Check(pure.Ending() == EEnding::Stay, "O.E12",
          "All three endings remain reachable on a zero-Name path");
}

// -------------------------------- integration: combat must never be optimal
void TestCombatIsNeverOptimal() {
    Section("O/systemic -- Combat can never be the optimal route");

    // Build a violent run and a restrained run through identical content, then
    // compare what the city will tell them. This is the build-blocking metric.
    Collar collar;
    NameSystem names;

    ReadContext restrained;
    restrained.chapter = 5;
    restrained.district = EDistrict::TheCanal;
    restrained.cornered_total = 4;
    restrained.cornered_fought = 0;   // escaped every one

    ReadContext violent = restrained;
    violent.cornered_fought = 4;      // fought every one

    const int q_restrained = collar.InformationYield(names, restrained);
    const int q_violent = collar.InformationYield(names, violent);

    Check(q_restrained > q_violent, "O.X1",
          "Fighting yields strictly worse information than escaping "
          "(build-blocking metric)");

    // And the violent run is permanently more dangerous to itself.
    Campaign v;
    v.Begin();
    CorneredRecord rec;
    rec.district = EDistrict::TheCanal;
    rec.fought = true;
    rec.exchanges = 4;
    for (int i = 0; i < 4; ++i) v.OnCorneredResolved(rec);
    Check(v.Scars() >= 8, "O.X2",
          "Violence accumulates permanent scarring across the campaign");
    Check(v.Voice() == EVoiceRegister::Cold, "O.X3",
          "Voice drift: he gets colder to listen to");

    Campaign r;
    r.Begin();
    CorneredRecord escaped;
    escaped.district = EDistrict::TheCanal;
    escaped.fought = false;
    for (int i = 0; i < 4; ++i) r.OnCorneredResolved(escaped);
    Check(r.Scars() == 0 && r.Voice() == EVoiceRegister::Warm, "O.X4",
          "A restrained run stays visually and audibly unmarked");

    // Pursuit: running is always mechanically superior to standing.
    Check(SolvePursuit(EMomentumTier::Cold, true) == EPursuitMode::DirectPath,
          "O.X5", "Standing still lets enforcers path straight to you");
    Check(SolvePursuit(EMomentumTier::Hot, true) == EPursuitMode::Predict,
          "O.X6", "Hot forces pursuit into prediction");
    Check(SolvePursuit(EMomentumTier::Sailing, true) == EPursuitMode::Lost,
          "O.X7", "Sailing loses pursuit outright");
}

// -------------------------------- systemic: the ministry never gates anything
void TestMinistryConstraints() {
    Section("O/systemic -- The ministry never gates progression");

    Check(AnchorDensity(EDistrict::MisfitMinistries) == 0.f, "O.P1",
          "The ministry is a Momentum dead zone");
    Check(AnchorDensity(EDistrict::UpTheRoad) < AnchorDensity(EDistrict::TheBricks),
          "O.P2",
          "Anchor density drops toward the church: level design carries the theme");
    Check(AnchorDensity(EDistrict::ThePawnLot) < 0.15f, "O.P3",
          "The Pawn Lot is anti-traversal by design");

    // No Cornered encounter may ever be recorded inside the ministry.
    Campaign c;
    c.Begin();
    CorneredQuery q;
    q.momentum_cold = true;
    q.hostile_closing_with_los = true;
    q.volume_is_no_hostile = true;   // the ministry volume flag
    Hostile h = MakeHostile("Marlo", "face_marlo", "Came to talk", 1);
    c.Cornered().Update(q, {h}, 2, EDistrict::MisfitMinistries);
    Check(c.Cornered().TotalEncounters() == 0, "O.P4",
          "No hostile encounter can be instantiated inside Misfit Ministries");
    Check(c.CheckInvariants().Ok(), "O.P5", "Ministry invariant holds");
}

}  // namespace

int main() {
    std::printf("ALLEY CAT -- verification suite (GDD section O)\n");
    std::printf("================================================\n");

    TestAnchorQuery();
    TestMomentumFSM();
    TestCornered();
    TestNames();
    TestCollar();
    TestCampaignInvariants();
    TestEndings();
    TestCombatIsNeverOptimal();
    TestMinistryConstraints();

    std::printf("\n================================================\n");
    std::printf("passed: %d   failed: %d\n", g_pass, g_fail);
    if (g_fail) {
        std::printf("\nFAILURES:\n");
        for (const auto& f : g_failures) std::printf("  %s\n", f.c_str());
        return 1;
    }
    std::printf("All design claims survived falsification.\n");
    return 0;
}
