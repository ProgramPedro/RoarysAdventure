# Roary's Adventure: Save Pawlina!
## Final design and testing report — CAP4052 Phase III

**Team:** [NAME 1] (Panther ID [____]) · [NAME 2] (Panther ID [____])
**Release build:** `[COMMIT HASH]` · **Baseline build:** `fdc321d` (21 Nov 2026)
**Tested on:** MacBook Pro (Mac16,1), Apple M4, 16 GB, macOS 26.5.2 (25F84),
Apple clang 21.0.0, CMake 4.2.1, Ninja 1.13.2

> **Working draft.** Sections marked **[FILL]** need data that does not exist
> yet. Section 9 should be written in your own words — it is the part a
> marker reads for whether you understood your own project. Delete this box
> before submitting.

---

## 1. Intended experience and definition of done

**In one sentence:** Roary climbs a four-floor tower to rescue Pawlina, meeting
a different genre on each floor, and decides on Floor 1 whether extra coins are
worth a riskier route.

A player with no explanation should be able to find the objective, learn the
controls from the card that opens each floor, play to a clear win or loss, and
restart without relaunching the program.

**Done means:** all four floors playable start to finish from the tower hub;
clear success and failure states; restart without relaunch; and the submitted
package building and running on its own. Audio, saved progress, final art and
a difficulty setting are **deliberately out of scope** — see
`docs/definition-of-done.md` for the full list and the reasoning.

---

## 2. Response to HW#4 feedback

| Feedback item | Response / implementation | Verification / remaining limitation |
|---|---|---|
| "The report does not explicitly state the two answerable playtest questions requested before Round 1. For future assignments, write both questions before testing and identify which observation or measure answers each one." | Both Phase III questions were written and frozen before any Round 1 session, each paired with the specific measure that answers it. They appear in Section 3 below, ahead of any results, and in the protocol section of `docs/playtest-records.md`. | Both questions were defined before the first Phase III session on 2 December. Each session row records the named measure for its question. **Limitation:** the Round 1 sessions captured the outcome measure (task completion within the time limit) and route choice, but not attempt counts or coin totals — see Section 4. |

No other actionable items were raised. The feedback also noted the integrated
game and playtest evidence positively; those elements were preserved rather
than reworked.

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
**Evidence:** P2 spent most of a 30-minute session on Floor 2 and did not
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

## 6. Round 2 retest **[FILL — not yet run]**

**Returning participant:** P2 is recommended. Every revision under test
addresses something P2 hit and P1 did not, and P2 failed the task, so an
improvement shows as a change in outcome rather than only in time.

| | Round 1 (baseline) | Round 2 (revised) |
|---|---|---|
| Outcome | Did not finish | **[FILL]** |
| Route at fork 1 / 2 | Safe / safe | **[FILL]** |
| Hints in first 60 s | Not recorded | **[FILL]** |
| Time to first successful jump | Not recorded | **[FILL]** |
| Asked about a shown control | Yes (controls generally) | **[FILL]** |
| Reached the end of Floor 2 | No | **[FILL]** |

**Interpretation caveats to apply when writing this up:**
- The participant has played before, so faster completion alone does not
  establish that a change worked.
- Four revisions shipped together. The comparison cannot isolate any single
  change's effect, and should not be presented as if it could.
- **[FILL: report the result honestly even if it is mixed or negative.]**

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
split in route choice lines up exactly with the split in experience, so this
evidence cannot separate *"the tradeoff is well judged"* from *"experienced
players take risks and inexperienced ones do not."* Distinguishing them needs a
second experienced player choosing safe, or a second novice choosing risky.
Neither session provides that. **[FILL: say what P3 did, and whether it helps.]**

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
per floor. The first 20 frames of each segment are discarded because shader
compilation and texture upload happen there. Figures below are from a headless
run of 120 frames per floor on the tested machine; **[FILL: re-measure over a
longer normal play session and replace these numbers.]**

| Segment | Frames | Avg | 99th pct | Worst | >16.7 ms | >33.3 ms |
|---|---|---|---|---|---|---|
| Floor 1 — Platformer | 100 | 9.23 ms (108 fps) | 14.33 ms | 14.33 ms | 0 | 0 |
| Floor 2 — Tunnel | 100 | 11.88 ms (84 fps) | 25.24 ms | 25.24 ms | 9 | 0 |
| Floor 3 — Stealth | 100 | 8.50 ms (118 fps) | 17.60 ms | 17.60 ms | 1 | 0 |
| Floor 4 — Boss | 100 | 8.42 ms (119 fps) | 15.78 ms | 15.78 ms | 0 | 0 |

The average is reported alongside the worst frame deliberately: a game holding
120 fps that drops one 40 ms frame reads as "smooth with a stutter", and an
average hides that entirely. Floor 2 is the heaviest scene — it draws up to 26
segments of tunnel across four faces — and is the only one with a meaningful
count of frames over a 60 Hz budget. No frame anywhere exceeded 33 ms, so no
hitch should be visible. **[FILL: note any stutter you actually see.]**

### 8.4 Manual checks **[FILL — tick these off]**
- [ ] Complete session of Floor 1, reaching the goal
- [ ] Complete session of Floor 2, reaching the finish
- [ ] Press R twice in a row mid-level; HUD, lives and coins reset correctly
- [ ] Dismiss the controls card; play begins immediately
- [ ] Press Esc during the controls card; leaves to the tower
- [ ] Complete a floor, re-enter from the tower, complete it again
- [ ] README, report, video and source all describe the same commit

---

## 9. Reflection and remaining limitations

> **Write this section yourselves.** It is the part that shows you understood
> your own project, and it should sound like you. Prompts below, not text to
> keep.

- What did Round 1 change about how you saw the game? The most useful finding
  was arguably not a bug but that the person who does not play games stalled in
  a different place, and for different reasons, than the person who does.
- Which revision are you least sure about, and why?
- What would you test next if you had another week?
- **[FILL]** Floors 3–4 limitations from your teammate's testing.

**Known limitations shipping with this release:**
- No audio of any kind.
- Progress is not saved between sessions; restart within a session works.
- All art is primitives; no textures or animation rigs.
- Debug shortcuts `C` (complete floor) and `U` (unlock all) are still enabled.
  **[CONFIRM: ship or gate these?]**
- The camera is framed for a 1280×800 window; narrower windows crop the sides.
- The built-in font is uppercase only.
- Floor 3: one guard; the vision cone draws through walls.
- Only two Round 1 participants, from opposite ends of the experience range,
  so route-choice findings are confounded with experience.

---

## Appendices

- **A — Raw Phase III test records:** `docs/playtest-records.md`
- **B — Definition of done:** `docs/definition-of-done.md`
- **C — Screenshots:** **[FILL: fork signposts, controls card, depth cue,
  Floor 2 tile types, checkpoint flag]**
- **D — Verification output:** paste the console output of
  `regression_check.py` and `clean_package_test.py`
