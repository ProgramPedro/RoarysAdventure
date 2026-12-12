# Definition of Done

Roary's Adventure, Phase III. Written before we added more work, so that
finished means something specific rather than that we ran out of time.

## The Core Experience

Roary climbs a four floor tower to rescue Pawlina. Each floor is a different
genre, a 3D platformer, an auto-running tunnel, a stealth room and a boss fight,
and the tower menu is the hub that ties them together.

A player who sits down with no explanation should be able to find the objective,
learn the controls from the card that opens each floor, play a floor to a clear
win or loss, and restart without relaunching the program.

All four floors are the submitted experience rather than one nominated segment.
Each is a complete, winnable level with its own mechanic, and the tower's unlock
chain is the progression that connects them. Phase III testing covered all four.
Floors 1 and 2 drove four of the revisions, Floor 3 drove two, and the Top Floor
was played to completion by two of the three participants.

## In Scope for This Release

All four floors playable start to finish, reachable from the tower menu.

A controls card at the start of every floor.

Floor 1: two signposted route choices, four checkpoints, depth cues.

Floor 2: eight taught acts across 194 segments, five tile types.

Clear success and failure states on every floor, and restart without
relaunching.

Build and run from the submitted package alone, on the tested setup below.

## Deliberately Out of Scope

The assignment asks which features were left out on purpose, so here they are.

No audio of any kind. No sound effects and no music, so a stomp, a coin and a
wipeout are all silent. This is the biggest single omission and it is
deliberate, because adding an audio library and authoring the cues was more than
the remaining time allowed, and a half-done soundscape reads worse than none.

No saved progress. Unlocks live in memory and are lost on quit. Restarting
within a session works, which is what the assignment asks for, and persistence
between sessions was not attempted.

No final art. Every character and object is built from primitives with flat
colours, with no animation rig and no textures.

No difficulty setting. One tuning for everyone.

A second guard on Floor 3 is also out of scope for this phase. P1 said one guard
makes the floor too easy, so it is a balance change with evidence behind it, but
it arrived too late to be retested and shipping an untested difficulty change is
the worse risk.

So is occlusion on the Floor 3 vision cone. The guard's sight is correct and
only the drawing passes through walls, and the error makes players more cautious
than they need to be, so leaving it is the safe direction.

So is rescuing Pawlina. Beating the top floor completes the tower, but the
story's ending is not staged.

## Known Issues Shipping with This Release

The per-floor `C` shortcut, which completed the current level, was removed so a
floor cannot be skipped by a mistaken press. `U` on the tower menu was kept on
purpose, because the tower starts with only Floor 1 open and a marker should be
able to reach the boss floor without first beating three levels. It is labelled
on the menu.

The camera is framed for a 1280×800 window, and narrower windows crop the sides.

The built-in font is uppercase only.

Floor 3 has one guard only, and the vision cone draws through walls even though
the guard cannot see through them.

On the Top Floor the parry has never been observed being used by a participant.
It is a high-risk option in a fight winnable without it, and the controls card
that names it reached that floor after the retest, so its effect on uptake is
untested.

Also on the Top Floor, Owlsley joins with four of Rocky's ten health left, so
the three-boss phase is the shortest of the three.

## Tested Setup

| | |
|---|---|
| Machine | MacBook Pro (Mac16,1), Apple M4, 10 cores, 16 GB |
| Display | Built-in Liquid Retina XDR, 3024×1964 |
| OS | macOS 26.5.2 (build 25F84) |
| Compiler | Apple clang 21.0.0 |
| Build | CMake 4.2.1, Ninja 1.13.2, vcpkg manifest mode |

Both of us developed and tested on macOS. The project configures for Windows
through the `windows-x64` preset and Visual Studio 2022, but no Windows machine
was used in Phase III, so that path is unverified and we are not claiming it as
a tested setup.

## What Done Blocks On

The release is done when all of these are true:

1. `python3 tools/regression_check.py` passes every automated check
2. `python3 tools/clean_package_test.py` builds and runs from a fresh folder
3. Four Phase III sessions are recorded in `docs/playtest-records.md`
4. Three evidence-backed revisions are implemented, two retested in Round 2
5. README, report, video and source all describe the same commit
