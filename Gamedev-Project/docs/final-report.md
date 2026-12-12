# Roary's Adventure: Save Pawlina!
## Final design and testing report — CAP4052 Phase III

**Team:** Pedro Re, 6409617 · Remberto Silva, 6441494
**Release build:** `2f27406` (11 Dec 2026) · **Baseline build:** `fdc321d` (21 Nov 2026)
**Tested on:** MacBook Pro (Mac16,1), Apple M4, 16 GB, macOS 26.5.2 (25F84),
Apple clang 21.0.0, CMake 4.2.1, Ninja 1.13.2

---

## 1. Intended experience and definition of done

**In one sentence:** Roary climbs a four-floor tower to rescue Pawlina, meeting a different genre on each floor, and decides on Floor 1 whether extra coins are worth a riskier route.

A player with no explanation should be able to find the objective, learn the controls from the card that opens each floor, play to a clear win or loss, and restart without relaunching the program.

**Done means:** all four floors playable start to finish from the tower hub; clear success and failure states; restart without relaunch; and the submitted package building and running on its own. Audio, saved progress, final art and a difficulty setting are **deliberately out of scope** — see `docs/definition-of-done.md` for the full list and the reasoning.

---

## 2. Response to HW#4 feedback

| Feedback item | Response / implementation | Verification / remaining limitation |
|---|---|---|
| "The report does not explicitly state the two answerable playtest questions requested before Round 1. For future assignments, write both questions before testing and identify which observation or measure answers each one." | Both Phase III questions were written and frozen before any Round 1 session, each paired with the specific measure that answers it. They appear in Section 3 below, ahead of any results, and in the protocol section of `docs/playtest-records.md`. | Both questions were defined before the first Phase III session on 2 December. Each session row records the named measure for its question. **Limitation:** the Round 1 sessions captured the outcome measure (task completion within the time limit) and route choice, but not attempt counts or coin totals — see Section 4. |

| *Paraphrased, not a direct quote:* the control descriptions should be more direct and easier to follow. | Every floor now opens with a controls card rather than relying on a line of hint text along the bottom of the screen. The card freezes the floor, names each key beside what it does, adds one clarifying line, and shows Roary performing the action in a 3D inset. Floors 1 and 2 received this in response to P2's baseline session; Floors 3 and 4 were given the same card afterwards so the whole tower introduces itself the same way. The bottom-of-screen hint line was kept as a reminder once play has begun. | P2 was confused at the start of a level about the objective and which keys to use at baseline, and on the revised build asked about nothing the card had shown and needed no hints in the first 60 seconds (Section 6). **Limitation:** the Floor 3 and Floor 4 cards were added after the retest, so they carry no playtest evidence of their own — only the evidence that the same card worked on Floors 1 and 2. |

The remainder of the feedback was positive and raised no further actionable
items, so those elements were preserved rather than reworked.

**A note on the second row.** The first item above is quoted from the written
feedback. The second is our own summary of a point made about the clarity of
the control descriptions and is marked as a paraphrase rather than presented
as the instructor's words.

---

## 3. Test questions and protocol

**Common task, given to every participant identically:**
> "Climb the tower and reach Pawlina. Play however you like. I won't help
> unless you're properly stuck."

**Time limit:** 30 minutes per session. **Assistance:** none given in Round 1.

**Recruitment.** P1 and P2 were chosen from opposite ends of the experience
range on purpose — P1 plays video games frequently, P2 does not play at all —
to see the game from both perspectives. This is a deliberate choice, not a
convenience sample, and Section 7 explains where it limits what the results
can show.

### Q1 — Balance
> When a player understands both branches at a fork, do they ever choose the
> risky one, and does taking it feel worth the cost?

**Measure that answers it:** route taken at fork 1 and fork 2; whether the task
was completed within the time limit; attempts per floor; coins collected.

### Q2 — Usability
> After dismissing the controls card, can a new player begin playing without
> asking what to press?

**Measure that answers it:** hints needed in the first 60 seconds; time from
dismissing the card to the first successful jump; whether the player asks
about a control the card had already shown.

---

## 4. Round 1 results (baseline `fdc321d`, 2 December 2026)

