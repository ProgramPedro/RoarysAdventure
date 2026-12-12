# Roary's Adventure: Save Pawlina!

Final design and testing report. CAP 4052 Phase III.

Names: Pedro Re, Remberto Silva

Panther IDs: 6409617 , 6441494

Release build: `7b6efb9`. Baseline build: `fdc321d`, 21 November 2026.

Tested on a MacBook Pro (Mac16,1), Apple M4, 16 GB, macOS 26.5.2 (25F84),
Apple clang 21.0.0, CMake 4.2.1, Ninja 1.13.2.

Gameplay video: https://youtu.be/QJ0voM_DB-o

## Intended Experience and Definition of Done

Roary climbs a four floor tower to rescue Pawlina and meets a different genre on
each floor. On Floor 1 he decides whether extra coins are worth a riskier route.

A player with no explanation should be able to find the objective, learn the
controls from the card that opens each floor, play to a clear win or loss, and
restart without relaunching the program.

Done means all four floors are playable start to finish from the tower, success
and failure states are clear, restart works without relaunching, and the
submitted package builds and runs on its own. Audio, saved progress, final art
and a difficulty setting are out of scope on purpose. `docs/definition-of-done.md`
has the full list and the reasoning.

## Response to HW #4 Feedback

The written feedback raised one actionable item. We also acted on a point made
about the control descriptions, which is our own summary rather than a quote.

| Feedback item | What we changed | How we checked it, and what is still open |
|---|---|---|
| "The report does not explicitly state the two answerable playtest questions requested before Round 1. For future assignments, write both questions before testing and identify which observation or measure answers each one." | Both Phase III questions were written and frozen before any Round 1 session, each paired with the measure that answers it. They are in the next section, ahead of any results, and in the protocol section of `docs/playtest-records.md`. | Both questions were defined before the first Phase III session on 2 December, and every session row records the named measure for its question. Still open: the Round 1 sessions captured task completion and route choice but not attempt counts or coin totals. |
| Paraphrased, not a quote: the control descriptions should be more direct and easier to follow. | Every floor now opens with a controls card instead of a line of hint text along the bottom of the screen. The card freezes the floor, names each key beside what it does, and shows Roary performing the action in a 3D inset. Floors 1 and 2 got this from P2's baseline session. Floors 3 and 4 got the same card afterwards so the whole tower introduces itself the same way. The hint line stayed as a reminder once play has begun. | At baseline P2 was confused at the start of a level about the objective and which keys to use. On the revised build they asked about nothing the card had shown and needed no hints in the first 60 seconds. Still open: the Floor 3 and Floor 4 cards were added after the retest, so they carry no playtest evidence of their own. |

The rest of the feedback was positive and raised nothing further, so those parts
were left alone.

## Test Questions and Protocol

Every participant got the same task, worded the same way: climb the tower and
reach Pawlina, play however you like, and I will not help unless you are
properly stuck. Sessions were capped at 30 minutes. No assistance was given in
Round 1.

P1 and P2 were picked from opposite ends of the experience range on purpose. P1
plays video games frequently and P2 does not play at all, so we would see the
game from both sides. This was a deliberate choice rather than whoever was
available, and the balance section explains where it limits what the results can
show.

Q1, balance: when a player understands both branches at a fork, do they ever
choose the risky one, and does taking it feel worth the cost? Answered by the
route taken at each fork, whether the task was completed in the time limit,
attempts per floor, and coins collected.

Q2, usability: after dismissing the controls card, can a new player begin
playing without asking what to press? Answered by hints needed in the first 60
seconds, the time from dismissing the card to the first successful jump, and
whether the player asks about a control the card already showed.

## Round 1 Results

Baseline build `fdc321d`, 2 December 2026.

| | P1 | P2 |
|---|---|---|
| Prior familiarity | Plays games frequently | Does not play games at all |
| Outcome | Completed the tower | Did not finish, ran out of time on Floor 2 |
| Route at fork 1 / 2 | Risky / risky | Safe, for the most part |
| Hints given | None | None |
| Attempts, coins | Not recorded | Not recorded |

