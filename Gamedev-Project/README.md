# Roary's Adventure: Save Pawlina!

CAP 4052 group project.

## Team Members

Names: Pedro Re, Remberto Silva

Panther IDs: 6409617 , 6441494

## Approved Concept

Approved Concept: a 3D platformer made of minigame levels, each a
reinterpretation of a different classic game, with Roary travelling through them
to save Pawlina. Core mechanics are movement, jumping and interacting with items,
in a world built around FIU blue and gold, using C++ with OpenGL, GLFW and GLM.

Two things changed while building HW #3. Levels are selected from a tower rather
than a world map, which stacks them and makes the climb the progression. The
final boss became Rocky the bull and the rival school mascots instead of a giant
lizard. The HW #3 goal, a playable prototype with level selection, simple levels
and enemies to dodge, is met, and the boss fight originally planned for HW #4 is
already in as a first version.


## Gameplay Video

**HW #5 (current):** https://youtu.be/QJ0voM_DB-o

Recorded from a normal launch on the submitted build. Shows the tower menu, each
floor's controls card, Floor 1's branching fork, Floor 2's tunnel, Floor 3's
stealth run with the rock aim preview, and the Top Floor boss fight including the
parry, Sebastian joining, Owlsley's pass and the end condition.

**HW #4 (earlier alpha, kept for reference):** https://youtu.be/MJoa_4KcZnw

Roughly three minutes, recorded from a normal launch. Shows the tower menu, the
Top Floor boss fight in full including the parry and Sebastian joining at half
health, an end condition, a restart without relaunching, and a short pass over
Floors 1 to 3.

## Objective

Roary, FIU's panther, climbs a tower to rescue Pawlina. Each floor of the tower
is a level based on a different classic game genre. Clear a floor to unlock the
one above it, and reach the top to face the school mascots.

Floor 1, Platform Peril: run and jump across the platforms to reach the goal.

Floor 2, The Shifting Tunnel: reach the end of the tunnel without falling off.

Floor 3, Silent Paws: collect all four paws without getting caught, then exit through the door.

Top Floor, Rival Showdown: beat Rocky the bull while Sebastian and Owlsley join in to help him.

## Controls

### Tower Menu

W and S or Up and Down: move the selection up and down the tower

Enter or Space: enter the selected floor

Mouse: hover a floor to select it, click to enter

U: unlock every floor, so the tower can be marked without playing through

Esc: quit


### Floor 1: Platform Peril

W A S D or arrow keys: move

Space: jump, hold for a higher jump or tap for a hop

R: respawn

### Floor 2: The Shifting Tunnel

A and D or Left and Right: strafe

Space, W or Up: jump

R: restart the run

### Floor 3: Silent Paws

W A S D or arrow keys: move

Shift: sneak, slower but the guard cannot see as far

E: throw a rock straight ahead. You only carry two for the whole floor.

### Top Floor: Rival Showdown

W A S D or arrow keys: move

Space: dash, Roary cannot be hurt while dashing. Dashing through Rocky while he
is charging parries him, and the next hit then does double damage.

### On Every Floor

Esc: back to the tower


## Phase III Changes

What changed since the HW#4 submission. Every item below came from a Phase III
playtest session except where noted; the sessions themselves are in
`docs/playtest-records.md` and the reasoning in `docs/final-report.md`.

### From Round 1 playtesting

**Floor 1 — an unlandable jump.** P1 found a launch-pad jump that could not be
landed when approached at full speed from the left: reversing in mid-air costs
about 0.26s of a 0.63s flight and moved the landing roughly 1.8 units. The
ledge was widened to span the whole landing window, and the reachability
checker now simulates mid-air direction reversal so the same class of bug
cannot reappear unnoticed.

**Floor 1 — depth cues.** P1 could not judge how high or how far Roary was
travelling. He now drops a ladder of evenly spaced rungs to a ringed shadow,
so height reads as a length rather than a position on screen.

**Floor 1 — checkpoints.** A death now costs one section rather than the whole
climb.

