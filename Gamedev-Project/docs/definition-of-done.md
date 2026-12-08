# Definition of done — Roary's Adventure, Phase III

> **This is a draft. The scope calls in it are the team's to make, not Claude's.**
> Read every line marked **[CONFIRM]** and change it if you disagree. Delete
> this note before submitting.

HW#5 Section 1 asks for a short definition of done written *before* adding more
work, so that "finished" means something specific rather than "we ran out of
time".

---

## The core experience

Roary climbs a four-floor tower to rescue Pawlina. Each floor is a different
genre — a 3D platformer, an auto-running tunnel, a stealth room, and a boss
fight — and the tower menu is the hub that ties them together.

A player who sits down with no explanation should be able to find the
objective, learn the controls from the card that opens each floor, play a
floor to a clear win or loss, and restart without relaunching the program.

**[CONFIRM]** Is that the experience you want judged? If the real centre of the
project is Floors 1–2 and the other two are supporting, say so here — the
assignment explicitly allows a single well-developed segment to carry the
phase.

## In scope for this release

- All four floors playable start to finish, reachable from the tower menu
- A controls card at the start of Floors 1 and 2
- Floor 1: two signposted route choices, four checkpoints, depth cues
- Floor 2: eight taught acts across 194 segments, five tile types
- Clear success and failure states on every floor, and restart without relaunch
- Build and run from the submitted package alone, on the tested setup below

## Deliberately out of scope

Listing these is not an apology — the assignment asks which features were left
out on purpose, and an honest list scores better than silence.

- **Audio.** No sound effects or music anywhere. A stomp, a coin and a wipeout
  are all silent. This is the largest single omission and it is deliberate:
  adding an audio library and authoring cues was more than the remaining time
  allowed, and a half-done soundscape reads worse than none.
- **Saved progress.** Unlocks live in memory and are lost on quit. Restarting
  within a session works, which is what the rubric requires; persistence
  between sessions was not attempted.
- **Final art.** Every character and object is built from primitives with flat
  colours. There is no animation rig and no textures.
- **A difficulty setting.** One tuning for everyone.

**[CONFIRM]** Add anything else you decided not to do, and remove anything here
you actually intend to finish.

## Known issues shipping with this release

- **[CONFIRM]** Debug shortcuts are still enabled: `C` completes the current
  floor and `U` unlocks every floor. Decide whether to ship these or gate them
  behind a flag — a marker who presses `C` skips the level.
- The camera is framed for a 1280×800 window; narrower windows crop the sides.
- The built-in font is uppercase only.
- Floor 3: one guard only, and the vision cone draws through walls even though
  the guard cannot see through them.
- **[CONFIRM]** Anything your teammate's Phase III testing turns up on Floors
  3–4.

## Tested setup

| | |
|---|---|
| Machine | MacBook Pro (Mac16,1), Apple M4, 10 cores, 16 GB |
| Display | Built-in Liquid Retina XDR, 3024×1964 |
| OS | macOS 26.5.2 (build 25F84) |
| Compiler | Apple clang 21.0.0 |
| Build | CMake 4.2.1, Ninja 1.13.2, vcpkg manifest mode |

**[CONFIRM]** If your teammate tested on Windows, add that row — the README is
supposed to name every setup the game was actually verified on.

## What "done" blocks on

The release is done when all of the following are true:

1. `python3 tools/regression_check.py` passes every automated check
2. `python3 tools/clean_package_test.py` builds and runs from a fresh folder
3. Four Phase III sessions are recorded in `docs/playtest-records.md`
4. Three evidence-backed revisions are implemented, two retested in Round 2
5. README, report, video and source all describe the same commit