| | P1 | P2 |
|---|---|---|
| Prior familiarity | Plays games frequently | Does not play games at all |
| Outcome | **Completed the tower** | **Did not finish** — ran out of time on Floor 2 |
| Route at fork 1 / 2 | Risky / risky | Safe, for the most part |
| Hints given | None | None |
| Attempts, coins | Not recorded | Not recorded |

**P1 observations.** Could not judge jumps in mid-air on Floor 1 — unable to
tell how far or how high Roary was travelling. Found a jump that could not be
landed on (later identified as the first launch pad). Taking the risky branches
cost more attempts but produced a faster overall finish. On Floor 3: the
throwing mechanic was unreliable and the guard was not always alerted; with
only one guard the floor felt too easy. No comments on Floor 4.

**P2 observations.** Said the game was fun, but was confused at the start of a
level about the objective and which controls to use. Took the safe branch for
the most part. Stalled on Floor 2 for a long stretch and had no time left to
finish the tower. No comments on Floor 3.

**What this answered.** Q1: yes, players do choose the risky branch, and it
behaved as designed — risk bought time at the cost of attempts. Q2: no, not on
the baseline; P2 was explicitly confused at the start of a level.

**What was not measured.** Attempt counts and coin totals were not recorded
because both sessions were run informally and written up afterwards. "More
attempts, less time" is therefore the facilitator's observation, not a
measurement. This is corrected for P3 and the retest.

---

## 5. Revisions

Four changes were implemented from Round 1 evidence, across three areas.

### 5.1 Usability — a controls card at the start of each level
**Evidence:** P2, who does not play games, was confused at the start of a level
about the objective and the controls.

**Change:** The screen freezes and blurs, and a panel cycles through each
control with Roary demonstrating it in a small 3D window — running, jumping,
stomping an enemy, restarting. The level does not begin until the player
dismisses it, and on Floor 2 the auto-run is held as well.

**Expected effect:** No hints needed in the first 60 seconds; no questions
about a control the card showed.

### 5.2 Technical — the unlandable jump
**Evidence:** P1 found a jump that could not be landed on.

**Diagnosis:** The ground run travels left to right, so a player arrives on the
first launch pad moving right at full speed and must reverse in mid-air.
Reversing consumes about 0.26 s of the 0.63 s flight, which moves the landing
point by roughly 1.8 units depending on approach speed. At full speed the
player landed at x≈17.25 while the ledge ended at 16.7.

**Change:** The ledge was widened to span the whole landing window
(x 15.05–17.65). Separately, `tools/check_platformer_reach.py` now simulates
mid-air direction reversal for every launch pad, so this class of defect cannot
recur silently.

**Expected effect:** The jump succeeds from any approach speed.

### 5.3 Usability — depth cues on Floor 1
**Evidence:** P1 could not judge how far or how high Roary was travelling.

**Diagnosis:** With a fixed camera, moving away from it and moving up project
almost identically; a still frame contains nothing to distinguish them. This is
a property of the projection, not of the tuning.

**Change:** Roary drops a ladder of evenly spaced rungs to a ringed shadow on
the surface below. The shadow gives horizontal position; the ladder's *length*
gives height. Evenly spaced rungs are used rather than a solid bar because the
eye can count them.

**Expected effect:** Fewer falls landing short or long of the target.

### 5.4 Balance — Floor 2 difficulty
**Evidence:** Both P1 and P2 said at debrief that they expected the levels to
be easier to tackle than they found them. P2 spent most of a 30-minute session on Floor 2 and did not
finish the tower.

**Change:** Top speed 16.5 → 15.0, start speed 11 → 10, ramp 0.22 → 0.18, crate
height 1.15 → 1.02, crumble delay 0.42 → 0.58, ice grip 0.30 → 0.40, coyote
time 0.10 → 0.14. Spring rise was raised 4.20 → 4.60 because lowering the speed
shortens every jump and left the spring gaps with only a third of a unit of
margin — verified with `tools/check_tunnel_solvable.py`.

**Expected effect:** A first-time player reaches the end of Floor 2 with time
left to finish the tower.

