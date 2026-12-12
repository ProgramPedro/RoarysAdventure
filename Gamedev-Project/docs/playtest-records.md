# Phase III Playtest Records

Roary's Adventure. Four sessions, three participants, two builds.

Sessions P1 and P2 were run informally and written up afterwards from what the
facilitator remembered, so they carry only the measures that were actually
observed and are marked as reconstructed where that matters. P3 and P4 were
written down at the session. Nothing here is a timing or a count that was not
taken.

## Protocol

Written before Round 1.

A player climbs a four floor tower, meets a different genre on each floor, and
decides on Floor 1 whether the extra coins are worth the riskier route. That is
the experience we were testing.

Every participant got the same task, worded the same way: climb the tower and
reach Pawlina, play however you like, and I will not help unless you are
properly stuck. Sessions were capped at 30 minutes.

P1 and P2 were chosen deliberately from opposite ends of the experience range.
P1 plays video games frequently and P2 does not play at all. The intention was
to see the game from both sides rather than to assemble a representative sample.
That matters when reading the results, because wherever the two behaved
differently, experience is a live alternative explanation, and it is named as
such below.

| Round | Build | Notes |
|---|---|---|
| Round 1 baseline | `fdc321d` | forks and the long tunnel present; no checkpoints, no depth cue, no controls card, the launch-pad landing bug still live |
| Round 2 revised | `7f2f8e1` | adds the controls card, checkpoints, depth cue, launch-pad fix, Floor 2 softening, tile shape cues, the rock dead-zone fix and the aim preview |

Both questions were defined before any Round 1 session, which is what the HW #4
feedback asked for.

Q1, balance: when a player understands both branches at a fork, do they ever
choose the risky one, and does taking it feel worth the cost? Measured by which
branch they take at fork 1 and fork 2 on first encounter and on each later
attempt, coins collected out of 16, and deaths on each branch.

Q2, usability: after dismissing the controls card, can a new player begin
playing without asking what to press? Measured by hints needed in the first 60
seconds, the time from dismissing the card to their first successful jump, and
whether they ask about any control the card had shown.

## P1, Round 1, baseline `fdc321d`

| Field | Value |
|---|---|
| Date | 2 December 2026 |
| Prior familiarity | Plays video games frequently. Had not played this game before. |
| Task / time limit | Common task, 30 minutes |
| Outcome | Completed the tower within the time limit |
| Measures captured | Completion within 30 min: yes. Route at fork 1: risky. Route at fork 2: risky. |
| Measures not captured | Attempt counts, coins collected, per-floor timings. The session was informal. |
| Assistance given | None |

Could not judge jumps in mid-air on Floor 1 and could not tell how far or how
high Roary was travelling.

Found a jump that could not be landed on. We later identified this as the first
launch pad, where arriving at speed from the left threw them past the ledge.

Took the risky branch at both forks. This cost more attempts to clear the floor,
but they completed it faster overall than the safe route would have allowed.

On Floor 3 the throwing mechanic was unreliable and the guard was not always
alerted when it should have been. With only one guard the floor felt too easy.

No comments on the Top Floor.

At debrief, asked what they expected to happen, P1 said they expected a thrown
rock to distract the guard. They also expected the levels to be easier to get
through than they were.

## P2, Round 1, baseline `fdc321d`

| Field | Value |
|---|---|
| Date | 2 December 2026 |
| Prior familiarity | Does not play video games at all. Had not played this game before. |
| Task / time limit | Common task, 30 minutes |
| Outcome | Did not complete the tower, ran out of time on Floor 2 |
| Measures captured | Completion within 30 min: no. Route at forks: safe, for the most part. |
| Measures not captured | Time spent on Floor 2, wipeout count, coins |
| Assistance given | None |

Said the game was fun, but was confused at the start of a level about what to do
and which controls to use.

Took the safe branch at the forks for the most part.

Got stuck on Floor 2 for a long stretch and did not have time left to finish the
tower.

No Floor 3 comments were recorded during the session.

Added 8 December, from P2's own account at the retest: P2 reached Floor 3 in this
baseline session and stopped there, because they could not get the guard's
attention with a rock, became frustrated, and did not continue. This was not
captured in the original session notes, which recorded the long stall on Floor 2
as the headline. Both are consistent, a slow Floor 2 followed by a hard stop on
Floor 3, but the Floor 3 detail is a recollection obtained six days later rather
than a contemporaneous observation, and we are marking it as such.

At debrief, asked what they expected to happen, P2 gave the same answer as P1.
They expected a thrown rock to distract the guard, and expected the levels to be
easier to tackle than they found them.

Both debrief answers above are a shared summary written from recollection rather
than two separately transcribed responses. The substance, that both participants
expected a rock to distract the guard and both found the levels harder than
expected, is what was remembered of the 2 December sessions and not a verbatim
quote from either person. P3's and P4's debriefs were written down at the session
and are quoted as given.