**Floor 2 — difficulty.** P2 spent most of a 30-minute session on Floor 2 and
did not finish the tower. Top speed 16.5 → 15.0, start speed 11 → 10, ramp
0.22 → 0.18, crate height 1.15 → 1.02, crumble delay 0.42 → 0.58, ice grip
0.30 → 0.40, coyote time 0.10 → 0.14. The spring rise was raised 4.20 → 4.60
because the lower speed shortened every jump.

**Floor 2 — non-colour tile cues.** Not from a playtest. Crumbling and ice tiles
were distinguished by colour alone; both now carry a shape as well, so the
information does not depend on colour.

**Floor 3 — the rock that could not be heard.** A thrown rock always travelled
its full 8-unit range and never stopped at the guard, so throwing from nearer
than 2.5 units sent it past him and the noise landed outside his 5.5-unit
hearing radius. Two of three participants hit this, and it ended P2's baseline
run. A rock now stops where its flight line passes within 1.3 units of the
guard.

**Floor 3 — the aim preview.** Neither the throw range nor the hearing radius
was visible, so a failed throw taught nothing. The deck now shows where the
next rock lands and the circle its noise covers, drawn from the same function
the throw itself uses.

**All floors — a controls card.** Each floor opens with a card that freezes the
scene, names each key beside what it does, and shows Roary performing the
action in a 3D inset. Floors 1 and 2 received this from P2's session; Floors 3
and 4 were given the same card afterwards so the whole tower introduces itself
the same way.

### Added this phase, not from playtesting

**Owlsley, the third boss.** The top floor now has three phases. Rocky fights
alone from 10 health, Sebastian joins at 7, and Owlsley at 4. Owlsley crosses
the arena from outside it along a zig zag drawn on the deck beforehand, then
leaves and returns on a new line.

**The parry.** Dashing through Rocky while he is charging parries him and the
next hit does double damage.

### Release preparation

**Per-floor skip removed.** `C`, which completed the current level, no longer
exists, so a floor cannot be skipped by a mistaken key press. `U` on the tower
menu was kept so a marker can reach the boss floor without beating three
levels first; it is labelled on the menu. The command-line flags `--floor`, `--unlock-all` and `--skip-intro`
remain for development and for recording the video; they need explicit
arguments at launch and cannot be triggered during play.

**Verification tooling.** `tools/regression_check.py` runs 17 automated
release checks; `tools/clean_package_test.py` builds the shipping files in an
empty folder to prove the submission is self-contained; `PerfMonitor` records
per-floor frame times and prints a summary on exit.

## Implemented Features

### General

Tower menu where each floor is a level, and floors unlock in order.

Scene system that switches between the menu and the floors safely.

Mascot characters built from simple 3D shapes.

Built in bitmap font for all on screen text.

### Floor 1: Platform Peril

3D platforming with variable jump height.

Coyote time, jump buffering and jump cut for responsive controls.

Moving platforms that carry the player.

Enemies, item blocks, bounce pads and coins. Walkers can be stomped, spikers cannot.

Three lives, with knockback and brief invulnerability after a hit.

Meaningful choice: the climb forks twice, and a signpost at each fork names both
branches. The safe branch is wide, slow and empty; the risky branch is narrow and
short and carries three coins and an enemy. The rule that creates the consequence
is that coins only exist on the risky side, so a player who wants them has to
take the harder platforming.

### Floor 2: The Shifting Tunnel

Auto running down a square tunnel.

Running off the side of a surface moves the player onto the next wall, rotating gravity.

Jumping across gaps. Falling restarts the run.

Orientation is held as one of four faces rather than a free rotation, so gravity
can never drift out of alignment with the tunnel.

Tile types: plain tiles, holes, crates to dodge, crumbling tiles that fall away a
moment after being touched, springs that cross gaps nothing else can, speed tiles
and ice.

### Floor 3: Silent Paws

Top down movement with wall collision and wall sliding.

A guard that patrols a loop of waypoints, pausing at each one.

Vision cone: the guard sees Roary only when he is in range, inside the cone, and not behind a wall.

Being seen means getting caught. Roary goes back to the start but keeps the paws he collected.

Sneaking shortens how far the guard can see, and the cone shrinks to match.

Four collectible paws, one in each room, that unlock the exit door.

Throwable rocks: a rock flies straight ahead of Roary and lands at its full range or at the first wall in the way.

Noise distraction: a rock landing near the guard makes him look at it for a few seconds, then turn back and carry on along his route.