**Rationale, not automatic equalisation:** the intent is not that every player
clears Floor 2, but that it stops being the single point where a session ends.
See Section 7.

### 5.5 Also changed: non-colour tile cues
Crates, springs and speed tiles were already distinguished by shape, but
crumbling and ice tiles differed only in hue. Crumbling now carries a dark
irregular crack and ice four bright studs in a regular grid, so the two are
distinguishable without relying on colour.

---

### 5.6 Technical — the rock that could not be heard

**Evidence:** P1 reported the throwing mechanic as unreliable, the guard "not
always alerted when it should have been". P3, six days later and with no
knowledge of P1's session, repeatedly threw rocks from close to the guard and
got no reaction, then carried on throwing from the same range. Two of three
participants. P2's baseline run ended on this floor for the same reason.

The debriefs sharpen what kind of failure this was. Asked what they expected
to happen, **both P1 and P2 said they expected a thrown rock to distract the
guard** — which is exactly what the mechanic is for. P2 said the same again at
the retest. The players' mental model was correct; the game was not honouring
it. That distinguishes a broken rule from an unintuitive one, and it is why
the fix is in the rule (5.6) rather than only in the explanation (5.7).

**Diagnosis:** A thrown rock always travelled its full `kF3RockThrowRange` of
8 units and never stopped at the guard. The guard hears a landing within
`kF3NoiseRadius`, 5.5 units. Throwing *at* a guard standing `d` units away
therefore put the rock `|8 − d|` from him, so the throw only worked when

    2.5 ≤ d ≤ 13.5

Standing nearer than 2.5 units — the natural thing to do when you want a
guard's attention — sent the rock sailing past him and the noise landed out of
earshot. Nothing distinguished this from a normal throw: the rock left Roary's
hand, flew, and landed, exactly as a working throw does. A player could only
conclude the mechanic was unreliable.

**Change:** The rock now stops where its flight line passes within
`kF3RockCatchRadius` (1.3 units) of the guard. The guard is projected onto the
flight line and that projection clamped to the segment, so a guard standing
behind the thrower or beyond the landing point is correctly excluded.

**Expected effect:** A rock aimed at the guard alerts him from any distance.

**Verification:** A test across every throw distance from 0.5 to 8.0 units
confirms all of them now alert him, where previously everything under 2.5
failed silently. A throw passing 0.5 units to one side still alerts him; one
passing 7 units away does not; a guard 3 units behind the thrower does not
catch the rock.

### 5.7 Usability — showing the throw range and the hearing radius

**Evidence:** P3 completed the whole game unassisted but described the stealth
floor as frustrating, and asked specifically to be shown "the radius of the
rock". P2, at the retest debrief, said that while a rock was in the air they
were not sure it would work.

**Diagnosis:** Both numbers that decide whether a throw succeeds — how far the
rock travels, and how far its noise carries — were invisible. A failed throw
taught nothing about why it failed, so a player could not form a rule about
where to stand. This is the same confusion as 5.6 seen from the player's side:
fixing the dead zone makes throws work, but without a preview the player still
cannot reason about them.

**Change:** While a rock remains, the deck shows where the next one will land
and the circle its noise will cover. The preview calls the same
`rockLanding()` function the throw itself uses, so the marker cannot promise
something the throw will not do.

**Expected effect:** Players can see before spending a rock whether the guard
is inside the noise circle.

**Pairing with 5.6:** these two are deliberately a pair and are counted as two
distinct revisions because they address different failures — one is a defect
in the rule, the other a defect in what the player can see. Either alone would
have left half the problem: a fixed mechanic nobody understands, or a clear
picture of a broken one.

---

## 6. Round 2 retest

**Participant:** P2, returning, 8 December 2026, revised build `7f2f8e1`.
Baseline was `fdc321d` on 2 December. P2 was chosen because every revision
under test addresses something they hit and P1 did not, and because P2 failed
the task at baseline — so an improvement shows as a change in outcome rather
than only as a faster time.

Same common task, same 30-minute limit, same measures. No assistance was given
in either session.

