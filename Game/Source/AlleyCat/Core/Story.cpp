#include "Story.h"

#include <algorithm>

namespace ac {

namespace {

Option Route(const char* id, const char* label, const char* hint, int anchors,
             EVerb verb = EVerb::AnchorLeap, ESurface s = ESurface::Brick) {
    Option o;
    o.id = id;
    o.label = label;
    o.hint = hint;
    o.anchors = anchors;
    o.verb = verb;
    o.surface = s;
    return o;
}

Option ReadOpt(const char* id, const char* label, const char* hint) {
    Option o;
    o.id = id;
    o.label = label;
    o.hint = hint;
    o.verb = EVerb::Read;
    o.costs_all_momentum = true;
    return o;
}

Option Plain(const char* id, const char* label, const char* hint = "") {
    Option o;
    o.id = id;
    o.label = label;
    o.hint = hint;
    return o;
}

Hostile H(const char* n, const char* face, const char* why, int order) {
    Hostile h;
    h.name = n;
    h.face_id = face;
    h.reason = why;
    h.order = order;
    return h;
}

std::vector<Beat> Build() {
    std::vector<Beat> B;

    auto Add = [&B](Beat b) { B.push_back(std::move(b)); };

    // ===================================================== CH 1
    {
        Beat b;
        b.kind = EBeatKind::Narration;
        b.chapter = 1;
        b.district = EDistrict::TheBricks;
        b.lines = {
            "Eight diamonds. One empty socket. That's what's around my neck, and "
            "that's the first thing anybody sees.",
            "The hood reads it as status. The Big Dog's favorite. The one cat "
            "nobody touches.",
            "I know what it actually is.",
        };
        b.options = {Plain("go", "Go find Whiskers")};
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::Narration;
        b.chapter = 1;
        b.district = EDistrict::TheBricks;
        b.lines = {
            "Whiskers has been gone four days. A rat out of a long sentence "
            "suspiciously early, and then just gone.",
            "The street's running three theories. Two of them are about violence.",
            "The third one is about a church.",
        };
        b.options = {
            Route("roof", "Take the fire escapes", "Dense anchors. Four links, "
                  "clean. You come out on the ridge line above Delacroix.", 4),
            Route("street", "Walk the block", "No anchors on the ground. Slower, "
                  "and the ground is where things find you.", 0, EVerb::Run),
        };
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::Talk;
        b.chapter = 1;
        b.district = EDistrict::TheBricks;
        b.speaker = "Tally, a pigeon on the third-floor rail";
        b.lines = {"She watches me land. She takes her time about it."};
        b.lead_good =
            "\"Four days. He came through here on foot, on purpose, in daylight. "
            "Nobody walks in daylight unless they want to be seen walking. He went "
            "up the road, Alley. Past the pawn lot. Keep going and there's a church "
            "up there now.\"";
        b.lead_poor =
            "\"I don't know anything.\" She's already three rails away. \"I don't "
            "know anything, I said.\"";
        b.lead_none = "She flies before I finish the sentence.";
        b.options = {
            ReadOpt("read", "Read the roost",
                    "Costs all Momentum. Knowing means standing still, and "
                    "standing still is how you get caught."),
            Plain("push", "Just ask her", "Fast. She reads the collar first."),
        };
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::NameOffer;
        b.chapter = 1;
        b.district = EDistrict::TheBricks;
        b.name = ENameId::Stray;
        b.speaker = "Two kittens under the stoop";
        b.lines = {
            "\"That's him. That's the stray that made good.\"",
            "Stray. It's the smallest word anybody's ever put on me. It's also "
            "the only one that was true before the collar.",
        };
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::Cornered;
        b.chapter = 1;
        b.district = EDistrict::TheBricks;
        b.no_anchor_here = true;
        b.hostiles = {
            H("Marlo", "face_marlo", "Sent to remind you whose cat you are", 1),
            H("Pike", "face_pike", "Came along because Marlo came along", 2),
        };
        b.lines = {
            "Dead end. Brick on three sides and a dumpster welded to the fourth.",
            "No anchor. No gap. Marlo fills the mouth of the alley and he's "
            "smiling, because Marlo thinks he's my friend.",
            "The music stops. That's how I know.",
        };
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::Nine;
        b.chapter = 1;
        b.district = EDistrict::UpTheRoad;
        b.nine = ENineEncounter::First;
        b.speaker = "A black cat, sitting where nothing was sitting a second ago";
        b.lines = {"\"How many lives you got left?\""};
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::Narration;
        b.chapter = 1;
        b.district = EDistrict::UpTheRoad;
        b.lines = {
            "There's a window at the end of the strip unit with light coming out "
            "of it, which is more than the rest of this road can say.",
            "Folding chairs. A donated PA. And Whiskers, alive, sitting in the "
            "third row like he belongs there.",
            "I stand in the parking lot for a while.",
            "Then I go home.",
        };
        b.options = {Plain("end", "Leave without going in")};
        Add(b);
    }
    { Beat b; b.kind = EBeatKind::ChapterEnd; b.chapter = 1; Add(b); }

    // ===================================================== CH 2
    {
        Beat b;
        b.kind = EBeatKind::NameOffer;
        b.chapter = 2;
        b.district = EDistrict::UpTheRoad;
        b.name = ENameId::Player;
        b.speaker = "The corner crew, outside the church";
        b.lines = {
            "\"Look who it is. The player himself.\"",
            "They say it like a gift. It costs them nothing to give and it buys "
            "them something to have given it.",
        };
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::Narration;
        b.chapter = 2;
        b.district = EDistrict::MisfitMinistries;
        b.inside_ministry = true;
        b.speaker = "The Iron Scribe";
        b.lines = {
            "The only human left in the world preaches in a hoodie and a flag mask.",
            "\"This ain't a program. This is a rebellion. The darkness is already "
            "here and it's after our babies.\"",
            "Nobody in here is looking at my collar. That is the strangest thing "
            "that has happened to me in nine years.",
            "\"Are you coming?\"",
        };
        b.options = {
            Plain("cover", "Give the cover story",
                  "You're asking about a place. For yourself. Obviously."),
            Plain("nothing", "Say nothing at all",
                  "He waits. He's good at waiting."),
        };
        Add(b);
    }
    { Beat b; b.kind = EBeatKind::ChapterEnd; b.chapter = 2; Add(b); }

    // ===================================================== CH 3
    {
        Beat b;
        b.kind = EBeatKind::Narration;
        b.chapter = 3;
        b.district = EDistrict::TheCanal;
        b.lines = {
            "Why does a rat with a long sentence walk out early?",
            "The canal answers questions if you go down into it. The canal also "
            "has forty-foot walls and one way up at each end.",
        };
        b.options = {
            Route("wall", "Wallrun the west channel",
                  "Wet concrete. Low grip, and the links come slow.", 3,
                  EVerb::Wallrun, ESurface::WetConcrete),
            Route("rail", "Chain-link along the maintenance rail",
                  "Better grip. Longer way around, five links.", 5,
                  EVerb::AnchorLeap, ESurface::ChainLink),
        };
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::Talk;
        b.chapter = 3;
        b.district = EDistrict::ThePawnLot;
        b.speaker = "The Ferret Brothers";
        b.lines = {
            "The pawn lot is flat, open, and has nothing to climb. By design, I "
            "think, though nobody designed it.",
            "They sell information by weight. Not by accuracy.",
        };
        b.lead_good =
            "\"Early release, early release. Somebody vouched. Not money, "
            "somebody's NAME. A human's name, on a form, in a building. Now who do "
            "you know that's got a name a human building recognizes?\"";
        b.lead_poor =
            "\"We don't got nothing for you today, big man. Nothing at all. "
            "You should go on ahead.\" They're already packing the table.";
        b.lead_none = "The table's gone before I get there.";
        b.options = {
            ReadOpt("read", "Read the lot",
                    "You'll see who's watching you. You'll also be standing "
                    "still in the one place with no anchors."),
            Plain("lean", "Lean on them", "Fast. Everything after this is worse."),
        };
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::NameOffer;
        b.chapter = 3;
        b.district = EDistrict::ThePawnLot;
        b.name = ENameId::Baller;
        b.speaker = "The Ferret Brothers";
        b.lines = {"\"Man like you? You're a baller. Prices different for ballers.\""};
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::Cornered;
        b.chapter = 3;
        b.district = EDistrict::ThePawnLot;
        b.no_anchor_here = true;
        b.hostiles = {
            H("Deacon", "face_deacon", "Paid to make the ferrets stop talking", 1),
        };
        b.lines = {
            "Flat lot. No fire escape, no fence, no gap.",
            "I have been in this city my whole life and I have never once "
            "noticed how much of it I get to skip.",
        };
        Add(b);
    }
    { Beat b; b.kind = EBeatKind::ChapterEnd; b.chapter = 3; Add(b); }

    // ===================================================== CH 4
    {
        Beat b;
        b.kind = EBeatKind::Narration;
        b.chapter = 4;
        b.district = EDistrict::UnderTheInterstate;
        b.speaker = "The Big Dog";
        b.lines = {
            "He never raises his voice. That's the whole thing about him. In nine "
            "years I have never once heard him raise his voice.",
            "\"Sit down, son. Let me get that cleaned up for you.\"",
            "Two of his people hold the collar while a third works the grime out "
            "of the settings. I am not allowed to do this myself. It has never "
            "been said out loud that I am not allowed to do this myself.",
            "\"There's one space left on there. You know that?\"",
        };
        b.options = {Plain("ok", "Say thank you")};
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::Narration;
        b.chapter = 4;
        b.district = EDistrict::UnderTheInterstate;
        b.speaker = "Dice";
        b.lines = {
            "There's a kitten by the column. Maybe eleven. One diamond on a band "
            "too big for his neck, and he keeps touching it to make sure it's "
            "still there.",
            "\"You're Alley,\" he says. \"I'm gonna have eight one day.\"",
            "I don't say anything. There isn't anything.",
        };
        b.options = {Plain("go", "Go")};
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::NameOffer;
        b.chapter = 4;
        b.district = EDistrict::UnderTheInterstate;
        b.name = ENameId::Nobody;
        b.speaker = "Alley, to himself";
        b.lines = {
            "Everybody in this city gets to hand me a word and I have to wear it.",
            "So let me pick one. Let me pick the one that means none of you can "
            "reach me. Let me be nobody.",
            "It's the strongest thing I've ever felt. It goes on like it was "
            "made for me.",
        };
        Add(b);
    }
    { Beat b; b.kind = EBeatKind::ChapterEnd; b.chapter = 4; Add(b); }

    // ===================================================== CH 5
    {
        Beat b;
        b.kind = EBeatKind::Narration;
        b.chapter = 5;
        b.district = EDistrict::TheCanal;
        b.lines = {
            "The job is nine blocks and they want it done loud.",
            "Nine blocks is nothing. Nine blocks is the best I've ever felt.",
        };
        b.options = {
            Route("sail", "Take the interstate columns",
                  "Six links, no ground contact. This is Sailing country.", 7),
            Route("low", "Stay low through the channel",
                  "Two links. Safer-looking. Not safer.", 2, EVerb::Wallrun,
                  ESurface::WetConcrete),
        };
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::Cornered;
        b.chapter = 5;
        b.district = EDistrict::TheCanal;
        b.no_anchor_here = true;
        b.hostiles = {
            H("Roach", "face_roach", "Guards the channel gate on nights", 1),
            H("Sill", "face_sill", "Has never once chosen to be here", 2),
        };
        b.lines = {
            "Block six. The channel gate is chained and the walls go up forty "
            "feet of wet nothing.",
            "Two of them. One of them is a kid who very obviously does not want "
            "to be a person who does this.",
        };
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::NameOffer;
        b.chapter = 5;
        b.district = EDistrict::UnderTheInterstate;
        b.name = ENameId::Legend;
        b.speaker = "The crowd, after";
        b.lines = {"\"Nine blocks! That's a legend right there. That's a legend.\""};
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::Nine;
        b.chapter = 5;
        b.district = EDistrict::UnderTheInterstate;
        b.nine = ENineEncounter::Second;
        b.speaker = "Nine";
        b.lines = {"\"How many lives you got left?\""};
        Add(b);
    }
    { Beat b; b.kind = EBeatKind::ChapterEnd; b.chapter = 5; Add(b); }

    // ===================================================== CH 6
    {
        Beat b;
        b.kind = EBeatKind::Narration;
        b.chapter = 6;
        b.district = EDistrict::MisfitMinistries;
        b.inside_ministry = true;
        b.speaker = "The Iron Scribe";
        b.lines = {
            "He tells it straight. No music under it, no lighting change, nobody "
            "leans in.",
            "\"They pulled me out while I was still burning. I asked what I owed "
            "for that. What's the number, what do I pay.\"",
            "\"And I got told: there's still people down there.\"",
            "In here I can't run. There's nothing to run on and nothing chasing "
            "me, and it turns out those are the same problem.",
        };
        b.options = {Plain("listen", "Stay in the chair")};
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::Talk;
        b.chapter = 6;
        b.district = EDistrict::MisfitMinistries;
        b.inside_ministry = true;
        b.speaker = "Whiskers";
        b.lines = {
            "He doesn't look surprised. He's had four weeks to not be surprised.",
        };
        b.lead_good =
            "\"I got out early because he signed for me. A human put his own name "
            "on a form for a rat he never met.\" He looks at my neck. \"Nobody "
            "signed for you, Alley. You got given a collar and told it was a "
            "prize. I been trying to get you up this road for two years.\"";
        b.lead_poor =
            "\"...Yeah. Okay.\" He looks at the collar the whole time, not at me. "
            "\"You should probably go.\"";
        b.lead_none = "He looks at the collar the whole time, not at me.";
        b.options = {
            Plain("ask", "Ask him why he really left",
                  "Known is live in here. He knew you before the collar."),
        };
        Add(b);
    }
    { Beat b; b.kind = EBeatKind::ChapterEnd; b.chapter = 6; Add(b); }

    // ===================================================== CH 7
    {
        Beat b;
        b.kind = EBeatKind::Narration;
        b.chapter = 7;
        b.district = EDistrict::ThePawnLot;
        b.speaker = "The Big Dog";
        b.lines = {
            "\"The ninth one's not a reward, son. I want you to understand that "
            "before you say yes.\"",
            "\"Eight is what I put on you. The ninth one is what you put on "
            "yourself when you take my place. That's how it works. That's how I "
            "got mine.\"",
            "He is warm the entire time. He has never once not been warm to me.",
        };
        b.options = {Plain("hear", "Hear him out")};
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::NameOffer;
        b.chapter = 7;
        b.district = EDistrict::ThePawnLot;
        b.name = ENameId::BigDog;
        b.speaker = "The Cane Corso himself";
        b.lines = {
            "\"Take the name. Big Dog. Nobody in this city ever tells you no "
            "again, and I mean nobody, and I mean ever.\"",
            "It is, tactically, the correct call. It is the strongest thing "
            "anybody has ever offered me. I know exactly what it costs.",
        };
        Add(b);
    }
    { Beat b; b.kind = EBeatKind::ChapterEnd; b.chapter = 7; Add(b); }

    // ===================================================== CH 8
    {
        Beat b;
        b.kind = EBeatKind::Narration;
        b.chapter = 8;
        b.district = EDistrict::UnderTheInterstate;
        b.lines = {
            "Turns out you can take a name off. Somebody has to be willing to "
            "call you something else, and you have to be willing to answer to it.",
            "Turns out that only works for the ones other people gave you.",
            "The one I gave myself doesn't come off. I believed that one.",
        };
        b.options = {Plain("go", "Keep going")};
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::Cornered;
        b.chapter = 8;
        b.district = EDistrict::UnderTheInterstate;
        b.no_anchor_here = true;
        b.hostiles = {
            H("Marlo", "face_marlo", "Still thinks he is your friend", 1),
        };
        b.lines = {
            "Marlo again. Same column, eight chapters later, and this time he "
            "isn't smiling.",
            "\"You made me come get you, Alley. You know I hate that.\"",
            "There's nothing to climb here. There never was. I just always came "
            "through this place fast enough not to notice.",
        };
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::Nine;
        b.chapter = 8;
        b.district = EDistrict::UnderTheInterstate;
        b.nine = ENineEncounter::Third;
        b.speaker = "Nine";
        b.lines = {
            "\"How many lives you got left?\"",
            "For the first time in nine years, I ask somebody something back.",
            "\"...What's your name?\"",
        };
        Add(b);
    }
    { Beat b; b.kind = EBeatKind::ChapterEnd; b.chapter = 8; Add(b); }

    // ===================================================== CH 9
    {
        Beat b;
        b.kind = EBeatKind::Narration;
        b.chapter = 9;
        b.district = EDistrict::UpTheRoad;
        b.lines = {
            "Whiskers is in the room. That's the part they got right.",
            "Momentum: nothing. Anchors: none. Gaps: none. Behind the Corso, the "
            "whole crew, and the road out is the road I came in on.",
            "Camera drops. Score leaves. My ears go flat without asking me.",
            "I know this state. I've known it since the first alley in the first "
            "chapter. It means I ran out of better ideas.",
        };
        b.options = {Plain("finale", "...")};
        Add(b);
    }
    {
        Beat b;
        b.kind = EBeatKind::Finale;
        b.chapter = 9;
        b.district = EDistrict::UpTheRoad;
        b.lines = {
            "Three things are true at once.",
            "I could win this. It would work.",
            "There's an anchor behind me I never noticed. That would work too.",
        };
        b.options = {
            Plain("fight", "Fight", "It works. It is the only Cornered encounter "
                  "in this game that is unambiguously winnable."),
            Plain("run", "Run", "It works too. Whiskers is still in the room."),
        };
        Add(b);
    }

    return B;
}

}  // namespace

const std::vector<Beat>& StoryBeats() {
    static const std::vector<Beat> kBeats = Build();
    return kBeats;
}

// ---------------------------------------------------------------------------

Session::Session() = default;

const Beat& Session::Now() const {
    const auto& beats = StoryBeats();
    static const Beat kEmpty{};
    if (index_ >= beats.size()) return kEmpty;
    return beats[index_];
}

void Session::Start() {
    campaign_.Begin();
    index_ = 0;
    started_ = true;
    EnterBeat();
}

void Session::EnterBeat() {
    extra_lines_.clear();
    montage_.clear();
    montage_black_ = false;
    talk_answered_ = false;
    talk_pushed_ = false;

    const Beat& b = Now();
    if (index_ >= StoryBeats().size()) return;

    // The ministry is a Momentum dead zone, always.
    campaign_.Mom().SetDeadZone(b.inside_ministry ||
                                !campaign_.CurrentChapterDef().traversal_enabled);
    campaign_.Mom().Tick(0.016f);

    switch (b.kind) {
        case EBeatKind::Cornered: {
            // Build the query honestly from the world state. The systems, not
            // the script, decide whether this becomes a fight.
            CorneredQuery q;
            q.momentum_cold = campaign_.Mom().CorneredConditionMet();
            q.anchor_in_reach = !b.no_anchor_here;
            q.hostile_closing_with_los = !b.hostiles.empty();
            q.squeeze_exit_open = false;
            q.volume_is_no_hostile = b.inside_ministry;

            if (campaign_.Cornered().Update(q, b.hostiles, b.chapter, b.district)) {
                extra_lines_.push_back("[ CORNERED ]");
            } else if (!q.momentum_cold) {
                // Arriving Hot means the encounter never lands. This is the
                // whole pillar: a moving cat cannot be caught.
                extra_lines_.push_back(
                    "You come in off the wall still carrying it, and you are past "
                    "them before the shape of the alley even registers. Nothing "
                    "happens here. Nothing was ever going to.");
            }
            break;
        }

        case EBeatKind::Nine: {
            const NineMontage m = campaign_.FireNine(b.nine);
            montage_black_ = m.held_black;
            montage_ = m.frames;
            extra_lines_.push_back(m.closing_line);
            break;
        }

        case EBeatKind::Talk:
            // Deliberately does nothing here. The Read is performed when the
            // player chooses HOW to ask, not when they walk up.
            last_yield_ = 0;
            break;

        default:
            break;
    }
}

void Session::Advance() {
    if (index_ < StoryBeats().size()) ++index_;

    // Chapter transitions.
    while (index_ < StoryBeats().size() &&
           StoryBeats()[index_].kind == EBeatKind::ChapterEnd) {
        campaign_.AdvanceChapter();
        ++index_;
    }
    EnterBeat();
}

void Session::Choose(const std::string& option_id) {
    if (!started_) Start();
    const Beat& b = Now();
    if (index_ >= StoryBeats().size()) return;

    switch (b.kind) {
        case EBeatKind::NameOffer: {
            if (option_id == "take") {
                campaign_.TakeName(b.name);
            } else {
                campaign_.RefuseName(b.name);
            }
            break;
        }

        case EBeatKind::Cornered: {
            if (!campaign_.Cornered().IsActive()) break;

            if (option_id == "fight") {
                // Three or four frantic, ugly exchanges. No combos.
                campaign_.Cornered().ApplyDefensive(EDefensiveAction::Strike);
                campaign_.Cornered().ApplyDefensive(EDefensiveAction::Bite);
                campaign_.Cornered().ApplyDefensive(EDefensiveAction::Strike);
                // BUG FIX: the fight branch previously never resolved the
                // encounter, so it stayed Active forever, its exchanges were
                // never written to history, and the scarring / voice-drift
                // cost model silently did nothing. Breaking out resolved
                // itself, so only the VIOLENT path was under-counted -- i.e.
                // the exact path the cost model exists to punish.
                campaign_.Cornered().Resolve();
            } else {
                campaign_.Cornered().Break();   // Break() resolves internally
            }

            const auto& hist = campaign_.Cornered().History();
            if (!hist.empty()) campaign_.OnCorneredResolved(hist.back());
            break;
        }

        case EBeatKind::Finale: {
            if (option_id == "fight") campaign_.FinaleInputFight();
            else if (option_id == "run") campaign_.FinaleInputRun();
            return;  // the finale does not advance; it ends
        }

        case EBeatKind::Talk: {
            if (talk_answered_) { Advance(); return; }

            if (option_id == "read") {
                // Costs ALL Momentum -- and being Cold is exactly what makes
                // you catchable. Knowing has a price and this is it.
                campaign_.Mom().OnRead();
            } else {
                // Leaning on somebody is fast, and fear is read as fear.
                talk_pushed_ = true;
            }

            const ReadContext ctx = campaign_.MakeReadContext(
                b.district, b.inside_ministry, b.inside_ministry);
            last_yield_ = campaign_.CollarRef().InformationYield(campaign_.Names(), ctx);

            if (talk_pushed_) {
                // Pressing somebody is a worse way to get an answer than
                // reading the room, regardless of what the collar says.
                last_yield_ = static_cast<int>(last_yield_ * 0.45f);
            }
            talk_answered_ = true;
            return;  // stay on the beat; the answer is the next frame
        }

        default: {
            // Route / Narration: apply the traversal cost of the choice.
            for (const Option& o : b.options) {
                if (o.id != option_id) continue;
                if (o.costs_all_momentum) {
                    campaign_.Mom().OnRead();
                } else {
                    for (int i = 0; i < o.anchors; ++i) {
                        campaign_.Mom().OnAnchorTaken(o.surface);
                        campaign_.Mom().Tick(0.35f);
                    }
                    if (o.anchors == 0) {
                        campaign_.Mom().OnGrounded();
                        campaign_.Mom().Tick(3.2f);
                    }
                }
                break;
            }
            break;
        }
    }
    Advance();
}

void Session::Wait(float dt) {
    if (Now().kind != EBeatKind::Finale) return;
    campaign_.FinaleTickNoInput(dt);
}

Frame Session::Current() const {
    Frame f;
    const auto& beats = StoryBeats();
    const bool done = index_ >= beats.size();
    const Beat& b = Now();

    f.chapter = campaign_.CurrentChapter();
    f.chapter_title = campaign_.CurrentChapterDef().title;
    f.district = ToString(b.district);
    f.kind = b.kind;
    f.speaker = b.speaker;
    f.lines = b.lines;

    for (const std::string& s : extra_lines_) f.lines.push_back(s);

    // Talk beats resolve their payload from the Read performed at the moment
    // of asking -- and only after the player has chosen how to ask.
    if (b.kind == EBeatKind::Talk && talk_answered_) {
        if (last_yield_ >= 70) f.lines.push_back(b.lead_good);
        else if (last_yield_ >= 25) f.lines.push_back(b.lead_poor);
        else f.lines.push_back(b.lead_none);
    }

    f.options = b.options;
    if (b.kind == EBeatKind::Talk && talk_answered_) {
        f.options = {Plain("on", "Move on")};
    }
    if (b.kind == EBeatKind::NameOffer) {
        const NameDef& d = GetNameDef(b.name);
        Option take;
        take.id = "take";
        take.label = std::string("Take \"") + d.label + "\"";
        take.hint = std::string(d.buff_text) + "   COST: " + d.cost_text;
        Option pass = Plain("pass", "Let it pass",
                            "Grants nothing at all. Keeps the setting empty, "
                            "which is the only thing restraint ever buys you.");
        f.options = {take, pass};
    }
    if (b.kind == EBeatKind::Cornered && campaign_.Cornered().IsActive()) {
        f.options = {
            Plain("fight", "Fight", "Three or four ugly exchanges. You will "
                  "carry them on the model for the rest of the game."),
            Plain("break", "Break the encirclement", "Take the hit and get out. "
                  "Nothing is recorded against you."),
        };
    } else if (b.kind == EBeatKind::Cornered) {
        f.options = {Plain("on", "Keep moving")};
    }
    if (b.kind == EBeatKind::Nine) {
        f.options = {Plain("on", "...")};
    }

    const ReadContext ctx = campaign_.MakeReadContext(
        b.district, b.inside_ministry, b.inside_ministry);
    f.momentum = ToString(campaign_.Mom().Tier());
    f.chain = campaign_.Mom().ChainCount();
    f.collar_read = ToString(campaign_.CollarRef().Read(campaign_.Names(), ctx));
    f.info_yield = campaign_.CollarRef().InformationYield(campaign_.Names(), ctx);
    f.etched = campaign_.Names().EtchedBand();
    f.unetched = campaign_.Names().UnetchedSettings();
    f.scars = campaign_.Scars();
    f.voice = ToString(campaign_.Voice());
    f.cornered = campaign_.Cornered().IsActive();
    f.montage = montage_;
    f.montage_black = montage_black_;
    f.ending = ToString(campaign_.Ending());
    f.ending_text = campaign_.EndingText();
    f.stay_progress = campaign_.StayWindowSeconds() > 0.f
        ? campaign_.StayHeld() / campaign_.StayWindowSeconds() : 0.f;
    f.over = done || campaign_.Ending() != EEnding::None;

    return f;
}

}  // namespace ac