P1 could not judge jumps in mid-air on Floor 1 and could not tell how far or how
high Roary was travelling. They found a jump that could not be landed on, which
turned out to be the first launch pad. Taking the risky branches cost more
attempts but gave a faster finish overall. On Floor 3 they said the throwing
mechanic was unreliable and the guard was not always alerted, and that with one
guard the floor felt too easy. They had no comments on Floor 4.

P2 said the game was fun but was confused at the start of a level about the
objective and which controls to use. They took the safe branch for the most
part, stalled on Floor 2 for a long stretch, and had no time left to finish the
tower. They had no comments on Floor 3.

Q1 came back yes. Players do choose the risky branch, and it behaved as
designed, with risk buying time at the cost of attempts. Q2 came back no, at
least on the baseline, since P2 was confused at the start of a level.

Attempt counts and coin totals were not recorded because both sessions were run
informally and written up afterwards. "More attempts, less time" is therefore
the facilitator's observation rather than a measurement. From P3 onward we wrote
the Q2 measures down at the session instead of afterwards, so hints, time to
first jump and whether a shown control was asked about are real numbers for P3
and the retest. Coins and attempt counts were still never captured, in any of
the four sessions.

## Revisions

Six changes came out of Round 1 evidence, across three areas. A seventh, the
tile shape cues, came from the assignment rather than from a tester and is
marked as such below.

**All floors, a controls card.** P2, who does not play games, was confused at
the start of a level about the objective and the controls. The screen now
freezes and blurs and a panel cycles through each control with Roary
demonstrating it in a small 3D window, running, jumping, stomping an enemy and
restarting. The level does not begin until the player dismisses it, and on
Floor 2 the auto-run is held as well. We expected no hints needed in the first
60 seconds and no questions about a control the card had shown.

**Floor 1, the unlandable jump.** P1 found a jump that could not be landed on.
The ground run travels left to right, so a player arrives on the first launch
pad moving right at full speed and has to reverse in mid-air. Reversing eats
about 0.26s of the 0.63s flight, which moves the landing point by roughly 1.8
units depending on approach speed. At full speed the player landed at x≈17.25
while the ledge ended at 16.7. The ledge was widened to span the whole landing
window, x 15.05 to 17.65, and `tools/check_platformer_reach.py` now simulates
mid-air direction reversal for every launch pad so this class of bug cannot come
back unnoticed.

**Floor 1, depth cues.** P1 could not judge how far or how high Roary was
travelling. With a fixed camera, moving away from it and moving up project
almost identically, so a still frame has nothing to tell them apart. That is a
property of the projection rather than the tuning. Roary now drops a ladder of
evenly spaced rungs to a ringed shadow on the surface below. The shadow gives
horizontal position and the ladder's length gives height. The rungs are evenly
spaced rather than a solid bar because the eye can count them. We expected fewer
falls landing short or long of the target.

**Floor 2, difficulty.** Both P1 and P2 said at debrief that they expected the
levels to be easier to tackle than they found them, and P2 spent most of a 30
minute session on Floor 2 and did not finish the tower. Top speed 16.5 → 15.0,
start speed 11 → 10, ramp 0.22 → 0.18, crate height 1.15 → 1.02, crumble delay
0.42 → 0.58, ice grip 0.30 → 0.40, coyote time 0.10 → 0.14. Spring rise went
4.20 → 4.60 because lowering the speed shortens every jump and left the spring
gaps with only a third of a unit of margin, which
`tools/check_tunnel_solvable.py` confirmed. We expected a first-time player to
reach the end of Floor 2 with time left to finish the tower. The intent is not
that every player clears Floor 2, only that it stops being the single place
where a session ends.

**Floor 2, non-colour tile cues.** No tester raised this one. The assignment asks
that where important information depends on colour or sound there is another
useful cue, and crumbling and ice tiles differed only in hue, while crates,
springs and speed tiles were already told apart by shape. Crumbling now carries a
dark irregular crack and ice four bright studs in a regular grid, so the two can
be told apart without relying on colour.

