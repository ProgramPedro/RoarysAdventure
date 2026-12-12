# Definition of done — Roary's Adventure, Phase III

> **This is a draft. The scope calls in it are the team's to make, not Claude's.**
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

All four floors are offered as the submitted experience rather than one
nominated segment. Each is a complete, winnable level with its own mechanic,
and the tower's unlock chain is the progression that connects them. Phase III
testing covered all four: Floors 1 and 2 drove four of the revisions, Floor 3
drove two, and Floor 4 was played to completion by two of the three
participants.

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

Also deliberately out of scope for this phase:

- **A second guard on Floor 3.** P1 said one guard makes the floor too easy.
  It is a balance change with evidence behind it, but it arrived too late to
  be retested, and shipping an untested difficulty change is the worse risk.
- **Occlusion on the Floor 3 vision cone.** The guard's sight is correct; only
  the drawing passes through walls. The error makes players more cautious than
  they need to be, so it is the safe direction to leave it in.
- **Rescuing Pawlina.** Beating the top floor completes the tower, but the
  story's ending is not staged.

## Known issues shipping with this release

- The per-floor `C` shortcut, which completed the current level, was removed
  so a floor cannot be skipped by a mistaken press. `U` on the tower menu was
  kept on purpose: the tower starts with only Floor 1 open, and a marker
  should be able to reach the boss floor without first beating three levels.
  It is labelled on the menu.
- The camera is framed for a 1280×800 window; narrower windows crop the sides.
- The built-in font is uppercase only.
- Floor 3: one guard only, and the vision cone draws through walls even though
  the guard cannot see through them.
- Floor 4: the parry has never been observed being used by a participant. It
  is a high-risk option in a fight winnable without it, and the controls card
  that names it reached Floor 4 after the retest, so its effect on uptake is
  untested.
- Floor 4: Owlsley joins with four of Rocky's ten health left, so the
  three-boss phase is the shortest of the three.

## Tested setup

| | |
|---|---|
| Machine | MacBook Pro (Mac16,1), Apple M4, 10 cores, 16 GB |
| Display | Built-in Liquid Retina XDR, 3024×1964 |
| OS | macOS 26.5.2 (build 25F84) |
| Compiler | Apple clang 21.0.0 |
| Build | CMake 4.2.1, Ninja 1.13.2, vcpkg manifest mode |

Both team members developed and tested on macOS. The project configures for
Windows through the `windows-x64` preset and Visual Studio 2022, but **no
Windows machine was used in Phase III**, so that path is unverified and is not
claimed as a tested setup.

## What "done" blocks on

The release is done when all of the following are true:

1. `python3 tools/regression_check.py` passes every automated check
2. `python3 tools/clean_package_test.py` builds and runs from a fresh folder
3. Four Phase III sessions are recorded in `docs/playtest-records.md`
4. Three evidence-backed revisions are implemented, two retested in Round 2
5. README, report, video and source all describe the same commit
