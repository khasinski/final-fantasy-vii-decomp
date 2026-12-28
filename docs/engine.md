# How Final Fantasy VII runs on PS1

[Project](../README.md) · [Build and test](build.md) · [Source tree](source-tree.md)

Follow a random battle from a field map and back. This path uses PREVIEWS and the retail games.
The [retail entry file](../src/retail/main/main.c) sets version flags and includes the
[PREVIEWS main loop](../src/PREVIEWS/main/main.c). Start there even if you are reading the US release.

## Pick a subsystem

| Question | Walkthrough |
|---|---|
| How does code reach RAM and get time on the CPU? | [Runtime, CD and overlays](engine/runtime.md) |
| What makes a map interactive? | [Field scripts, dialogue and movement](engine/field.md) |
| How can a large landscape fit in memory? | [World map, terrain and encounters](engine/world.md) |
| How does a command become damage and an animation? | [Battle, AI and effects](engine/battle.md) |
| How does a summon coordinate thirteen attacks? | [MAGIC and Knights of the Round](engine/magic.md) |
| How do I decode a script by hand? | [Dialogue and enemy AI, byte by byte](engine/scripts.md) |
| Where do stats, money and progress live? | [Party, menus and memory cards](engine/menus.md) |
| How do frames, movies and music reach the player? | [Rendering, movies and audio](engine/presentation.md) |
| How does control pass to a minigame? | [Racing, strategy, snowboarding and other minigames](engine/minigames.md) |
| Which buttons depend on a mode or a second controller? | [Hidden controls and debug flags](engine/hidden-inputs.md) |

## 1. Boot and build a party

The executable stays in RAM while the game replaces large blocks of code called **overlays**.
In `main`, follow `SysInitBase` and `SysCdromInit` to [`SysLoadKernel`](../src/PREVIEWS/main/yamada.c).
The loader reads a file table, loads window graphics and unpacks the kernel into tables of attacks,
items, equipment, materia and text. A new game calls `SysLoadInitialSavemap` for the initial party and inventory.

Open [game.h](../include/PREVIEWS/game.h) beside the code. Four pieces of state explain most transitions.

| State | What to watch |
|---|---|
| `g_GameState` and `g_PrevGameState` | Which handler MAIN will call and which mode just returned |
| `Savemap`, a `SaveWork` | Party records, inventory, gil, clocks and the memory banks used by scripts |
| `g_FieldState` | Map position, the pending event command and its parameter |
| `g_BattleParams` | Scene and flags passed into battle, then outcome flags read by the caller |

## 2. Walk until a battle starts

[`HandleField`](../src/PREVIEWS/main/main.c) loads FIELD, copies party information into a script bank
and calls [`FIELD_Main`](../src/common/field/field_main.c). The map has a background, a walkmesh,
actors and scripts. [`FieldMainLoop`](../src/common/field/field_loop.c) polls input, advances scripts
and checks for a change of mode before updating movement.

When [`FieldEntityMove`](../src/common/field/field_entity.c) reports success and the player is staying on
the map, the movement code calls [`FieldBattleCheck`](../src/common/field/field_battle.c).
Every eighth call, FIELD counts a step. If encounters are enabled, speed and the map's encounter
rate increase a danger counter. Separate rolls determine pre-emption and whether a battle starts.

Watch `g_FieldState.eventCmdParam`. FIELD writes the selected formation there and sets
`eventCmd` to `EVTCMD_ENTERING_BATTLE`. When the loop handles the command, it saves the player's
position, sets `g_GameState` to `GAMESTATE_BATTLE` and returns. FIELD can now be overwritten.

## 3. Replace the map with the fight

Back in MAIN, `RunBattle` copies the formation into `g_BattleParams.sceneId` and combines the mode
flags. [`SysRunBattleModules`](../src/PREVIEWS/main/yamada.c) starts the swirl, unpacks BATTLE into
the address previously occupied by FIELD and calls [`BATTLE_Main`](../src/common/battle/battle.c).

BATTLE loads a smaller overlay, BATINI. Its [`BattleInitMain`](../src/PREVIEWS/overlays/batini/batini.c)
derives stats from equipment and materia. The combat loop executes queued actions, advances frames,
processes timers and applies status changes. When the fight ends, reactions can still run. A linked
scene can start another round of setup before the player sees any rewards.

## 4. Pay rewards and return

When the last scene ends, BATTLE loads BATRES into the space used by BATINI.
[`BattleResultsMain`](../src/PREVIEWS/overlays/batres/batres.c) runs end-of-battle scripts, handles
the outcome and starts reading the next module. The results screen can run while that read is in progress.
BATTLE then restores the party IDs it saved on entry.

MAIN checks for escape or defeat. On a normal field victory, `HandleField` waits for the pending read
and unpacks FIELD from `NEXT_MODULE_PACKED_ADDR`. The previous mode tells FIELD to take its return
path. A battle entered from WORLD normally returns to WORLD instead.

## 5. Check a surprising result

If the first formation repeats the previous encounter, FIELD rerolls once. When the reroll falls through
to formation six, `g_FieldState.eventCmdParam` changes but `g_PrevEncounterId` retains the old value.
Read the two loops at the end of `FieldBattleCheck`, then compare them with
[the regression test](../tools/scripts/test_systems.py). With PREVIEWS built, run this from the repository root.

```sh
.venv/bin/python tools/scripts/test_systems.py Field.test_sixth_on_reroll_leaves_previous_formation_stale -v
```

The test supplies a repeat and then a high roll. It checks both the scene the player will fight and
the value that will influence the following encounter. This distinction matters when reconstructing
the original behavior.

## Where SAMPLER differs

[The earlier demo](../src/SAMPLER/main/main.c) alternates FIELD and BATTLE directly in its main loop.
Its `RunBattle` passes the scene through `g_BattleSceneId`. Read its
[own damage routines](../src/SAMPLER/overlays/battle/battle_damage.c) before applying a retail rule to it.
The [version and source notes](source-tree.md) explain how to find shared files and conditional code.