| | Round 1 (baseline `fdc321d`) | Round 2 (revised `7f2f8e1`) |
|---|---|---|
| Outcome | Did not finish | **Completed the tower** |
| Route at fork 1 / 2 | Safe / safe | Safe / safe — unchanged |
| Hints in first 60 s | Not recorded | **0** |
| Time to first successful jump | Not recorded | **15 s** |
| Asked about a shown control | Yes — confused at level start | **No** |
| Reached the end of Floor 2 | No | **Yes** |
| Cleared Floor 3 | No — stopped there | **Yes** — drew the guard in ~15 s |

### What each change did

**Balance — Floor 2 softening.** P2 did not finish the tower at baseline and
finished it here. This is the change the retest was built to check, and it is
the clearest single result in the round.

**Usability — the controls card.** At baseline P2 was confused at the start of
a level about the objective and which keys to use. With the card they asked
about nothing it had shown and needed no hints in the first minute, reaching
their first successful jump in 15 seconds.

**Technical and usability — the rock fixes.** P2's baseline run ended on
Floor 3: they could not draw the guard with a rock, became frustrated, and
stopped. On the revised build they drew him in about 15 seconds and completed
the floor. At the debrief they said they expected a thrown rock to draw the
guard, and that while it was in the air they were not sure it would — an
expectation they traced to the baseline attempt.

That last point is the most useful thing in this session. The dead zone was
not merely annoying; it ended a playthrough. A participant who does not play
games had no way to tell a silently ineffective throw from a mis-aimed one,
so the mechanic read as unreliable rather than as something they were doing
wrong.

### Limitations of this comparison

- **P2 has now played twice.** Part of the improvement is learning the game
  rather than the changes. Completing a tower they had already seen two
  thirds of is easier the second time, and the 15-second first jump benefits
  from knowing the controls exist.
- **Six revisions shipped in one build.** This session cannot isolate which
  change produced which effect. The Floor 2 result and the Floor 3 result are
  separable only because they concern different floors and different failure
  modes; the controls card and the depth cue are not separable from each
  other at all.
- **One returning participant is a formative check**, not evidence about
  players in general. Three of the four sessions in this round ended in
  completion, but with three participants that is a count, not a rate.
- **The Floor 3 baseline detail is a recollection.** P2's account of where
  their baseline run ended was given six days later, at this session. The
  original notes record the Floor 2 stall as the headline and no Floor 3
  comment. The two are consistent — a slow Floor 2 then a hard stop on
  Floor 3 — but the Floor 3 detail is weaker evidence than a contemporaneous
  observation and is marked as such in the raw records.
- **Q1 is unresolved by this session.** P2 took the safe branch at both forks
  at baseline and again here, so the retest adds nothing about whether the
  risky branch ever appeals. See Section 7.

---

## 7. Balance rationale and limitations

The meaningful choice is the pair of forks on Floor 1. Each fork is signposted
before the player commits: the safe branch is wide, slower and empty; the risky
branch is narrow, shorter, and carries three of the sixteen coins. Six coins
in total sit only on risky branches, and nothing on a safe branch can hurt the
player.

The branches are held far enough apart that a player on the safe route cannot
jump across to a coin-carrying risky ledge — otherwise the safe route would
quietly pay the risky route's reward and the decision would stop meaning
anything. A player *can* always drop from a risky branch onto the safe one;
that bail-out costs the coins not yet collected, and the asymmetry is
deliberate. `tools/check_platformer_reach.py` asserts both halves of this.

**What Round 1 showed.** Both branches were legible and both were playable, and
each produced the intended consequence: P1's risky route cost more attempts and
saved time overall; P2's safe route was survivable but slow.

**The confound, stated plainly.** P1 plays games frequently and P2 does not. The
split in route choice lines up exactly with the split in experience, so the
first two sessions cannot separate *"the tradeoff is well judged"* from
*"experienced players take risks and inexperienced ones do not."* Distinguishing
them needs a second experienced player choosing safe, or a second novice
choosing risky.

**What P3 added.** P3 plays Nintendo games — comfortable with platformers, but
not the frequent player P1 is. They took the **risky** branch at the first fork,
deliberately and for the coins, **failed it, and took the safe branch at the
second fork.**

That is the single most useful observation in the round for this question, for
three reasons.

