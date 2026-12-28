# Minigames · what goes in and what comes back

[Engine walkthrough](../engine.md) · [FIELD scripts](field.md) · [Gameplay tests](../build.md#gameplay-tests)

## How a script launches a game

Start at [`OpcodeFuncMgame`](../../src/common/field/field_transitions_audio.inc). This eleven-byte instruction
encodes the return map, X and Y coordinates, walkmesh triangle, facing direction and minigame ID.
Those coordinates describe where the party will appear **after** the minigame. The handler sets
`EVTCMD_LOAD_MINIGAME` and yields.

[`FIELD_Main`](../../src/common/field/field_main.c) translates the ID into a game state.
[MAIN](../../src/PREVIEWS/main/main.c) reads the corresponding file, decompresses it into
`MODULE_ADDR` and calls its entry point. On return it records the previous mode, selects FIELD
and requests a map change. Each overlay has its own way to leave the result behind.

| Overlay | Start reading here | What FIELD can read afterwards |
|---|---|---|
| CHOCOBO | [`MINI_Chocobo`](../../src/retail/chocobo/main.c) | Bank 3 stores the first racer's finishing place minus one |
| HIGHWAY | [`MINI_Highway`](../../src/retail/highway/highway.c) | Five HP gauges in bank 1 for the story, or score and high score in bank 3 for G-Bike |
| JET | [`MINI_Jet`](../../src/retail/jet/jet.c) | MAIN splits the score into bank 2 bytes 98 and 99, low byte first |
| CONDOR | [`CondorMainLoop`](../../src/retail/condor/main_loop.c) | Allied, enemy and defeated counts, a loss flag and remaining gil |
| SNOBO | [`MINI_Snobo`](../../src/retail/snobo/main.c) | The route selects a location for the landing |
| SNOBO2 | [`MINI_Snobo2`](../../src/retail/snobo2/main.c) | The Gold Saucer game manages its own records and ghost data |
| SUBMAR | [`SubMain`](../../src/retail/submar/main.c) | Bank 4 byte 93 selects the mission. MAIN writes the result to bytes 94 and 95 |

## Chocobo racing

[The field variables](../../src/retail/chocobo/chocobo_retail.h) describe the incoming course,
rider and bird parameters. [`ChocoboMoveRacer`](../../src/retail/chocobo/racer.c) operates at
two different rates. A segment crossing triggers decisions about speed, stamina and lanes. Each
frame still turns and moves the bird, using the speed captured before the segment update.

Follow an AI bird running `RACE_STYLE_SPURT`. After its spurt point the style-specific branch
blends its lane towards its preferred lane. It then falls through into the follow logic.
The common spurt branch can blend the lane again before ordinary steering. In the
[race test](../../tools/scripts/test_minigames.py), 128 moves towards 192 twice, giving 136
and then 143. Steering takes four points back, so the final lane is 139. Inspecting only
the last value would hide both earlier adjustments.

A dash consumes stamina even on its last segment. A racer below six stamina gets the tired
animation and loses a quarter of its adjusted speed. The last-place speed bonus is in the
alternative branch, so it cannot cancel that penalty.

## Highway and the roller coaster

These overlays each compile a copy of the primitives, model pools, paths and scene nodes listed
in [ride.h](../../src/retail/ride.h). The table at the top identifies both source files that
include each shared implementation.

In [`HighwayRidersUpdate`](../../src/retail/highway/highway_rider.c), riders spawn, move, act
and are constrained to the road. Drawing and collision follow. Each of the three enemy slots
consumes a spawn roll even when occupied. To reproduce a given sequence of enemies, keep the
rolls for occupied slots. For road boundaries, convert the width into rider coordinates
and allow an extra margin for the boss.

In JET, [`JetObjectsSpawnScheduled`](../../src/retail/jet/jet_object.c) creates objects along
the ride. Look at `JetTrackSample`, `JetDrawCartAndProjectBeams` and `JetDrawObjectAndCheckHit`
in [jet.c](../../src/retail/jet/jet.c) together. The track position, beam projection and target
drawing all matter to what the player can hit. MAIN receives the score when the ride ends.

## Fort Condor

[Stage initialization](../../src/retail/condor/main_loop.c) reads the stage and unit set from
bank 1 and starts with the player's gil. Follow placement through `CondorRunFrame`, then
[unit decisions](../../src/retail/condor/unit_ai.c), [movement](../../src/retail/condor/unit_move.c)
and [overlap searches](../../src/retail/condor/target_search.c).

[`CondorCalcDamage`](../../src/retail/condor/combat.h) looks up a percentage by attacking
and defending class. An attack of 11 at 75% deals 8 after integer division.
[The hit code](../../src/retail/condor/combat.c) distinguishes an arrow, which hits the first
overlap even during recovery, from area damage, which visits every eligible target.
A running timer alone can prevent area damage. A projectile aimed at allies checks the hurt
flag and skips to the next unit. These paths explain why identical damage values can produce
different hit counts.

## Snowboarding

[Course movement](../../src/retail/snobo/motion.c), [physics](../../src/retail/snobo/physics.c)
and [collisions](../../src/retail/snobo/collision.c) feed the run. The two overlays share many
sources through `SNOW_SECOND_COURSE`. Check the wrapper in SNOBO2 before assuming a rule applies
to both versions.

The story course [scores the run](../../src/retail/snobo/calc_run_score.c) once at section 278,
before the first fork. Technique starts at 30 and loses one point per crash. Time starts at
30 and loses one point per complete pair of seconds over two minutes. Balloons contribute up to
40. A time of 2:01.9999 still earns 30 time points. At 2:02 the score drops to 29.
[`SnowSaveCourseLocation`](../../src/retail/snobo/run.c) looks up the landing location by course ID.

For the Gold Saucer time trial, follow [`SnowRecordGhostFrame` and `SnowUpdateGhost`](../../src/retail/snobo2/ghost.c).
The first Japanese build uses a different visibility test. [The ghost test](../../tools/scripts/test_mechanics.py)
checks what happens to playback when the ghost is hidden.

## Submarine

[`SubMain`](../../src/retail/submar/main.c) loads a mission, sets up the view, HUD and map,
and places mines. During play, follow [player controls](../../src/retail/submar/player_control.c),
[enemy behavior](../../src/retail/submar/enemies.c), [aiming](../../src/retail/submar/torpedo_aim.c),
[firing](../../src/retail/submar/torpedo_fire.c) and [torpedo movement](../../src/retail/submar/torpedo_step.c).
The story and arcade return paths both produce one for a win and zero otherwise. The
[matching notes](../submar-exceptions.md) explain the unusual register choices in the sea renderer.