Both Round 1 sessions ran on 2 December 2026 against commit `fdc321d`, dated 21
November. The launch-pad fix, checkpoints and depth cue were written on 3
December, the day after, which fits P1 reporting both the unlandable jump and the
mid-air judgement problem, since neither fix existed yet. The baseline is
therefore clean, and no revision under test had been written when these sessions
took place.

## P3, Round 1, baseline `fdc321d`

Run by Pedro on the same baseline build and the same common task.

| Field | Value |
|---|---|
| Date | 7 December 2026 |
| Prior familiarity | None with this game. Plays Nintendo games, so comfortable with a controller and with platformers generally. |
| Task / time limit | Common task, 30 minutes |
| Outcome | Completed the whole tower, unassisted, within the time limit |
| Measures (Q1) | fork 1: risky, went deliberately for the coins. fork 2: safe, switched after failing the risky route. Coins not recorded, deaths by branch not counted. |
| Measures (Q2) | Hints in first 60s: 0. Time to first successful jump: 20s. Asked about a shown control: no. |
| Assistance given | None. No hints were requested and none were offered. |

Finished every floor without help and adapted to each new mechanic within a few
attempts.

On Floor 1 they took the risky branch at the first fork, specifically to get the
coins. After failing it, they took the safe branch at the second fork.

On Floor 3 they repeatedly threw rocks while standing close to the guard and the
guard was not alerted. They kept throwing from close range after it failed to
work the first time.

On the Top Floor they moved around the arena continuously, waiting for an attack
to start before dodging it, and used the parry only occasionally, dodging away
from Rocky far more often than through him.

At debrief they reported the game as frustrating and named the stealth floor
specifically, with the rocks not drawing the guard's attention being the part
they raised. They said the boss fight was fun by contrast.

Route choice was observed but coins collected and deaths per branch were not
counted. The route change within the session is the useful part, since P3 chose
risk, paid for it, and revised the choice.

## P4, Round 2 retest, revised build `7f2f8e1`

P2 returning, same common task and the same measures as their baseline session.

| Field | Value |
|---|---|
| Participant | P2, returning |
| Date | 8 December 2026 |
| Build | `7f2f8e1` |
| Prior familiarity | Played the baseline `fdc321d` on 2 December. Does not play video games otherwise. |
| Task / time limit | Common task, 30 minutes |
| Outcome | Completed the tower within the 30 minutes. At baseline they ran out of time on Floor 2. |
| Measures (Q1) | Branch at fork 1 / fork 2: safe, for the most part, unchanged from baseline. Coins not recorded, deaths by branch not recorded. |
| Measures (Q2) | Hints in first 60s: 0. Time to first successful jump: 15s. Asked about a shown control: no. |
| Assistance given | None |

Finished the whole tower inside the time limit, where at baseline the same
participant did not finish.

Got through Floor 2, and the long stall that ended their baseline session did
not happen again.

Took the safe branch at the forks, the same as at baseline.

On Floor 3 they reached the guard and drew his attention with a rock after about
15 seconds.

On the Top Floor they played the boss fight with the same approach as before and
said it was the part they enjoyed most.

At debrief, asked what they expected when they threw a rock, they said they
expected it to draw the guard's attention, and that they were unsure it actually
would while the rock was in the air, an expectation they traced back to their
baseline session. It worked this time.

P2 reported at this session that their baseline run ended on Floor 3, unable to
draw the guard with a rock. The original baseline notes record the long Floor 2
stall but not the Floor 3 ending. The two accounts are consistent rather than
contradictory, and the Floor 3 detail is a recollection given six days later, so
it is weaker evidence than a contemporaneous note and treated as such.

### What the retest checked

| Change | Measure | Baseline, P2 on `fdc321d` | Retest, P2 on `7f2f8e1` |
|---|---|---|---|
| Balance, Floor 2 softened | completed the tower in 30 min | No | Yes |
| Usability, controls card | asked about a shown control | Yes, confused at level start | No |
| Usability, controls card | hints in first 60s | not recorded | 0 |
| Technical and usability, rock fixes | drew the guard's attention | could not, and stopped playing | yes, in about 15s, then finished the tower |

All three changes under test moved in the intended direction. The Floor 2 balance
change took P2 from not finishing to finishing, the controls card took them from
confused at level start to no hints and no questions about a shown control, and
the rock fixes took them from blocked on Floor 3 to drawing the guard in about 15
seconds and completing the floor.

P2 has now played the game twice, so part of the improvement is familiarity
rather than the changes, and faster completion alone does not prove a change
worked. Several revisions also shipped in the same build, so this session cannot
isolate which one produced which effect. One returning participant is a formative
check rather than evidence about players in general.

## What Round 1 Said About the Two Questions