**Floor 3, the rock that could not be heard.** P1 reported the throwing mechanic
as unreliable and said the guard was not always alerted when it should have
been. P3, six days later and knowing nothing of P1's session, repeatedly threw
rocks from close to the guard, got no reaction, and carried on throwing from the
same range. That is two of three participants, and P2's baseline run ended on
this floor for the same reason.

The debriefs tell us what kind of failure this was. Asked what they expected to
happen, both P1 and P2 said they expected a thrown rock to distract the guard,
which is exactly what the mechanic is for, and P2 said the same again at the
retest. The players had the right idea and the game was not honouring it, which
is why the fix went into the rule and not only into the explanation.

A thrown rock always travelled its full `kF3RockThrowRange` of 8 units and never
stopped at the guard. The guard hears a landing within `kF3NoiseRadius`, 5.5
units. Throwing at a guard standing `d` units away therefore put the rock
`|8 - d|` from him, so the throw only worked when `2.5 <= d <= 13.5`. Standing
nearer than 2.5 units, which is the natural thing to do when you want a guard's
attention, sent the rock sailing past him and the noise landed out of earshot.
Nothing told this apart from a normal throw. The rock left Roary's hand, flew
and landed, exactly as a working throw does, so a player could only conclude the
mechanic was unreliable.

The rock now stops where its flight line passes within `kF3RockCatchRadius`, 1.3
units, of the guard. The guard is projected onto the flight line and that
projection clamped to the segment, so a guard standing behind the thrower or
beyond the landing point is correctly left out. A test across every throw
distance from 0.5 to 8.0 units confirms all of them now alert him, where
previously everything under 2.5 failed silently. A throw passing 0.5 units to
one side still alerts him, one passing 7 units away does not, and a guard 3
units behind the thrower does not catch the rock.

**Floor 3, showing the throw range and the hearing radius.** P3 completed the
whole game unassisted but called the stealth floor frustrating and asked
specifically to be shown the radius of the rock. P2, at the retest debrief, said
that while a rock was in the air they were not sure it would work. Both numbers
that decide whether a throw succeeds, how far the rock travels and how far its
noise carries, were invisible, so a failed throw taught nothing about why it
failed and a player could not form a rule about where to stand. While a rock
remains, the deck now shows where the next one will land and the circle its
noise will cover. The preview calls the same `rockLanding()` function the throw
itself uses, so the marker cannot promise something the throw will not do.

These last two are counted as two revisions rather than one because they fix
different failures. One is a defect in the rule and the other a defect in what
the player can see. Either on its own would have left half the problem, so a
fixed mechanic nobody understands, or a clear picture of a broken one.

## Round 2 Retest

P2 returning, 8 December 2026, revised build `7f2f8e1`. Baseline was `fdc321d`
on 2 December. P2 was chosen because every revision under test addresses
something they hit and P1 did not, and because P2 failed the task at baseline,
so an improvement shows up as a change in outcome rather than only as a faster
time. Same task, same 30 minute limit, same measures, and no assistance in
either session.

| | Round 1, `fdc321d` | Round 2, `7f2f8e1` |
|---|---|---|
| Outcome | Did not finish | Completed the tower |
| Route at fork 1 / 2 | Safe / safe | Safe / safe, unchanged |
| Hints in first 60s | Not recorded | 0 |
| Time to first successful jump | Not recorded | 15s |
| Asked about a shown control | Yes, confused at level start | No |
| Reached the end of Floor 2 | No | Yes |
| Cleared Floor 3 | No, stopped there | Yes, drew the guard in about 15s |

The Floor 2 softening is the change the retest was built to check and it gave
the clearest result in the round. P2 did not finish the tower at baseline and
finished it here.

The controls card did what it was meant to. At baseline P2 was confused at the
start of a level about the objective and which keys to use. With the card they
asked about nothing it had shown, needed no hints in the first minute, and
reached their first successful jump in 15 seconds.

The rock fixes also held. P2's baseline run ended on Floor 3 because they could
not draw the guard with a rock, got frustrated and stopped. On the revised build
they drew him in about 15 seconds and completed the floor. At the debrief they
said they expected a thrown rock to draw the guard, and that while it was in the
air they were not sure it would, an expectation they traced back to the baseline
attempt.