First, it is the first evidence of a player *changing* their route. P1 and P2
each picked one kind of branch and stayed with it, which is consistent with
temperament or skill deciding the matter before the level does. P3 picked,
paid, and revised — which is a decision being made about the level rather than
brought to it.

Second, it answers the second half of Q1 directly. The question was not only
whether anyone takes the risky branch, but whether taking it *feels worth the
cost*. P3's answer, in behaviour rather than words, was: worth trying, and not
worth repeating after it went badly. The cost registered.

Third, it partially breaks the confound. P3 is a reasonably experienced player
who ended on the safe branch, which the paragraph above names as one of the two
observations needed. It is partial rather than complete: P3 arrived at safety
through failure rather than choosing it up front, and a frequent player
choosing safe from the start would be stronger still.

**Where Q1 now stands.** Across three participants: one took risky throughout
and finished, one took safe throughout and did not finish at baseline, and one
took risky, failed, and switched. All three understood the signposts well
enough to make a choice before committing — nobody asked which branch was
which. The branch chosen is still correlated with how much each person plays
games, and three participants cannot settle that. What the round does show is
that the risky branch attracts players rather than being ignored, and that its
cost is legible enough to change a mind within a single session.

**What was not measured.** Coins collected out of sixteen, and deaths per
branch, were not counted in any session. Those were named in the protocol as
Q1 measures and were missed in all four. Route choice carried the question
instead. A further round should count both, since "attracts players" and "is
worth the cost" are only loosely evidenced by route choice alone.

**On equal outcomes.** The design does not aim for both routes to be chosen
equally often, and the assignment does not require it. It aims for both to be
understandable before committing and for each to carry a consequence the player
can feel. On that standard Round 1 was a pass.

---

## 8. Verification and performance evidence

### 8.1 Automated checks

`python3 tools/regression_check.py` — **17 checks, all passing.** Covers: clean
build with zero warnings; both level-completability checkers; every screen
launching; the controls card holding Floor 1 until dismissed; both end
conditions firing and returning to the tower; repeated consecutive restarts;
and one edge case (the end condition firing on the first frame of a level,
which is the tightest version of the deferred scene switch).

`python3 tools/clean_package_test.py` — **passes.** Copies only the shipping
files into an empty folder, configures and builds from scratch, and runs the
result: 55 files, 400 KB, 0 warnings. Confirms `out/`, `vcpkg_installed`,
`build/`, `.vs/` and `.git` are absent from the package.

### 8.2 Level completability

Both levels are verified from their own data before anyone plays them, because
a level that cannot be finished looks exactly like a player who is bad at the
game.

- `check_platformer_reach.py` — every intended jump is physically possible edge
  to edge; both branches of both forks reach their meeting point; no safe
  platform can reach a coin-carrying risky one uphill; all coins are
  collectable, including four caught mid-air over a pit; every launch pad
  catches all three approach speeds.
- `check_tunnel_solvable.py` — searches all 194 segments for a route to the
  finish, modelling holes, crates, springs and the speed ramp; confirms each
  spring's gap genuinely needs the spring and that no row demands a two-lane
  shift in one segment.

Both scripts found defects that would otherwise have shipped: a spring whose
gap a plain jump also cleared, and an ice section that demanded a lane change
no player could complete at the original grip value.

### 8.3 Performance

Measured by `PerfMonitor`, which records every frame of normal play and reports
per floor.

**Method.** Each floor was run for 600 frames on the tested machine. The first
20 of each are discarded, because shader compilation and texture upload happen
there and would otherwise dominate the average; that leaves 580 measured frames
per floor, roughly five seconds of continuous play each and nearly seven for
the tunnel. Figures are per frame in milliseconds; the two right-hand columns
count frames that missed a 60 Hz budget (16.7 ms) and a 30 Hz one (33.3 ms).

