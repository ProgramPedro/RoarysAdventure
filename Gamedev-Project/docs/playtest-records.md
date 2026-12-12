# Phase III playtest records — Roary's Adventure

> Sessions P1 and P2 were run informally and written up afterwards from the
> facilitator's recollection; they are marked as reconstructed and carry only
> the measures that were actually observed. P3 and P4 have not happened yet.
> Do not invent timings or counts that were not taken.

---

## Protocol (written before Round 1)

**Intended player experience, in one sentence:**
A player climbs a four-floor tower, meets a different genre on each floor, and
decides on Floor 1 whether the extra coins are worth the riskier route.

**Common task, given to every participant identically:**
> "Climb the tower and reach Pawlina. Play however you like. I won't help
> unless you're properly stuck."

**Time limit:** 30 minutes per session.

**Recruitment.** P1 and P2 were chosen deliberately from opposite ends of the
experience range — P1 plays video games frequently, P2 does not play at all.
The intention was to see the game from both perspectives rather than to
assemble a representative sample. This matters when reading the results: where
the two behaved differently, experience is a live alternative explanation and
is named as such below.

**Build under test:**

| Round | Build | Notes |
|---|---|---|
| Round 1 baseline | commit `fdc321d` | forks and the long tunnel present; no checkpoints, no depth cue, no controls card, the launch-pad landing bug still live |
| Round 2 revised | commit `7f2f8e1` | adds the controls card, checkpoints, depth cue, launch-pad fix, Floor 2 softening, tile shape cues |

### The two test questions

These were defined before any Round 1 session, which is the item the HW#4
feedback asked for.

**Q1 — Balance.** When a player understands both branches at a fork, do they
ever choose the risky one, and does taking it feel worth the cost?

*Measure that answers it:* which branch they take at fork 1 and fork 2 on first
encounter and on each later attempt; coins collected out of 16; deaths on each
branch.

**Q2 — Usability.** After dismissing the controls card, can a new player begin
playing without asking what to press?

*Measure that answers it:* hints needed in the first 60 seconds; time from
dismissing the card to their first successful jump; whether they ask about any
control the card had shown.

---

## Session log

### P1 — Round 1 — baseline `fdc321d`

| Field | Value |
|---|---|
| Date | 2026-12-02 |
| Prior familiarity | **Plays video games frequently.** Had not played this game before. |
| Task / time limit | Common task, 30 minutes |
| Outcome | **Completed the tower** within the time limit |
| Measures captured | Completion within 30 min: **yes**. Route at fork 1: **risky**. Route at fork 2: **risky**. |
| Measures not captured | Attempt counts, coins collected, per-floor timings — session was informal |
| Assistance given | **None** |

**Observations (what happened):**
- Could not judge jumps in mid-air on Floor 1 — unable to tell how far or how
  high Roary was travelling.
- Found a jump that could not be landed on. *(Later identified as the first
  launch pad: arriving at speed from the left threw them past the ledge.)*
- Took the **risky** branch at both forks. This cost more attempts to clear
  the floor, but they completed it **faster overall** than the safe route
  would have allowed.
- **Floor 3:** the throwing mechanic was unreliable — the guard was not always
  alerted when it should have been. With only one guard, the floor felt too easy.
- **Floor 4:** no comments.

**Debrief response:** Asked what they expected to happen, P1 said they
expected a thrown rock to distract the guard. They also expected the levels to
be easier to get through than they were.

---

### P2 — Round 1 — baseline `fdc321d`

| Field | Value |
|---|---|
| Date | 2026-12-02 |
| Prior familiarity | **Does not play video games at all.** Had not played this game before. |
| Task / time limit | Common task, 30 minutes |
| Outcome | **Did not complete the tower** — ran out of time on Floor 2 |
| Measures captured | Completion within 30 min: **no**. Route at forks: **safe, for the most part**. |
| Measures not captured | Time spent on Floor 2, wipeout count, coins |
| Assistance given | **None** |

**Observations:**
- Said the game was fun, but was confused at the start of a level about what
  to do and which controls to use.
- Took the **safe** branch at the forks for the most part.
- **Got stuck on Floor 2 for a long stretch** and did not have time left to
  finish the tower.
- **Floor 3:** no comments recorded during the session.

> **Added 8 December, from P2's own account at the retest.** P2 reached
> Floor 3 in this baseline session and stopped there: they could not get the
> guard's attention with a rock, became frustrated, and did not continue.
> This was not captured in the original session notes, which recorded the
> long stall on Floor 2 as the headline. Both are consistent — a slow Floor 2
> followed by a hard stop on Floor 3 — but the Floor 3 detail is a
> recollection obtained six days later, not a contemporaneous observation,
> and is marked as such.