That last point is the most useful thing in the session. The dead zone was not
just annoying, it ended a playthrough. A participant who does not play games had
no way to tell a silently ineffective throw from a mis-aimed one, so the mechanic
read as unreliable rather than as something they were doing wrong.

Four things limit what this comparison proves. P2 has now played twice, so part
of the improvement is learning the game rather than the changes, and completing
a tower they had already seen two thirds of is easier the second time. All seven
revisions shipped in one build, along with the Floor 1 checkpoints, so this
session cannot say which change produced which effect; the Floor 2 and Floor 3
results are separable only because they concern different floors and different
failure modes, and the controls card and the depth cue are not separable at all.
One returning participant is a formative check rather than evidence about players
in general, and three of the four sessions across the whole phase ending in
completion is a count, not a rate. Finally,
P2's account of where their baseline run ended was given six days later at this
session; the original notes have the Floor 2 stall as the headline and no Floor 3
comment. The two are consistent, a slow Floor 2 then a hard stop on Floor 3, but
the Floor 3 detail is weaker than a contemporaneous observation and is marked as
such in the raw records.

Q1 is untouched by this session. P2 took the safe branch at both forks at
baseline and again here, so the retest adds nothing about whether the risky
branch ever appeals.

## Balance Rationale and Limitations

The meaningful choice is the pair of forks on Floor 1. Each fork is signposted
before the player commits. The safe branch is wide, slower and empty, and the
risky branch is narrow, shorter and carries three of the sixteen coins. Six
coins in total sit only on risky branches, and nothing on a safe branch can hurt
the player.

The branches are held far enough apart that a player on the safe route cannot
jump across to a coin-carrying risky ledge, because otherwise the safe route
would quietly pay the risky route's reward and the decision would stop meaning
anything. A player can always drop from a risky branch onto the safe one, and
that bail-out costs the coins not yet collected. The asymmetry is deliberate and
`tools/check_platformer_reach.py` asserts both halves of it.

Round 1 showed both branches were legible and both were playable, and each
produced the intended consequence. P1's risky route cost more attempts and saved
time overall, and P2's safe route was survivable but slow.

There is a confound worth naming. P1 plays games frequently and P2 does not, and
the split in route choice lines up exactly with the split in experience. The
first two sessions therefore cannot separate "the tradeoff is well judged" from
"experienced players take risks and inexperienced ones do not". Telling those
apart needs a second experienced player choosing safe, or a second novice
choosing risky.

P3 helped here. They play Nintendo games, so they are comfortable with
platformers without being the frequent player P1 is. They took the risky branch
at the first fork, deliberately and for the coins, failed it, and took the safe
branch at the second fork.

That is the most useful observation in the round for this question. It is the
first evidence of a player changing their route; P1 and P2 each picked one kind
of branch and stayed with it, which is what you would expect if temperament or
skill decided the matter before the level did, whereas P3 picked, paid and
revised. It also answers the second half of Q1, which was not only whether
anyone takes the risky branch but whether taking it feels worth the cost. P3's
answer was worth trying, and not worth repeating after it went badly, so the
cost registered. And it partly breaks the confound, since P3 is a reasonably
experienced player who ended on the safe branch, which is one of the two
observations named above. Only partly, though, because P3 arrived at safety
through failure rather than choosing it up front, and a frequent player choosing
safe from the start would be stronger.

So across three participants, one took risky throughout and finished, one took
safe throughout and did not finish at baseline, and one took risky, failed and
switched. All three understood the signposts well enough to make a choice before
committing, and nobody asked which branch was which. The branch chosen is still
correlated with how much each person plays games and three participants cannot
settle that. What the round does show is that the risky branch attracts players
rather than being ignored, and that its cost is legible enough to change a mind
inside a single session.

Coins collected out of sixteen, and deaths per branch, were not counted in any
session. Both were named in the protocol as Q1 measures and both were missed in
all four sessions, so route choice carried the question instead. A further round
should count them, since "attracts players" and "is worth the cost" are only
loosely evidenced by route choice on its own.