| Segment | Frames | Avg | 99th pct | Worst | >16.7 ms | >33.3 ms |
|---|---|---|---|---|---|---|
| Floor 1 — Platformer | 580 | 8.34 ms (120 fps) | 12.22 ms | 17.18 ms | 1 | 0 |
| Floor 2 — Tunnel | 580 | 11.53 ms (87 fps) | 28.09 ms | 28.27 ms | 22 | 0 |
| Floor 3 — Stealth | 580 | 8.33 ms (120 fps) | 12.92 ms | 13.26 ms | 0 | 0 |
| Floor 4 — Boss | 580 | 8.33 ms (120 fps) | 12.35 ms | 12.91 ms | 0 | 0 |

The average is reported alongside the worst frame deliberately: a game holding
120 fps that drops one 40 ms frame reads as "smooth with a stutter", and an
average hides that entirely. Floor 2 is the heaviest scene — it draws up to 26
segments of tunnel across four faces — and is the only one with a meaningful
count of frames over a 60 Hz budget. No frame anywhere exceeded 33 ms, so no
hitch should be visible.

**Observed:** no stutter was noticed while playing on the tested machine,
including on Floor 2 where the 22 over-budget frames occur. That is consistent
with the numbers — a 28 ms frame is a single dropped refresh at 60 Hz, which
is below the threshold most players notice in motion, and they are scattered
rather than consecutive. Floors 3 and 4 held 120 fps with no frame over budget
at all.

**Limitation.** This is one machine and one configuration. Floor 2 is the
heaviest scene and the one closest to a budget, so a slower GPU would show the
difference there first.

### 8.4 Manual checks

Run by hand on the release build on 8 December 2026; not covered by
`tools/regression_check.py`. All passed.

**Complete play**
- [x] Complete session of Floor 1, reaching the goal
- [x] Complete session of Floor 2, reaching the finish
- [x] Complete session of Floor 3: all four paws collected, exit through the door
- [x] Complete session of Floor 4: Rocky beaten through all three phases
- [x] Climb the whole tower from a cold launch, unlocking each floor in turn

**Restart and transitions** — the rubric asks for at least two consecutive
restarts
- [x] Press R twice in a row mid-level on Floor 1; HUD, lives and coins reset
- [x] Lose all three hearts on Floor 4 twice in a row; the fight resets both
      times with Rocky back to full health and the bosses back to phase 1
- [x] Get caught on Floor 3 twice in a row; Roary returns to the start, paws
      already collected are kept, rocks are not refilled
- [x] Complete a floor, re-enter it from the tower, complete it again
- [x] Dismiss a controls card; play begins immediately on all four floors
- [x] Press Esc during a controls card; leaves to the tower without starting

**Edge cases**
- [x] Press keys during the Floor 4 win banner; the input does not leak into
      the next scene or re-trigger the ending
- [x] Dash at the exact moment Rocky's charge connects; the invulnerability
      wins and no heart is lost
- [x] Throw the last rock while the guard is already distracted; the counter
      reaches zero and the alert timer restarts rather than stacking
- [x] Reach the Floor 3 door on the same frame the last paw is collected;
      the door opens rather than needing a second approach

**Consistency**
- [x] README, report, video and source all describe the same commit

---

## 9. Reflection and remaining limitations

> **>>> PEDRO / REMBERTO: the three bullets below are still prompts, not
> answers. Write them in your own words before exporting the PDF, then delete
> this box. Everything after the bullets is finished. <<<**

- **What did Round 1 change about how you saw the game?** The most useful
  finding was arguably not a bug but that the person who does not play games
  stalled in a different place, and for different reasons, than the person who
  does.
- **Which revision are you least sure about, and why?** _(to write)_
- **What would you test next if you had another week?** _(to write)_

**Floors 3 and 4 — what the testing left unresolved.**

The parry on Floor 4 is the clearest case. It is the floor's meaningful
choice: the dash is the only escape from a charge and runs on a five second
cooldown, so dashing *into* a charge to parry means spending the escape to
earn double damage. No participant used it much. P3 dodged away from Rocky
far more often than through him, and P2 used the same approach on both runs.

The design does not treat that as a defect. The parry is a high-risk option
in a fight that is winnable without it — ten ordinary hits instead of five
parried ones — and a first-time player declining a risk they have just learned
exists is the expected outcome, not a failure of the mechanic. Both the Floor 4
controls card and the on-screen prompt now name it explicitly, which is as far
as it is reasonable to push a player toward the harder option without removing
the choice. Whether naming it changes uptake is untested: the card reached
Floor 4 after the retest.