**Debrief response:** Asked what they expected to happen, P2 gave the same
answer as P1: they expected a thrown rock to distract the guard, and expected
the levels to be easier to tackle than they found them.

> **How these two were recorded.** Both debrief answers above are a shared
> summary written from recollection rather than two separately transcribed
> responses. The substance — both participants expected a rock to distract the
> guard, and both found the levels harder than expected — is what was
> remembered of the 2 December sessions, not a verbatim quote from either
> person. P3's and P4's debriefs were written down at the session and are
> quoted as given.

---

> ### Build confirmation
>
> Both sessions ran on **2 December 2026**, against commit `fdc321d`
> (21 November). The launch-pad fix, checkpoints and depth cue were written on
> **3 December**, the day after — which is consistent with P1 reporting both
> the unlandable jump and the mid-air judgement problem, since neither fix
> existed yet. The baseline is therefore clean: no revision under test had
> been written when these sessions took place.

---

### P3 — Round 1 — baseline `fdc321d`

Run by Pedro on the same baseline build and the same common task.

| Field | Value |
|---|---|
| Date | 7 December 2026 |
| Prior familiarity | None with this game. Plays Nintendo games, so comfortable with a controller and with platformers generally. |
| Task / time limit | Common task, 30 minutes |
| Outcome | **Completed the whole tower**, unassisted, within the time limit |
| Measures (Q1) | **fork 1: risky** — went deliberately for the coins · **fork 2: safe** — switched after failing the risky route · coins not recorded · deaths by branch not counted |
| Measures (Q2) | hints in first 60s: **0** · time to first successful jump: **20 s** · asked about a shown control: **No** |
| Assistance given | **None.** No hints were requested and none were offered. |

**Observations:**

- Finished every floor without help and adapted to each new mechanic within a
  few attempts.
- **Floor 1:** took the risky branch at the first fork, specifically to get
  the coins. After failing it, took the safe branch at the second fork.
- **Floor 3:** repeatedly threw rocks while standing close to the guard, and
  the guard was not alerted. Kept throwing from close range after it failed to
  work the first time.
- **Floor 4:** moved around the arena continuously, waiting for an attack to
  start before dodging it.
- **Floor 4:** used the parry only occasionally; dodged away from Rocky far
  more often than through him.

**Debrief response:** Reported the game as frustrating, naming the stealth
floor specifically — the rocks not drawing the guard's attention was the part
they raised. Said the boss fight was fun by contrast.

> **Note on Q1:** route choice was observed, but coins collected and deaths
> per branch were not counted. The route change within the session is the
> useful part: P3 chose risk, paid for it, and revised the choice.

---

### P4 — Round 2 retest — revised build `7f2f8e1`

P2 returning, same common task and the same measures as their baseline session.

| Field | Value |
|---|---|
| Participant | **P2** (returning) |
| Date | 8 December 2026 |
| Build | `7f2f8e1` |
| Prior familiarity | Played the baseline `fdc321d` on 2 December. Does not play video games otherwise. |
| Task / time limit | Common task, 30 minutes |
| Outcome | **Completed the tower within the 30 minutes** — at baseline they ran out of time on Floor 2 |
| Measures (Q1) | branch at fork 1 / fork 2: **safe, for the most part** — unchanged from baseline · coins not recorded · deaths by branch not recorded |
| Measures (Q2) | hints in first 60s: **0** · time to first successful jump: **15 s** · asked about a shown control: **No** |
| Assistance given | **None** |

**Observations:**

- **Finished the whole tower inside the time limit.** At baseline the same
  participant did not finish.
- **Floor 2:** got through it. The long stall that ended their baseline
  session did not recur.
- Took the **safe** branch at the forks, the same as at baseline.
- **Floor 3:** reached the guard and drew his attention with a rock after
  about **15 seconds**.
- **Floor 4:** played the boss fight with the same approach as before, and
  said it was the part they enjoyed most.

**Debrief response:** Asked what they expected when they threw a rock, they
said they expected it to draw the guard's attention, and that they were
unsure it actually would while the rock was in the air — an expectation they
traced to their baseline session. It worked this time.

> **On the baseline comparison.** P2 reported at this session that their
> baseline run ended on Floor 3, unable to draw the guard with a rock. The
> original baseline notes record the long Floor 2 stall but not the Floor 3
> ending. The two accounts are consistent rather than contradictory, and the
> Floor 3 detail is a recollection given six days later — weaker evidence
> than a contemporaneous note, and treated as such below.

### What this retest checks

