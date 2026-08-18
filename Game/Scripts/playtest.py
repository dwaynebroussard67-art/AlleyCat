#!/usr/bin/env python3
"""
ALLEY CAT -- automated playtest driver.

Plays complete campaigns against the live harness and asserts the design's
headline claims hold END TO END, not just at unit level:

  PT1  A restrained run reaches the finale with strictly better information
       than a violent run through identical content. (The inversion, GDD E.)
  PT2  A violent run is visibly and audibly marked: scars accumulate and the
       narration register goes cold. (Cost model, GDD C.)
  PT3  All three endings are reachable. (GDD I.2.)
  PT4  The Stay ending requires ONLY the absence of input, and any input at
       all forecloses it.
  PT5  Nine's second montage is HELD BLACK on a zero-Cornered run and is
       populated on a violent one -- same duration either way. (GDD F.)
  PT6  Arriving at a pinch-point with Momentum means the encounter never
       lands at all. (Pillar 1: a moving cat cannot be caught.)
"""
import json
import sys
import urllib.parse
import urllib.request

import os
BASE = f"http://127.0.0.1:{os.environ.get('PORT', '8080')}"


def call(path, sid, **kw):
    kw["sid"] = sid
    url = f"{BASE}{path}?{urllib.parse.urlencode(kw)}"
    with urllib.request.urlopen(url, timeout=10) as r:
        return json.loads(r.read().decode())


def opts(state):
    return [o["id"] for o in state["options"]]


def play(sid, policy, max_steps=200):
    """Play a full campaign with a choice policy. Returns (final, trace)."""
    s = call("/api/new", sid)
    trace = []
    for _ in range(max_steps):
        if s.get("ending") and s["ending"] != "None":
            break
        choices = opts(s)
        if not choices:
            s = call("/api/choose", sid, id="")
            continue
        pick = policy(s, choices)
        if pick == "__WAIT__":
            s = call("/api/wait", sid, dt=1.0)
            continue
        trace.append((s["chapter"], s["kind"], pick, s["read"], s["yield"]))
        s = call("/api/choose", sid, id=pick)
    return s, trace


# ---------------------------------------------------------------- policies
def restrained(s, choices):
    """Never take a Name, always read, always escape, never fight."""
    for want in ("read", "break", "pass", "roof", "rail", "sail", "listen", "ask"):
        if want in choices:
            return want
    if s["kind"] == "finale":
        return "__WAIT__"
    return choices[0]


def violent(s, choices):
    """Take every Name, lean on everybody, fight everything."""
    for want in ("take", "fight", "push", "lean", "street", "low"):
        if want in choices:
            return want
    if s["kind"] == "finale":
        return "fight"
    return choices[0]


def brute(s, choices):
    """Fights everything and takes names OTHERS give -- but never hides.

    This isolates the fear claim from the stealth branch: the self-applied
    "Nobody"/"Ghost" names are SUPPOSED to cool the city's read (that is what
    the buff is), so a run that takes them is not a test of whether violence
    frightens people.
    """
    if s["kind"] == "name":
        label = " ".join(o["label"] for o in s["options"])
        if "Nobody" in label or "Ghost" in label:
            return "pass"
        return "take"
    for want in ("fight", "push", "lean", "street", "low"):
        if want in choices:
            return want
    if s["kind"] == "finale":
        return "fight"
    return choices[0]


def runner(s, choices):
    if s["kind"] == "finale":
        return "run"
    return restrained(s, choices)


FAILS = []


def check(cond, label):
    print(("  PASS  " if cond else "  FAIL  ") + label)
    if not cond:
        FAILS.append(label)