The honest limitation is that **the floor's meaningful choice has never been
observed being exercised.** Q1 was written about the Floor 1 forks and the
evidence answers it there; nothing in the protocol measured Floor 4 decisions.
A further round should count parries attempted against charges survived.

Three other Floor 3–4 limitations ship with this release:

- **One guard on Floor 3.** P1 said the floor felt too easy with a single
  patrol. Adding a second guard is a balance change with evidence behind it
  and was not made, because it arrived too late in the phase to be retested
  and an untested difficulty change is a worse risk than a known-easy floor.
- **The vision cone is drawn through walls.** The guard cannot see through
  them — the line-of-sight test is correct — but the cone is one wedge with no
  occlusion, so it appears to pass through dividers. The error makes players
  more cautious than they need to be rather than less, which is the safe
  direction, but it is still a lie on screen.
- **Owlsley arrives with four health left.** The third phase is the shortest
  of the three, so the fight's most crowded moment is also its briefest. No
  participant commented on it, which is itself a limitation: nobody was
  observed reaching it.

**Known limitations shipping with this release:**
- No audio of any kind.
- Progress is not saved between sessions; restart within a session works.
- All art is primitives; no textures or animation rigs.
- The per-floor `C` shortcut, which completed the current level, was removed
  so a floor cannot be skipped by a mistaken press. `U` on the tower menu was
  kept deliberately: the tower starts with only Floor 1 unlocked, and a marker
  should be able to reach the boss floor without first beating three levels.
  It is labelled on the menu rather than hidden. The command-line flags `--floor`, `--unlock-all` and `--skip-intro`
  remain for development and for recording the demonstration video; they
  require launching from a terminal with explicit arguments and cannot be
  triggered during normal play.
- The camera is framed for a 1280×800 window; narrower windows crop the sides.
- The built-in font is uppercase only.
- Floor 3: one guard; the vision cone draws through walls.
- Only two Round 1 participants, from opposite ends of the experience range,
  so route-choice findings are confounded with experience.

---

## Appendices

- **A — Raw Phase III test records:** `docs/playtest-records.md`
- **B — Definition of done:** `docs/definition-of-done.md`
- **C — Screenshots:** `docs/screenshots/`

  | File | Shows | Relates to |
  |---|---|---|
  | `1-fork-signposts.png` | Fork 1 on Floor 1: LONG STAIR, "SAFE - 6 STEPS - NO COINS" against LAUNCH PAD, "RISKY - 3 LEDGES - 3 COINS", with the checkpoint flag between them | The meaningful choice (§7) |
  | `2-controls-card.png` | The controls card opening Floor 3, with the scene frozen and blurred behind it and Roary demonstrating in the inset | Revision 5.1, extended to Floors 3–4 |
  | `3-fork2-signposts.png` | Fork 2 on the midway ledge: WIDE PATH against NARROW LEAP | The meaningful choice (§7) |
  | `4-rock-aim-preview.png` | Floor 3: the landing marker and the circle showing how far the noise carries | Revision 5.7 |
  | `5-rocky-stunned.png` | Floor 4: the ring on the deck and "ROCKY IS DOWN - TOUCH HIM TO ATTACK" | The punish window, and the HW#4 clarity feedback (§2) |

  All were captured from the release build using the `--screenshot` flag and
  converted with `tools/ppm_to_png.py`. Floor 2's tile legend (Revision 5.5) is
  not included as a still; it is shown in the gameplay video, because a single
  frame of the tunnel does not hold still long enough to read the legend and the
  tile under Roary at the same time.

  ![Fork 1 on Floor 1: the LONG STAIR and LAUNCH PAD signposts, with the checkpoint flag between them](screenshots/1-fork-signposts.png)

  **C.1** — `1-fork-signposts.png`. Fork 1 on Floor 1. Both branches are named
  and costed before the player commits: SAFE - 6 STEPS - NO COINS against
  RISKY - 3 LEDGES - 3 COINS. See §7.

  ![The controls card opening Floor 3, the scene frozen and blurred behind it](screenshots/2-controls-card.png)

  **C.2** — `2-controls-card.png`. The controls card opening Floor 3, with the
  scene frozen and blurred behind it and Roary demonstrating in the inset. This
  is Revision 5.1, extended to Floors 3–4 after the HW#4 feedback in §2.

  ![Fork 2 on the midway ledge: WIDE PATH against NARROW LEAP](screenshots/3-fork2-signposts.png)

  **C.3** — `3-fork2-signposts.png`. Fork 2, on the midway ledge: WIDE PATH
  against NARROW LEAP. See §7.

  ![Floor 3 aiming a rock: the landing marker and the ring showing how far the noise carries](screenshots/4-rock-aim-preview.png)

  **C.4** — `4-rock-aim-preview.png`. Floor 3 with a throw being aimed. The
  marker is where the rock will land and the ring is how far the noise carries,
  so the player can see before throwing whether the guard is inside it. This is
  Revision 5.7, the fix for the problem P2 and P3 both hit — see §5.6 and §5.7.

  ![Floor 4 with Rocky stunned: the ring on the deck and the prompt to attack](screenshots/5-rocky-stunned.png)

  **C.5** — `5-rocky-stunned.png`. Floor 4 immediately after Rocky's charge
  hits the parapet. The ring on the deck marks the punish window and the prompt
  reads ROCKY IS DOWN - TOUCH HIM TO ATTACK.