The design does not aim for both routes to be chosen equally often and the
assignment does not require it. It aims for both to be understandable before
committing and for each to carry a consequence the player can feel. On that
standard Round 1 was a pass.

## Verification and Performance

### Automated checks

`python3 tools/regression_check.py` runs 17 checks and all 17 pass. It covers a
clean build with zero warnings, both level completability checkers, every screen
launching, the controls card holding Floor 1 until dismissed, both end
conditions firing and returning to the tower, repeated consecutive restarts, and
one edge case, the end condition firing on the first frame of a level, which is
the tightest version of the deferred scene switch.

`python3 tools/clean_package_test.py` passes. It copies only the shipping files
into an empty folder, configures and builds from scratch, and runs the result:
64 files, 1495 KB, 0 warnings. It confirms `out/`, `vcpkg_installed`, `build/`,
`.vs/` and `.git` are absent from the package.

### Level completability

Both of Remberto's levels are verified from their own data before anyone plays
them, because a level that cannot be finished looks exactly like a player who is
bad at the game.

`check_platformer_reach.py` confirms every intended jump is physically possible
edge to edge, both branches of both forks reach their meeting point, no safe
platform can reach a coin-carrying risky one uphill, all coins are collectable
including four caught mid-air over a pit, and every launch pad catches all three
approach speeds.

`check_tunnel_solvable.py` searches all 194 segments for a route to the finish,
modelling holes, crates, springs and the speed ramp, and confirms each spring's
gap genuinely needs the spring and that no row demands a two-lane shift in one
segment.

### Performance

`PerfMonitor` records every frame of normal play and reports per floor. Each
floor was run for 600 frames on the tested machine. The first 20 of each are
discarded because shader compilation and texture upload happen there and would
otherwise dominate the average, which leaves 580 measured frames per floor,
roughly five seconds of continuous play each and nearly seven for the tunnel.
Figures are per frame in milliseconds, and the two right-hand columns count
frames that missed a 60 Hz budget of 16.7 ms and a 30 Hz one of 33.3 ms.

| Floor | Frames | Avg | 99th pct | Worst | >16.7 ms | >33.3 ms |
|---|---|---|---|---|---|---|
| Floor 1, Platform Peril | 580 | 8.34 ms (120 fps) | 12.22 ms | 17.18 ms | 1 | 0 |
| Floor 2, The Shifting Tunnel | 580 | 11.53 ms (87 fps) | 28.09 ms | 28.27 ms | 22 | 0 |
| Floor 3, Silent Paws | 580 | 8.33 ms (120 fps) | 12.92 ms | 13.26 ms | 0 | 0 |
| Top Floor, Rival Showdown | 580 | 8.33 ms (120 fps) | 12.35 ms | 12.91 ms | 0 | 0 |

The average is reported next to the worst frame on purpose, because a game
holding 120 fps that drops one 40 ms frame reads as smooth with a stutter and an
average hides that completely. Floor 2 is the heaviest scene, since it draws 26
segments of tunnel ahead and three behind across four faces, and it is the only
one with a meaningful count of frames over a 60 Hz budget. No frame anywhere went
over 33 ms, so no hitch should be visible.

No stutter was noticed while playing on the tested machine, including on Floor 2
where the 22 over-budget frames happen. That matches the numbers, since a 28 ms
frame is a single dropped refresh at 60 Hz, which is below what most players
notice in motion, and they are scattered rather than consecutive. Floors 3 and 4
held 120 fps with no frame over budget at all.

This is one machine and one configuration. Floor 2 is the heaviest scene and the
one closest to a budget, so a slower GPU would show the difference there first.

### Manual checks

Run by hand on the release build on 8 December 2026, covering what
`tools/regression_check.py` cannot. All passed.

Complete play:

- [x] Complete session of Floor 1, reaching the goal
- [x] Complete session of Floor 2, reaching the finish
- [x] Complete session of Floor 3, all four paws collected, exit through the door
- [x] Complete session of the Top Floor, Rocky beaten through all three phases
- [x] Climb the whole tower from a cold launch, unlocking each floor in turn