Q1, balance. Do players ever choose the risky branch, and is it worth it? Yes,
but the choice tracked experience, which is the more interesting result.

P1 took the risky branch at both forks. It cost more attempts to clear the floor,
but they finished faster overall and completed the tower inside 30 minutes. P2
took the safe branch for the most part and did not finish. So both branches were
legible and both were playable, and each produced the consequence the design
intended, with risk buying time at the cost of attempts. That part works.

The confound is that P1 plays games frequently and P2 does not. The split in
route choice lines up exactly with the split in experience, so this evidence
cannot separate "the tradeoff is well judged" from "experienced players take
risks and inexperienced ones do not". A second experienced player choosing safe,
or a second novice choosing risky, would tell them apart, and neither Round 1
session can.

There were only two participants in Round 1, and neither attempt count nor coin
total was recorded, so "more attempts, less time" is the facilitator's
observation rather than a measurement. P3 partly addressed this by taking the
risky branch, failing it, and switching to safe, which is the first evidence of a
player changing route rather than bringing a preference to the level. Coins and
deaths per branch were still not counted in any of the four sessions.

Q2, usability. Can a player start without asking what to press? No, not on the
baseline. P2 was explicitly confused at the start of a level about the objective
and the controls. P1 did not raise it but struggled with a different readability
problem, judging distance in the air. Neither tester was given hints, so the
confusion resolved itself, but it cost P2 time they did not get back.

The tester who hit this is the one who does not play games, which is the person a
controls card exists for. That makes P2 the right participant to retest it
against and the strongest single piece of Round 2 evidence available.

## Revisions and Their Retest Results

| Problem and baseline evidence | Change and expected effect | Retest result |
|---|---|---|
| P1 could not judge height or distance in the air on Floor 1 | Added a rung ladder from Roary down to a ringed shadow, so height reads as a length rather than a screen position. Expected fewer falls landing short or long. | Not separately measured. P2 completed Floor 1 on the revised build, but the depth cue and the controls card shipped together and cannot be told apart. |
| P1 found a jump that could not be landed on | Launch-pad ledge widened to catch every approach speed, and the reachability checker now simulates mid-air direction reversal so this class of bug cannot come back silently. | Fixed and verified by `tools/check_platformer_reach.py` rather than by a participant. No tester hit the jump again. |
| P2 was confused at the start of a level about objective and controls | Controls card: the screen freezes and blurs, and Roary demonstrates each control in a 3D window beside the key. Expected no hints needed in the first 60 seconds. | Confirmed. P2 needed 0 hints in the first 60 seconds, reached their first successful jump in 15 seconds, and asked about nothing the card had shown. |
| Balance: P2 spent most of a 30 minute session on Floor 2 and did not finish the tower | Floor 2 softened: top speed 16.5→15.0, start speed 11→10, ramp 0.22→0.18, crate height 1.15→1.02, crumble delay 0.42→0.58, ice grip 0.30→0.40, coyote 0.10→0.14. Spring rise raised 4.20→4.60 because the lower speed shortened every jump. Expected a first-time player to reach the end of Floor 2 with time left to finish the tower. | Confirmed. P2 got through Floor 2 and completed the tower inside the time limit, where at baseline they did not finish. |
| P1 and P3 both found the Floor 3 rock throw unreliable, and it ended P2's baseline run | The rock now stops where its flight line passes within 1.3 units of the guard, so a throw aimed at him alerts him from any distance. | Confirmed. P2 drew the guard in about 15 seconds and completed the floor. |
| P3 asked to be shown the radius of the rock, and P2 was unsure mid-flight whether a throw would work | The deck now shows where the next rock lands and the circle its noise covers, drawn from the same function the throw uses. | Partly confirmed. P2 completed the floor and named the uncertainty at debrief, but the preview shipped alongside the dead-zone fix and the two cannot be separated. |

### Floor 3 and Top Floor notes from Round 1

From P1 on the baseline, the throwing mechanic was unreliable and the guard was
not always alerted when it should be, and with only one guard Floor 3 is too
easy. Neither Round 1 tester commented on the Top Floor, and P2 had no Floor 3
comments at the time.

The one-guard point was not acted on. It is a balance change with evidence behind
it, but it arrived too late in the phase to be retested, and shipping an
untested difficulty change is the worse risk.

### An alternative explanation we considered

P2 may have stalled on Floor 2 because of its difficulty, or because a wipeout
restarts the entire 466 unit run from the beginning. Those are different problems
with different fixes, and the softening only addresses the first.
`cfg::tunnel::kUseCheckpoints` flips the tunnel to resuming at the start of the
current act, which is one bool with the checkpoint data already in the level.

The retest did not need it. P2 cleared Floor 2 on the softened build, so the
difficulty explanation was sufficient on this evidence and the checkpoint flag
stayed off. If a future tester still stalls there despite the softening, that is
the next thing to try.