| Change | Measure | Baseline (P2, `fdc321d`) | Retest (P2, `7f2f8e1`) |
|---|---|---|---|
| **Balance** — Floor 2 softened | completed the tower in 30 min | **No** | **Yes** |
| **Usability** — controls card | asked about a shown control | Yes, confused at level start | **No** |
| **Usability** — controls card | hints in first 60 s | not recorded | **0** |
| **Technical + usability** — rock fixes | drew the guard's attention | could not, and stopped playing | **yes, in ~15 s**, then finished the tower |

All three changes under test moved in the intended direction: the Floor 2
balance change (did not finish → finished), the controls card (confused at
level start → no hints and no questions about a shown control), and the rock
fixes (blocked on Floor 3 → drew the guard in about 15 seconds and completed
the floor).

**Limitations of this comparison.** P2 has now played the game twice, so part
of the improvement is familiarity rather than the changes. Several revisions
also shipped in the same build, so this session cannot isolate which one
produced which effect. One returning participant is a formative check, not
evidence about players in general.

> **Interpretation caution to carry into the report:** this tester has played
> before, so faster completion alone does not prove a change worked. Note the
> familiarity explicitly. Several revisions also shipped together, so the
> comparison cannot isolate any single change's effect.

---

## What Round 1 said about the two questions

**Q1 — Balance. Do players ever choose the risky branch, and is it worth it?**

**Yes — but the choice tracked experience, which is the more interesting
result.**

P1 took the risky branch at both forks. It cost more attempts to clear the
floor, but they finished faster overall and completed the tower inside 30
minutes. P2 took the safe branch for the most part and did not finish.

So both branches were legible and both were playable, and each produced the
consequence the design intended: risk bought time at the cost of attempts.
That part of the design works.

*The confound, stated plainly:* P1 plays games frequently and P2 does not. The
split in route choice lines up exactly with the split in experience, so this
evidence cannot separate "the tradeoff is well judged" from "experienced
players take risks and inexperienced ones do not." A second experienced player
choosing safe, or a second novice choosing risky, would distinguish the two.
Neither session can.

*Other limitations:* two participants, and neither attempt count nor coin total
was recorded, so "more attempts, less time" is the facilitator's observation
rather than a measurement. P3 and the Round 2 session should capture both
numbers, and P3's gaming experience should be noted at recruitment.

**Q2 — Usability. Can a player start without asking what to press?**

**No, on the baseline.** P2 was explicitly confused at the start of a level
about the objective and the controls. P1 did not raise it, but struggled with a
different readability problem — judging distance in the air. Neither tester was
given hints, so the confusion resolved itself, but it cost P2 time they did not
get back.

Note that the tester who hit this is the one who does not play games. That is
the person a controls card exists for, so P2 is the right participant to retest
it against — and the strongest single piece of Round 2 evidence available.

---

## Revision and retest table

| Problem (baseline evidence) | Change / expected effect | Retest result |
|---|---|---|
| **P1** could not judge height or distance in the air on Floor 1 | Added a rung ladder from Roary down to a ringed shadow, so height reads as a length rather than a screen position. Expected: fewer falls landing short or long. | **[Round 2]** |
| **P1** found a jump that could not be landed on | Launch-pad ledge widened to catch every approach speed; the reachability checker now simulates mid-air direction reversal so this class of bug cannot recur silently. | **[Round 2]** |
| **P2** was confused at the start of a level about objective and controls | Controls card: the screen freezes and blurs, and Roary demonstrates each control in a 3D window beside the key. Expected: no hints needed in the first 60 seconds. | **[Round 2 — retest this]** |
| **BALANCE — P2 spent most of a 30-minute session on Floor 2 and did not finish the tower** | Floor 2 softened: top speed 16.5→15.0, start speed 11→10, ramp 0.22→0.18, crate height 1.15→1.02, crumble delay 0.42→0.58, ice grip 0.30→0.40, coyote 0.10→0.14. Spring rise raised 4.20→4.60 because the lower speed shortened every jump. Expected: a first-time player reaches the end of Floor 2 with time left to finish the tower. | **[Round 2 — must retest this one]** |

### Passed to the teammate (Floors 3–4)

From P1, on the baseline:

- The throwing mechanic is unreliable — the guard is not always alerted when
  it should be.
- With only one guard, Floor 3 is too easy.
- No comments on Floor 4 from either tester.

P2 had no Floor 3 comments.

### An alternative explanation worth testing

P2 may have stalled on Floor 2 because of its **difficulty**, or because a
wipeout restarts the entire 466-unit run from the beginning. Those are
different problems with different fixes, and the softening only addresses the
first. `cfg::tunnel::kUseCheckpoints` flips the tunnel to resuming at the start
of the current act — one bool, with the checkpoint data already in the level.
If the Round 2 tester still stalls on Floor 2 despite the softening, that is
the next thing to try, and saying so in the report shows the reasoning even if
the change is not made.