Restart and transitions, where the assignment asks for at least two consecutive
restarts:

- [x] Press R twice in a row mid-level on Floor 1, and the HUD, lives and coins
      reset
- [x] Lose all three hearts on the Top Floor twice in a row, and the fight
      resets both times with Rocky back to full health and the bosses back to
      phase 1
- [x] Get caught on Floor 3 twice in a row, and Roary returns to the start with
      paws already collected kept and rocks not refilled
- [x] Complete a floor, re-enter it from the tower, complete it again
- [x] Dismiss a controls card, and play begins immediately on all four floors
- [x] Press Esc during a controls card, and it leaves to the tower without starting

Edge cases:

- [x] Press keys during the Top Floor win banner, and the input does not leak
      into the next scene or re-trigger the ending
- [x] Dash at the exact moment Rocky's charge connects, and the invincibility
      wins so no heart is lost
- [x] Throw the last rock while the guard is already distracted, and the counter
      reaches zero with the alert timer restarting rather than stacking
- [x] Reach the Floor 3 door on the same frame the last paw is collected, and
      the door opens rather than needing a second approach

The README, this report, the video and the source all describe the same release
build.

## Reflection and Remaining Limitations

What Round 1 changed most about how we saw the game was not a bug. It was that
the person who does not play games stalled in a different place, and for
different reasons, than the person who does.

The revision I was least sure about was the aiming of the rock, because I
initially wanted to make it only show up once the rock was thrown so that it
would not take up the screen. It added clutter and I was unsure at first. After
testing, the outcome was good and the users enjoyed it.

What I would test next if I had another week is the enjoyment of the game
through level 2, as it is a fairly hard level. Although it was developed that
way, I want to know if it brings more frustration compared to enjoyment, and
from there make the revisions necessary.

The parry on the Top Floor is the clearest thing the testing left unresolved. It
is that floor's meaningful choice, since the dash is the only escape from a
charge and runs on a five second cooldown, so dashing into a charge to parry
means spending the escape to earn double damage. No participant used it much. P3
dodged away from Rocky far more often than through him, and P2 used the same
approach on both runs.

We do not treat that as a defect. The parry is a high-risk option in a fight
that is winnable without it, ten ordinary hits instead of five parried ones, and
a first-time player declining a risk they have just learned about is what we
would expect rather than a failure of the mechanic. Both the Top Floor controls
card and the on-screen prompt now name it explicitly, which is about as far as
we can push a player toward the harder option without taking the choice away.
Whether naming it changes anything is untested, because the card reached that
floor after the retest.

The honest limitation is that the floor's meaningful choice has never been
observed being used. Q1 was written about the Floor 1 forks and the evidence
answers it there, and nothing in the protocol measured Top Floor decisions. A
further round should count parries attempted against charges survived.

Three other things on Floors 3 and 4 ship as they are. Floor 3 has one guard,
and P1 said the floor felt too easy because of it; adding a second guard is a
balance change with evidence behind it, and we did not make it because it
arrived too late in the phase to be retested and an untested difficulty change
is a worse risk than a known-easy floor. The guard's vision cone is drawn
through walls, and while the guard cannot actually see through them because the
line-of-sight test is correct, the cone is one wedge with no occlusion so it
looks like it passes through dividers; the error makes players more cautious
than they need to be rather than less, which is the safer direction, but it is
still wrong on screen. And Owlsley arrives with four health left, so the third
phase is the shortest of the three and the fight's most crowded moment is also
its briefest; no participant commented on it, which is itself a limitation
because nobody was observed getting that far.

Known limitations shipping with this release:

- No audio of any kind.
- Progress is not saved between sessions, though restart within a session works.
- All art is primitives, with no textures or animation rigs.
- The per-floor `C` shortcut, which completed the current level, was removed so
  a floor cannot be skipped by a mistaken press. `U` on the tower menu was kept
  on purpose, because the tower starts with only Floor 1 unlocked and a marker
  should be able to reach the boss floor without first beating three levels. It
  is labelled on the menu rather than hidden. The command-line flags `--floor`,
  `--unlock-all` and `--skip-intro` remain for development and for recording the
  video, and they need explicit arguments at launch so they cannot be triggered
  during normal play.
