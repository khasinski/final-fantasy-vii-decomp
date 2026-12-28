# MAGIC · how Knights of the Round runs

[Engine walkthrough](../engine.md) · [Battle actions](battle.md) · [Shared effect code](../matching.md#shared-battle-effects)

How can the game show thirteen attackers with just two knight models in RAM? Follow the second
knight from the CD request to the moment his sword lands. The frame numbers below count unpaused
updates of the retail effect, starting at zero. The initial party fade happens before that clock starts.

## Hand the scene to MAGIC

In [battle_anim.c](../../src/common/battle/battle_anim.c), find the two `CMD_SUMMON` branches.
`BattleLoadActionEffect` uses the actor's effect ID to find the overlay on disc.
`BattleDispatchModelRunMagic` starts a callback, [`BattleSummonTick`](../../src/common/battle/battle_model.c),
which fades the party out. Look at `SUMMON_KNIGHTS`. After calling `MAGIC_Knights` with the target
mask and caster slot, the callback marks itself finished and returns. Other summons can continue
through `BattleLoadEffectModel` here. Knights handles its own models.

The [overlay entry point](../../src/retail/magic/dispatch.c) calls `MagicStart` near the bottom of
[knights_sequence.c](../../src/retail/magic/knights_sequence.c). It builds two masks. `g_MagicTargets`
holds the actual targets. `g_MagicFallingUnits` also includes enemies with the same X and Z as a
target, even at different heights. Seeing a model fall into the portal tells you which animation
it received. Check the first mask to find out whether the attack selected it.

## Follow two buffers and two clocks

The [event file IDs](../../include/PREVIEWS/magic/event_files.h) use the order of
[`g_BattleEventFiles`](../../src/retail/battle/battle_scene_files.inc).
`KNIGHT1.LZS` supplies the scene textures. The thirteen attackers occupy `KNIGHT2.LZS`
through `KNIGHT14.LZS`, so the second knight actually arrives in `KNIGHT3.LZS`.
The last archive, `KNIGHT15.LZS`, supplies textures again.

The [Kujata data](../../src/retail/magic_kujata/kujata_data.c) illustrates why the distinction
between a development path and a disc file matters. The unused string ends in `kujata2.tim`.
The [load request](../../src/retail/magic/kujata_main.c) selects `KUJATA1.LZS`.
The [disc test](../../tools/scripts/test_retail_findings.py) reconstructs the table from
sector positions and file lengths and compares it with the unpacked battle overlay.

`MagicUpdateKnights` schedules the scene. Each knight also has a local frame counter.
The [callback loop](../../src/common/battle/battle_callback.c) visits 100 slots in ascending order.
A running callback registers children in later free slots, so a new knight can process local frame
zero during the same pass.

| Scene frame | What happens |
|---|---|
| 15 | The portal opens, actors fall and three sounds start. |
| 55, 83, 84 | Request the scene textures in buffer A, wait and upload them to VRAM, then hide the battlefield. |
| 86, 115 | Reuse A for knight 1. Start his animation at 115. |
| 121, 165 | Request knight 2 in B while knight 1 is moving. Knight 1 strikes at 165. |
| 169 | Start knight 2 in B. His local frame is zero. Register sounds with a delay of 20 updates. |
| 202 | Read knight 3 into A while knight 2 is still using B. |
| 219 | Knight 2 reaches local frame 50. Spawn the impact, register the slash effects and queue the hits. |
| 228 | Knight 3 starts in A. Knight 2 is still finishing his exit. |

[`MagicStartKnight`](../../src/retail/magic/knights_start.c) waits for the read and takes pointers
into the file for the skeleton and animation. The buffer must stay valid while the knight runs.
`g_MagicKnightSlot` alternates between A and B. `g_MagicKnightCount` advances through all thirteen
sets of view and sword-bone data.

Open [the second knight's update](../../src/retail/magic/knights_02.c) to check the timing.
The test for frame 50 sits inside the pause guard. Drawing can continue while the skeleton and
local frame stay still. The sequence also updates its view and switches tunnel draw buffers while paused.

## Follow the camera separately

[`MagicSpawnCamera`](../../src/retail/magic/camera_knights.c) writes directly to slot 99.
Read [`g_MagicKnightsCamera`](../../src/retail/magic_knights/knights_attack_data.c) alongside
[the Knights configuration](../../src/retail/magic/script_knights.c) and
[the interpreter](../../src/retail/magic/script.c). The opening commands position the eye and
target separately and hold both for 50 frames. `CAM_ARC` assigns opcodes 6 and 7 to arcs and
moves attachment to 8. The [anchor lookup](../../src/retail/magic/anchor_knights.c) can follow
a bone on the active knight. Actor zero there refers to a knight model slot.

## Match a damage number to its hit

[`MagicQueueKnightDamage`](../../src/retail/magic/knights_damage.c) consumes one strictly
increasing run from `g_BattleTargetSlots` per call. Try the input from
[`test_knight_damage`](../../tools/scripts/test_mechanics.py), with `FF` as the end marker.

| Call | Slots consumed | Hit indices sent to BATTLE | Cursor afterwards |
|---|---|---|---|
| While paused | None | None | 0 |
| First | 3, 5 | 0, 1 | 2 |
| Second | 5, 7 | 2, 3 | 4 |
| Third | 3 | 4 | 5 |
| At the end marker | None | None | 5 |

The repeated 5 starts a new hit. The drop from 7 to 3 does the same. Slot 5 receives two
events with different indices. In [battle_scene.c](../../src/common/battle/battle_scene.c),
`BATTLE_EVENT_TARGET_SEQUENCE` passes both numbers to `BattleSpawnIndexedImpact`. The actor
identifies the model. The hit index selects damage, flags and sound from `g_BattleTargetEffects`.
This is where to look if the sword lands on the right enemy but shows the wrong number.

At sequence frame 1130, `MagicUpdateKnights` clears the stage hide flags and releases its slot.
It registers `BattleFadeInAfterSummon` separately so the fade can continue after the sequence ends.