Meaningful choice: Roary carries only two rocks for the whole floor, and they are
not replaced when he is caught. The guard's patrol ends with him pausing in the
room the exit is in, facing the door, so leaving usually costs a rock. The rule
that creates the consequence is simply scarcity plus that patrol: a rock spent
early to slip past the guard is a rock that is not there at the exit, and a
player who spends both has to read the rest of the lap and wait the pause out
instead.

Feedback minimal. The cone turns amber while the guard is distracted, the door turns green when it opens, and Roary flashes red when caught.

### Top Floor: Rival Showdown

Round arena with a dash that has invincibility and a cooldown.

Rocky the bull, driven by a state machine with the states Waiting, Telegraph, Charging, Stunned and Recover.

Telegraphed charges: Rocky faces Roary, then locks his aim and turns red while he winds up, then charges in a straight line.

Rocky is stunned and turns orange when he hits the wall. Touching him then damages him.

Rocky has six health, so the fight is six ordinary hits or three parried ones.

Meaningful choice: the parry. Dashing through Rocky while he is charging parries
him, he flashes bright orange, PARRY appears on screen, and the next hit takes
two health instead of one. The rule that creates the consequence is that the dash
is also the only escape from a charge and is on a five second cooldown, so going
for a parry means running at the bull and giving up the escape to earn it.

Sebastian the ibis joins once Rocky is down to three health and from then on both
attack at the same time, each on its own timer, so their attacks overlap. His
attack is an aerial ground pound: he hovers and drifts after Roary, marks a
circle on the deck, then drops onto it. The circle is a snapshot taken when the
telegraph starts and does not follow the player, so it can always be walked out
of without spending the dash.

Sebastian cannot be damaged. Rocky is the ring leader, so beating him ends the
floor whatever the bird is doing, and the interface says so while Sebastian is on
screen.

Hearts for Roary, with brief invulnerability after a hit. The fight restarts after three hits.

Roary is tinted pale blue while he cannot be hurt.

## Technology Stack

Language: C++20

Graphics: OpenGL 3.3 core profile

Window and input: GLFW

OpenGL loader: GLAD

Math: GLM

Build system: CMake 3.24 or newer, with presets

Package manager: vcpkg

## Dependencies

All libraries are installed automatically by vcpkg from vcpkg.json the first
time the project is configured.

GLFW 3: creating the window and reading the keyboard and mouse

GLAD: loading the OpenGL 3.3 functions

GLM: vectors, matrices and other 3D math

You also need:

CMake: version 3.24 or newer

vcpkg: the package manager

macOS: Ninja and a C++20 compiler from the Xcode command line tools

Windows: Visual Studio 2022 with the Desktop development with C++ workload, which includes vcpkg

## Build and Run Instructions

### macOS

Install CMake and Ninja, clone vcpkg, and set VCPKG_ROOT to the vcpkg folder.
Then run these from the project folder:

```bash
cmake --preset mac
cmake --build --preset mac
./out/build/mac/roary
```

### Windows

Option A: open the project folder in Visual Studio 2022, choose the windows x64
preset, then build and run roary.exe.

Option B: open a Developer Command Prompt for VS 2022 in the project folder and run:

```bat
cmake --preset windows-x64
cmake --build --preset windows-x64
out\build\windows-x64\Debug\roary.exe
```

The first configure downloads and builds the libraries and can take a few minutes.

### Optional Testing Options

Add these after the program name when running it:

```
--unlock-all     start with every floor unlocked
--floor 3        start directly on that floor, skipping the menu
```

## Known Limitations

This is a prototype. All characters and objects are simple shapes with flat
colours, and there is no animation, sound or music.

Progress is not saved between sessions.

The built in font is uppercase letters only.

The per-floor C shortcut was removed. U on the tower menu unlocks every floor and was kept deliberately so the game can be marked without playing three levels first. The command line flags --floor, --unlock-all and --skip-intro remain for development and for recording the demonstration video; they require explicit arguments at launch and cannot be triggered during normal play.

The camera is framed for a 1280 by 800 window, so narrower windows crop the sides.

Floor 3: there is only one guard.