- The camera is framed for a 1280×800 window, and narrower windows crop the sides.
- The built-in font is uppercase only.
- Only two Round 1 participants, from opposite ends of the experience range, so
  the route-choice findings are confounded with experience.

## Appendices

A, raw Phase III test records: `docs/playtest-records.md`.

B, definition of done: `docs/definition-of-done.md`.

C, screenshots: `docs/screenshots/`. All were captured from the release build
using the `--screenshot` flag and converted with `tools/ppm_to_png.py`. Floor
2's tile legend is not included as a still because it is shown in the video; a
single frame of the tunnel does not hold still long enough to read the legend and
the tile under Roary at the same time.

![Fork 1 on Floor 1: the LONG STAIR and LAUNCH PAD signposts, with the checkpoint flag between them](screenshots/1-fork-signposts.png)

Fork 1 on Floor 1. Both branches are named and costed before the player commits,
SAFE - 6 STEPS - NO COINS against RISKY - 3 LEDGES - 3 COINS.

![The controls card opening Floor 3, the scene frozen and blurred behind it](screenshots/2-controls-card.png)

The controls card opening Floor 3, with the scene frozen and blurred behind it
and Roary demonstrating in the inset. This is the revision that came from P2's
baseline session and the HW #4 feedback.

![Fork 2 on the midway ledge: WIDE PATH against NARROW LEAP](screenshots/3-fork2-signposts.png)

Fork 2, on the midway ledge: WIDE PATH against NARROW LEAP.

![Floor 3 aiming a rock: the landing marker and the ring showing how far the noise carries](screenshots/4-rock-aim-preview.png)

Floor 3 with a throw being aimed. The marker is where the rock will land and the
ring is how far the noise carries, so the player can see before throwing whether
the guard is inside it. This is the fix for the problem P2 and P3 both hit.

![Floor 4 with Rocky stunned: the ring on the deck and the prompt to attack](screenshots/5-rocky-stunned.png)

The Top Floor immediately after Rocky's charge hits the parapet. The ring on the
deck marks the punish window and the prompt reads ROCKY IS DOWN - TOUCH HIM TO
ATTACK.

D, verification output. Both scripts were run against the submitted commit on 11
December 2026. Re-run them with `python3 tools/regression_check.py` and
`python3 tools/clean_package_test.py`.

`tools/regression_check.py`, 17 checks, 17 passed, 0 failed:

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
7. Performance (100 frames per scene, from the runs above)
  PlatformerScene  avg 11.98 ms (83 fps)  worst 20.75 ms  over 33.3ms: 0
  TunnelScene      avg 12.53 ms (80 fps)  worst 28.94 ms  over 33.3ms: 0
  StealthScene     avg 12.18 ms (82 fps)  worst 24.68 ms  over 33.3ms: 0
  BossScene        avg 12.78 ms (78 fps)  worst 29.95 ms  over 33.3ms: 0
```

Those averages sit above the ones in the performance table and that is expected.
The regression script runs only 100 frames per scene, so the startup cost is
spread over a tenth as many frames as in the 600 frame runs. The worst frames
agree closely between the two, which is the figure that matters for whether a
stutter is visible.

The script also prints seven checks it cannot make itself because they need a
person at the keyboard. All seven were done by hand and all seven passed, and
they are the manual checks listed above.

`tools/clean_package_test.py`, passed:

```
copied 64 files
excluded: out, build, .vs, vcpkg_installed, x64, .git   (all absent)
package size 1494.5 KB
configure ok
build ok (0 warnings)
runs from the package ok
PASSED - the package builds and runs on its own.
```

This matters because it shows the submitted zip is self-contained. The script
copies only the tracked files into an empty folder, then configures, builds and
launches from that copy alone, so nothing in the build depends on a file left
over in our working directory.
