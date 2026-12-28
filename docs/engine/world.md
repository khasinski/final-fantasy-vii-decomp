# WORLD · travelling between maps

[Engine walkthrough](../engine.md) · [FIELD](field.md) · [Runtime](runtime.md)

In a retail build, follow a party leaving a town, crossing a forest and entering a battle.
[`HandleWorld`](../../src/PREVIEWS/main/main.c) is the caller. [`WORLD_Main`](../../src/retail/world/world_main.c)
owns the trip. Its arguments include places to return an entrance code or battle selection to MAIN.

## Keep the ground near the player

WORLD works at three scales. **Blocks** are units of disc loading. **Chunks** are smaller pieces
requested for the current view. **Triangles** describe the surface under an actor.

1. [`WorldLoadFirstBlocks`](../../src/retail/world/world_blocks.c) uses the player's X and Z
   coordinates to pick four nearby blocks. The selected map and story progress affect what gets loaded.
2. [`WorldQueueBlocksAroundPos`](../../src/retail/world/world_block_load.c) manages requests as the
   player moves. The loader has nine block slots. Compare `WorldLoadClosestMapFileBlock` with
   `WorldMapLoadFinishedCallback` to distinguish choosing a request from finishing its read.
3. [`WorldFindVisibleChunks` and `WorldRequestVisibleChunks`](../../src/retail/world/world_chunks.c)
   describe which pieces the view needs. The same file handles coordinates wrapping across the map boundary.
4. [`WorldFindTriangle`](../../src/retail/world/world_terrain.c) operates in chunk coordinates.
   It looks for the ground under a point and checks `WorldIsTerrainPassableByModel`. A party on
   foot and a vehicle can get different answers at the same position.

For a player who crosses a boundary and suddenly stops, check the selected map, the loaded block,
the triangle and the model in that order. [Actor collision](../../src/retail/world/world_collision.c)
adds another constraint even on passable terrain.

## Actors also run programs

[`WorldScriptRunAll`](../../src/retail/world/world_script_run.c) gives actors time to run.
`WorldScriptRunOne` advances a script cursor through 16-bit words. Its four opcode ranges are
a useful guide to an unfamiliar script.

| Range | Read this code | What to watch |
|---|---|---|
| `0x000–0x0FF` | [Value operations](../../src/retail/world/world_script_values.c) | Arithmetic and comparisons consume stack operands |
| `0x100–0x1FF` | `WorldScriptOpcode100Handle` | Clear the stack or push a typed operand from the following word |
| `0x200–0x2FF` | `WorldScriptOpcode200Handle` | Jumps and calls change the cursor or stop this pass |
| `0x300` and up | [World commands](../../src/retail/world/world_script.c) | Commands act on the map and its actors |

The interpreter runs until a handler asks it to stop. After the pass, a collision can start another
actor's touch script. Holding Circle selects `FUNCTION_TOUCHED_OK` instead of `FUNCTION_TOUCHED`.
FIELD uses a different interpreter with byte opcodes and a per-entity budget.

## Turn movement into an encounter

[`WorldUpdateEncounter`](../../src/retail/world/world_encounters.c) compares the current and previous
X and Z coordinates. A change in height alone does not count. The check also depends on the map,
input, walkmesh kind and the current model. A buggy can trigger ordinary encounters.

Starting at zero, Cat's Bell ticks on the ninth and seventeenth eligible movement frames.
The battle check happens on frame 17 because the code tests the counter before incrementing it.
Entering the map starts the counter at −140. `WorldEncounterDelay` sets it to −30 without clearing danger.

`WorldSelectBattle` chooses a list from region and terrain. Follow the random draws in order.

- A danger roll gates the encounter. An increased encounter modifier above 16 is doubled.
- The Yuffie roll consumes a random byte even outside forests. The terrain, story flag and Cloud's
  level decide whether the special scene is available and which scene to use.
- On eligible tracks, a chocobo roll can choose a scene and a rating. The pre-emptive roll still runs.
- Otherwise there may be a special formation. Ordinary formations get one reroll on a repeat.
  The cumulative thresholds include the low scene-ID bits of the packed table entries.

## Return to MAIN

On a successful battle roll, WORLD puts the player back at the previous position and calls
`WorldStartBattle`. With battles unlocked this disables input and selects the battle exit.
For a town entrance, `WorldEnterField` instead records a field entrance code.
Compare the two branches in [world_main.c](../../src/retail/world/world_main.c).

The ordinary post-battle destination is WORLD. A successful Yuffie encounter takes a different
branch in MAIN and hands control to FIELD. See the [transition cases](../battle-rules.md#world-and-field)
and the [Yuffie test](../../tools/scripts/test_mechanics.py) for reproducible examples.