Floor 3: the vision cone is drawn through walls, though the guard cannot actually
see through them. The error is in the safe direction, since it makes the player
more cautious than they need to be rather than less.

Floor 3: the guard walks through Roary, and he turns to look at a noise rather
than walking over to investigate it.

Floor 3: thrown rocks land instantly, with no flight animation.

Top floor: Owlsley the owl is not in the fight. Rocky and Sebastian are.

Top floor: rescuing Pawlina at the end is not implemented yet.

Top floor: Sebastian cannot be damaged by design, not as a limitation, because
Rocky is the ring leader and beating him ends the floor.

## Contribution Statement

Pedro Re (6409617): Floor 3 Silent Paws and the Top Floor boss fight, including
the guard patrol and vision, the paw pickups and exit door, the rock throwing and
noise distraction, the dash and parry, Rocky's state machine and Sebastian's
ground pound. Shared work on the mascot models and Config.

Remberto Silva (6441494): Floor 1 Platform Peril and Floor 2 The Shifting Tunnel,
including the platforming controller, enemies, item blocks and bounce pads, the
tunnel's four face orientation system and its tile types, the shared collision
helpers and the screenshot tool.

Both: the level select tower, the scene system, the shared renderer and mascot
models, and this README.

## External Asset Credits

No external art, models, textures, sounds or fonts are used. Every character and
object is built from basic shapes in code, with help from GenAI, and the on screen
font is a bitmap font defined in src/core/BitmapFont.h.

Third party libraries are used under their own open source licenses:

GLFW: https://www.glfw.org

GLAD: https://github.com/Dav1dde/glad

GLM: https://github.com/g-truc/glm

Technique reference: the moving platform ordering on Floor 1 follows Maddy
Thorson's Celeste and TowerFall physics write up.

## Project Structure

src/main.cpp: window, OpenGL setup and the main loop

src/core: shared engine code, including the renderer, input, camera, scene manager, progress, text and Config.h

src/scenes/LevelSelectScene: the tower menu

src/scenes/PlatformerScene: Floor 1

src/scenes/TunnelScene: Floor 2

src/scenes/StealthScene: Floor 3

src/scenes/BossScene: Top floor

All tuning values, such as sizes, speeds, colours and level layouts, are in
src/core/Config.h. The Floor 1 and Floor 2 layouts are in PlatformerLevel.h and
TunnelLevel.h.

docs: the written submission. `final-report.md` is the Phase III design and
testing report, `playtest-records.md` holds the raw session notes it draws on,
and `definition-of-done.md` is the scope agreement written before the phase
started. `docs/screenshots` holds the figures used in the report's Appendix C.

tools: verification and packaging scripts. `regression_check.py` runs the
automated release checks, `clean_package_test.py` proves the submission builds
on its own, `check_platformer_reach.py` and `check_tunnel_solvable.py` prove
Floors 1 and 2 are completable, `ppm_to_png.py` converts `--screenshot` output,
and `md_to_print_html.py` renders a report to PDF-ready HTML.


## Exporting the Reports to PDF

The reports are written in Markdown. To produce a PDF without installing
anything:

```bash
python3 tools/md_to_print_html.py docs/final-report.md docs/export/final-report.html
open docs/export/final-report.html
```

Then File > Print > Save as PDF in the browser. The generated HTML embeds the
screenshots, so it is a single portable file; `docs/export/` is not tracked
because it is derived from `docs/*.md`.


## Gen AI Statement

Generative AI was used to help with the syntax and to help guide us through building some dificult processes (Specifically Claude)

Example prompts:

"I want to ensure that when a rock is thrown, the guard looks in that direction. When multiple rocks are thrown, and the path should still be followed. That means the first direction should be source of truth? Provide me a way to implement without giving it away" 

"I want to ensure that when roary jumps over the NPC mobs that they flatten then disapear giving the player visual feedback, can you help me to figure this out without giving the answer away so i can learn" 

"I found some code for a recreation of the run game I want to build out similar mechanics so can you break down how this code works so I have a better understand for when i build my own" 

"I am planning on making sure rocky enters a stunned state when hitting a wall. Could we utilize the clamp feature that has been implemented to alert when rocky has hit a wall" 

Verified through consistent testing and reading through materials learned in close (powerpoints, videos, etc.)
