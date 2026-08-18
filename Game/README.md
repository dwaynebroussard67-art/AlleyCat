# ALLEY CAT — Game

*Eight Lives Wasted — One Soul Saved*

A 3D action-platformer whose combat system exists to be avoided. This directory
is the implementation of the systems bible in
[`ALLEY_CAT_Game_Design_Document.pdf`](../ALLEY_CAT_Game_Design_Document.pdf).

---

## Run it right now

```bash
bash Game/Scripts/build_and_verify.sh    # build, verify, playtest
/tmp/alleycat/acserver 8080 Game/Source/AlleyCat/Playable
```

Then open `http://localhost:8080`.

---

## The architecture, and why it is shaped this way

The load-bearing decision: **every gameplay rule lives in engine-agnostic C++
that has no Unreal dependency at all.**

```
Game/Source/AlleyCat/
├── Core/          # ALL gameplay rules. No Unreal headers. STL only.
│   ├── ACTypes    # tiers, reads, names, districts, surfaces, verbs
│   ├── Momentum   # GDD B — the resource the whole game is about
│   ├── Traversal  # GDD B — the anchor solver + pursuit modes
│   ├── Cornered   # GDD C — combat as a failure state
│   ├── Names      # GDD D — progression, replaces XP/skills/gear entirely
│   ├── Collar     # GDD E — recognition, and the power/information inversion
│   ├── Campaign   # GDD I/F/I.2 — chapters, Nine, endings, save, invariants
│   └── Story      # the nine authored chapters + a playable session runner
├── Public/        # UE5 UCLASS wrappers (components, character, subsystem)
├── Private/       # their implementations
├── Tests/         # 101 falsification tests, mapped 1:1 to GDD section O
└── Playable/      # browser harness driving the real core over HTTP
```

**Why the split.** A game whose thesis is "combat must never be optimal" needs
that claim to be *testable*, not merely asserted in a design doc. Because the
rules carry no engine dependency, the same translation units that Unreal
compiles are compiled by `g++` and hammered by a verification suite and an
automated playtest driver in about twelve seconds. The UE layer is a thin
translation shell: components own no rules, only presentation and input
routing.

This is also why the browser build exists. It is not a prototype of a different
game — it is *this* game's actual decision logic, playable, so the systems can
be felt and falsified without an engine install.

---

## The systems

### Momentum (GDD B) — *pillar 1: momentum is safety*
Four tiers (Cold → Warm → Hot → Sailing) driven by chained traversal anchors.
Never shown to the player as a number: it is surfaced through camera distance,
FOV, and how far the city's audio ducks. A hysteresis band prevents tier
flicker, because flicker would make the audio layers stutter.

Standing still is never viable — being grounded >3s forces Cold unconditionally,
and Cold is the first of the four Cornered conditions.

### Cornered (GDD C) — *pillar 2: combat is the failure state*
**There is no attack function in the codebase.** `ApplyDefensive()` returns
`false` unless the systems have already judged that traversal failed. A designer
cannot bind an attack in Blueprint because there is nothing to bind.

Combat opens only when all four hold simultaneously: Momentum is Cold, no anchor
in reach, a hostile closing with LOS, and no unblocked Squeeze exit. The
ministry's no-hostile flag is an absolute veto checked before anything else.

### Names (GDD D) — *pillar 3: names are mechanics*
Replaces XP, skill trees and gear entirely. Taking a Name grants a real,
permanent buff **and** a real cost. Self-applied Names are **double strength**
and cannot be removed before the final chapter — the game's thesis, expressed
as a balance rule. Refusal grants *nothing* except optionality: unetched space
on the collar, which the endgame reads.

### The Collar (GDD E) — *pillar 4: the city has an opinion*
Not a scalar reputation meter. Five postures resolved per-NPC from names,
cumulative violence, chapter and district. The inversion that makes it work:
**power is anti-correlated with information.** `Untouchable` yields 10/100,
`Dangerous` yields 0, and `Unreadable` — the state a cat nobody can label
occupies — yields 80. The verified playtest numbers:

| run | information yields across the campaign | ending |
|---|---|---|
| restrained | 80, 80, 81, 81, 100, 100 | Stay |
| violent | 80, 80, 26, 26, 74, 74 | Fight |

### Nine (GDD F)
Three encounters, in order, exactly once — asserted as a release-blocking
invariant. The montage is assembled at runtime from the player's own telemetry.
On a zero-Cornered run the second montage is **held black for the identical
duration**: the absence is the content, and it must never be shortened.

### The ending (GDD I.2)
The finale is the most complete Cornered state in the game. Three inputs are
live: **Fight** (works, fills the ninth setting from the inside), **Run**
(works, framed as the eighth life), and **Stay** — which has no prompt, no
button glyph, and no tutorial. It is expressed in code as the *absence* of
input for longer than feels survivable. Any input at all forecloses it.

---

## Verification

Two gates, both run by `build_and_verify.sh`.

**Unit / systemic — 101 checks** (`Tests/ACTests.cpp`), IDs mapped to GDD
section O. Boundary cases: zero anchors in the forward cone, occlusion
mid-leap, tier oscillation, simultaneous corridor entry, all-names-taken
clamping, corrupt and truncated saves, checkpoint idempotency.

**End-to-end — 14 checks** (`Scripts/playtest.py`). Plays complete campaigns
under different policies and asserts the headline claims hold across a real
playthrough, which is where the interesting bugs actually were.

### Bugs the verification actually caught

These are documented because each one survived the layer above it:

1. **Voice drift was unreachable.** Thresholds were authored for a 12–20hr
   encounter budget; the shipped slice affords ~4 pinch-points, so the Cold
   register could never play. A unit test of `Voice()` would have happily
   confirmed a threshold no real playthrough can reach. Only the end-to-end
   run found it. Thresholds are now documented as a function of encounter
   budget, to be re-derived when content changes.
2. **Cross-session state corruption.** The wet-surface half-credit counter in
   `Momentum::OnAnchorTaken` was a `static thread_local` — process-global state
   shared by every instance, making playthroughs non-reproducible. Found by the
   same input producing different scar counts on repeat runs.
3. **The cost model silently did nothing on the violent path.** The fight
   branch never resolved its encounter, so exchanges were never written to
   history and scarring never accumulated — while the *escape* path resolved
   correctly. The one path the entire cost model exists to punish was the one
   path it wasn't measuring. Scars on a violent run went 4 → 16 once fixed.

---

## Building in Unreal

Requires UE 5.4. Open `Game/AlleyCat.uproject` and let it compile the module,
or generate project files and build the `AlleyCatEditor` target.

`AlleyCat.Build.cs` adds `Core/` to the public include path, so the same
sources compile into the game module. The wrappers:

| Class | Wraps | Notes |
|---|---|---|
| `UACMomentumComponent` | `ac::Momentum` | broadcasts tier changes; drives camera/FOV/audio duck |
| `UACCorneredComponent` | `ac::CorneredSystem` | evaluates the four conditions each tick |
| `UACCollarComponent` | `ac::Collar` + `ac::NameSystem` | Read + Name buffs, drives collar materials |
| `UACCampaignSubsystem` | `ac::Campaign` | persists across level loads; Nine, endings, save |
| `AACAlleyCharacter` | — | one context-sensitive traverse button, no attack binding |
| `AACAnchorActor` | — | the primary level-design dial: anchor density |
| `AACEncounterVolume` | — | cook-time assert that no-hostile volumes contain no hostiles |

### Still to do for a shippable slice
- Art, animation, audio, and VO in three hardness registers (no binary assets
  are checked in — the greybox is authored via `AACAnchorActor` placement).
- Dialogue-graph asset + the automated pass asserting every node has a valid
  variant for all reachable Name bitmasks (GDD O, integration level).
- The Stay-window tuning pass against real playtest data (GDD M.1 — deliberately
  unresolved until that data exists; currently 11s).