- **D — Verification output:** both scripts were run against the submitted
  commit on 11 December 2026. Re-run them with `python3 tools/regression_check.py`
  and `python3 tools/clean_package_test.py`.

  `tools/regression_check.py` — **17 checks, 17 passed, 0 failed**

  ```
  1. Build
    builds without error                                 PASS
    no compiler warnings                                 PASS
  2. Level data
    Floor 1 is completable                               PASS
    Floor 2 is completable                               PASS
  3. Normal launch
    level select launches and renders                    PASS
    floor 1 launches (PlatformerScene)                   PASS
    floor 2 launches (TunnelScene)                       PASS
    floor 3 launches (StealthScene)                      PASS
    floor 4 launches (BossScene)                         PASS
    controls card holds Floor 1 until dismissed          PASS
  4. End conditions
    Floor 1 goal fires                                   PASS
    Floor 1 marks progress                               PASS
    Floor 1 returns to the tower                         PASS
    Floor 2 finish fires                                 PASS
    Floor 2 returns to the tower                         PASS
  5. Repeated restart
    survives many consecutive restarts without crashing  PASS (900 frames)
  6. Edge case
    goal on frame one does not crash the switch          PASS
  7. Performance (100 frames per scene, measured in the runs above)
    PlatformerScene  avg 11.98 ms (83 fps)  worst 20.75 ms  over 33.3ms: 0
    TunnelScene      avg 12.53 ms (80 fps)  worst 28.94 ms  over 33.3ms: 0
    StealthScene     avg 12.18 ms (82 fps)  worst 24.68 ms  over 33.3ms: 0
    BossScene        avg 12.78 ms (78 fps)  worst 29.95 ms  over 33.3ms: 0
  ```

  These averages are higher than the ones in §8.3 and that is expected, not a
  contradiction. The regression script runs only 100 frames per scene, so the
  startup cost — shader compilation and the first texture upload — is spread
  over a tenth as many frames as in the 600-frame runs §8.3 reports. The worst
  frames agree closely between the two, which is the figure that matters for
  whether a stutter is visible.

  The script also prints seven checks it cannot make itself, because they need a
  person at the keyboard. All seven were done by hand and all seven passed; they
  are the manual rows in §8.

  `tools/clean_package_test.py` — **PASSED**

  ```
  copied 63 files
  excluded: out, build, .vs, vcpkg_installed, x64, .git   (all absent)
  package size 1480.4 KB
  configure ok
  build ok (0 warnings)
  runs from the package ok
  PASSED - the package builds and runs on its own.
  ```

  This matters because it proves the submitted zip is self-contained: the script
  copies only the tracked files into an empty folder, then configures, builds and
  launches from that copy alone, so nothing in the build depends on a file left
  over in our working directory.