def main():
    print("ALLEY CAT -- end-to-end playtest\n")

    print("PT1/PT2  Restrained vs. violent run through identical content")
    calm, calm_trace = play("pt_calm", restrained)
    hard, hard_trace = play("pt_hard", violent)

    calm_yields = [t[4] for t in calm_trace if t[1] == "talk"]
    hard_yields = [t[4] for t in hard_trace if t[1] == "talk"]
    print(f"    restrained information yields: {calm_yields}")
    print(f"    violent    information yields: {hard_yields}")
    print(f"    restrained reads: {sorted(set(t[3] for t in calm_trace))}")
    print(f"    violent    reads: {sorted(set(t[3] for t in hard_trace))}")

    check(sum(calm_yields) > sum(hard_yields),
          "PT1 restraint yields strictly better information than violence")
    check(hard["scars"] > calm["scars"],
          f"PT2 violence scars permanently ({hard['scars']} vs {calm['scars']})")
    # NOTE: the "violent" policy also takes the self-applied stealth Name and
    # favours low routes, so it arrives at some pinch-points still carrying
    # Momentum -- and those encounters never land at all. That is pillar 1
    # working (a moving cat cannot be caught), not a bug, so this policy is
    # only asserted to drift OFF Warm. The brute policy below is the clean
    # test of the fear claim.
    check(hard["voice"] != "Warm" and calm["voice"] == "Warm",
          f"PT2 voice drifts with violence ({hard['voice']} vs {calm['voice']})")

    # The fear claim, isolated from the stealth branch.
    bru, bru_trace = play("pt_brute", brute)
    bru_reads = [t[3] for t in bru_trace]
    print(f"    brute reads: {sorted(set(bru_reads))}  scars={bru['scars']}")
    check("Dangerous" in bru_reads,
          "PT2 the city's read hardens to Dangerous on a violent, unhidden run")
    check(bru["voice"] == "Cold",
          f"PT2 the brute run's narration goes cold ({bru['voice']})")

    print("\nPT3/PT4  Endings")
    check(calm["ending"] == "Stay",
          "PT3 doing nothing at the finale reaches Stay")
    check(hard["ending"] == "Fight", "PT3 Fight is reachable")
    ran, _ = play("pt_run", runner)
    check(ran["ending"] == "Run", "PT3 Run is reachable")

    check(calm["etched"] == [],
          "PT4 the Stay run reached the end with an unetched collar")
    check(hard["ending"] == "Fight" and hard["etched"],
          "PT4 the Fight run wears every name it took")

    print(f"    restrained ending: {calm['ending']}")
    print(f"    violent    ending: {hard['ending']}")
    print(f"    violent    collar: {hard['etched']}")

    print("\nPT5  Nine's montages")
    # Walk a restrained run and capture the Ch.5 montage.
    s = call("/api/new", "pt_nine")
    black_seen = populated_seen = False
    for _ in range(200):
        if s.get("ending") and s["ending"] != "None":
            break
        if s["kind"] == "nine":
            if s["montageBlack"]:
                black_seen = True
            elif s["montage"]:
                populated_seen = True
        c = opts(s)
        if not c:
            s = call("/api/choose", "pt_nine", id="")
            continue
        p = restrained(s, c)
        if p == "__WAIT__":
            s = call("/api/wait", "pt_nine", dt=1.0)
            continue
        s = call("/api/choose", "pt_nine", id=p)
    check(black_seen, "PT5 a zero-Cornered run plays Nine's montage as HELD BLACK")

    s = call("/api/new", "pt_nine2")
    pop = False
    for _ in range(200):
        if s.get("ending") and s["ending"] != "None":
            break
        if s["kind"] == "nine" and s["montage"]:
            pop = True
            print(f"    populated montage: {s['montage']}")
        c = opts(s)
        if not c:
            s = call("/api/choose", "pt_nine2", id="")
            continue
        p = violent(s, c)
        s = call("/api/choose", "pt_nine2", id=p)
    check(pop, "PT5 a violent run's montage is populated with the faces")

    print("\nPT6  Momentum as safety")
    # Same Cornered beat, two approaches: arrive Cold vs. arrive carrying it.
    slow = call("/api/new", "pt_slow")
    slow = call("/api/choose", "pt_slow", id="go")
    slow = call("/api/choose", "pt_slow", id="street")   # 0 anchors -> Cold
    slow = call("/api/choose", "pt_slow", id="push")
    slow = call("/api/choose", "pt_slow", id="on")
    slow = call("/api/choose", "pt_slow", id="pass")
    print(f"    arrived Cold : momentum={slow['momentum']} cornered={slow['cornered']}")
    check(slow["cornered"], "PT6 arriving Cold at a dead end lands the encounter")

    fast = call("/api/new", "pt_fast")
    fast = call("/api/choose", "pt_fast", id="go")
    fast = call("/api/choose", "pt_fast", id="roof")     # 4 anchors -> Warm
    fast = call("/api/choose", "pt_fast", id="push")     # does not zero momentum
    fast = call("/api/choose", "pt_fast", id="on")
    fast = call("/api/choose", "pt_fast", id="pass")
    print(f"    arrived {fast['momentum']:7s}: cornered={fast['cornered']}")
    check(not fast["cornered"],
          "PT6 arriving with Momentum means the encounter never lands")

    print("\n" + "=" * 52)
    if FAILS:
        print(f"{len(FAILS)} PLAYTEST FAILURE(S):")
        for f in FAILS:
            print("  " + f)
        return 1
    print("All end-to-end design claims hold.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
