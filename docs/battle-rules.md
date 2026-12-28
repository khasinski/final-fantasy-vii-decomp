# Battle rules and original bugs

[The regression tests](../tools/scripts/test_battle_rules.py) run the linked R3000 instructions in fresh RAM.
They use synthetic party, kernel, queue and walkmesh records. The interpreter observes loads and stores
without replacing game routines. A forced boundary case proves what the routine does given that state.
It does not establish that an unmodified save or an ordinary encounter can produce the state.

Run from the root after `make verify-all` and the retail links described in the
[build instructions](build.md#gameplay-tests).

```sh
make check-layouts
.venv/bin/python tools/scripts/test_battle_rules.py -v
.venv/bin/python tools/scripts/test_equipment.py -v
.venv/bin/python tools/scripts/test_turns.py -v
```

Check for skipped profiles if a build is missing. The common tests cover PREVIEWS, JP, USA, JP_INT, PAL,
PAL_DE, PAL_FR, PAL_ES and PAL_ES_REV1. WORLD and BATINI inventory validation use the eight retail builds.
SAMPLER has a separate battle engine. Its [damage tests](../tools/scripts/test_sampler_damage.py) and [results tests](../tools/scripts/test_mechanics.py) run separately.

## From the save record to the party

[The equipment tests](../tools/scripts/test_equipment.py) put character 3 in party slot 1.
[Equipment setup](../src/PREVIEWS/main/menu.c) reads the save record by character ID and builds
the live stats by slot. Strength starts at 31, gains 2 from the save bonus and 4 from the weapon.
[Materia setup](../src/PREVIEWS/main/materia.c) adds half of 37 rounded down, then subtracts 2,
giving 53 Strength and 70 Attack with a 17-power weapon. The Curse Ring test reaches the equipment
cap of 255 before the same two-point penalty. Armor with 29 magic defense contributes nothing
to Magic Defense. Spirit 12 plus one point from materia gives 13.

- The detail panel shows six point adjustments followed by HP and MP percentages. The live
  percentage array has two more slots for Attack and Defense before HP and MP.
- At one star, MP Turbo adds one tenth of the base cost rounded down **plus one**, even for an
  exact multiple of ten. Costs 0, 10, 19 and 250 become 1, 12, 21 and 255.
- With a mastered Pre-Emptive bonus of 50 on the first character, the party rate is 66.
  Rebuilding that character last sets the high bit (`0xC2`). Rebuilding the other character
  last clears it (`0x42`). The numeric bonus survives both orders.
- Enemy Away canceling the base encounter rate of 16 exactly gives zero. A reduction of 17 gives 2.

## W-Item and returned inventory

The tests drive the [item and target menus](../src/common/battle/battle_menu.c) using button flags.
Only the sound dispatch is stubbed in the test image. Confirming the first target removes one item.
The [action queue](../src/common/battle/battle_turn.c) receives both choices on the second confirmation.

- In USA, JP_INT and all PAL builds, canceling the second target refunds the first slot and leaves
  the menu on the second pick. Start with one item and confirm its target. The stack is now empty.
  Select another item and cancel at the target cursor to restore the first item. Repeat that
  selection and cancellation to get a second copy, up to a stack limit of 99. If a different item
  filled the empty slot, its count grows instead. PREVIEWS and JP leave the slot empty in this test.
- Queuing two copies, using one and interrupting the actor returns one copy through the incoming
  item list. With only one free action slot, both picks leave the inventory but only the first
  gets a reservation. Interrupting before either use then returns only the first item.
- Returning 16 items before processing wraps the write index back to the read index. The consumer
  sees an empty list. A seventeenth return overwrites the first entry and reaches the inventory.

## From a menu slot to a spell

[The turn tests](../tools/scripts/test_turns.py) follow three different indices. A summon with ID 3
in the second slot of the summon list has relative ID 3, menu index `SUMMON_START + 1` and kernel
index `SUMMON_START + 3`. [The slot lookup](../src/common/battle/battle_queue.c) takes the first
matching ID in that list. A missing slot leaves the spell with the kernel cost.

- [The menu](../src/common/battle/battle_turn.c) checks the last MP update and caches its decision.
  At 6 MP a 7 MP spell is disabled. Raising the displayed value to 7 leaves the spell disabled
  until the list is marked for refresh. Frog permits Toad. Silence blocks it.
- The same byte counts All uses on ordinary magic and casts on summons. With zero uses, a spell
  loses the All toggle, a summon is disabled and an Enemy Skill remains available. Quadra Magic
  takes precedence when loading the action. It spends its own charge and preserves the other
  counter. A value of 255 stays at 255 for summon uses and falls to 254 for Quadra.
- A spent Quadra charge posts a request to refresh both magic and summons. The main event queue
  forwards the request to VSync. Processing that second queue sets the two bits in `menuListFlags`.
- A 7 MP spell can pass the menu check and fail with 6 MP at execution. The multi-target cast
  has already spent its All use. The actor keeps 6 MP and the game queues message `0x5B`.
  With two W-Summon orders and one summon use, the first can fail for insufficient MP and
  the second reports an exhausted summon (`0x79`) before checking MP.

## Scheduling and pre-action AI

The [pending ring](../src/common/battle/battle_turn.c) has 16 entries and holds 15 orders.
The frame update moves them into a 64-entry table. Defend takes effect at this point. A full table
drops the order while the ring advances. Immediate orders bypass the ring and use the same table.

- Each priority has its own pair of byte counters. After order 255, order 0 in slot 1 executes
  before order 1 in the newly free slot 0. Cancellation marks the actor as −1. The order and
  its occupied slot survive until the [dispatcher](../src/common/battle/battle.c) reaches them.
- An actor with zero ATB increment can hold one delayed Limit or ordinary command. A second such
  order overwrites the first. Sleep prevents restoration. Confuse permits the order back into
  the table with a new number while suppressing the separate turn check.
- A synthetic before-action script copies the two bytes at bit address `0x2000` to an enemy's
  local memory. During Defend with test index 12, PREVIEWS and JP still see the previous Attack
  with index 7. USA, JP_INT and all PAL builds see Defend and 12. All versions record Defend
  by the end of dispatch, so reading the history only after the turn would miss the difference.
- When a deferred party turn runs a main AI script, the dispatcher starts again at reaction
  priority. The action produced by the script runs before the next ordinary order. Each script
  command captures its own target mask, even if the script changes the mask again before returning.

## From materia to the action queue

[MAIN](../src/PREVIEWS/main/materia.c) prepares eight three-byte records per party member.
The first byte selects a group of three, then magic, command or ordinary attack within that group.
The second is the spell, summon or command ID. The third is a percentage except for Final Attack,
which stores charges. The paired magic materia supplies its highest learned spell, skipping empty spell IDs.
The support materia supplies the chance or charge count from its own star level.

[BattleAddAutoBattleActionByChance](../src/common/battle/battle_turn.c) scans the records in slot order.
With an enemy-targeting spell and attacker mask `0x12`, the tests observe the following.

- Magic Counter keeps `0x12`. Sneak Attack sets the mask to zero and marks the turn for target selection.
  Both use counter priority. Sleep blocks both.
- Final Attack keeps only party bits, giving `0x02`, and uses reaction priority even during Sleep.
  It spends a charge before rolling or looking for queue space. A full 64-entry schedule loses a charge.
- Mime skips a previous Mime and can still copy the second history slot. It carries the two materia contexts
  separately. In PREVIEWS and JP, a counter that calls Mime queues both copies at priority 4. In later
  releases the copies keep counter priority 1. [The dispatcher](../src/common/battle/battle.c) decrements a
  global count starting with Mime itself. With two synthetic Defend copies the turn counts after each
  dispatch are 1, 1, 1 in PREVIEWS and JP, and 0, 0, 1 later. An intervening dispatch can consume a step.

## Damage and statuses

The [version flags](../src/common/battle/battle_version.h) describe the differences at each decision.
“Later” below means USA, JP_INT and every PAL profile.

- JP alone retries Quadra Magic from the full sequence mask. With two possible targets, the four
  passes start with masks 3, 3, 3, 3. In the other versions the last three start with the one bit picked
  on the first pass. JP also attempts to steal with nine hits remaining. The other versions start at eight.
  The steal test counts the message queued for an empty target, independently of any item rolls.
- For an enemy under Frog, PREVIEWS and JP replace the self-effect animation with the casting animation
  for a magic command. Later versions keep animation 0x34.
- Morph sets power to 2. At full HP, HP Shout replaces it with 49 in PREVIEWS and JP and 7 later.
  At 128 kills, Death Penalty gives 11 and 10 respectively. Missing Score caps each weapon orb at
  the last defined AP threshold, adds the results and discards the remainder under 10,000 before scaling.
  Armor contributes to Aire Tam Storm in later versions, at 1,111 damage per equipped orb.
- Escape damage uses the two-byte escape count times level in PREVIEWS and JP. Later versions use the count.
  At level 5 and 258 escapes the two results are 1,290 and 258.
- Deathblow divides the weapon hit percentage by three and clears the flag that prevents a forced critical.
  Sadness reduces 9 to 7. A normal split reduces 9 to 6. Quadra Magic replaces the split with a shift
  giving 4. Barrier halves before the power bonus, so 9 with a 100% bonus gives 8. Half affinity rounds
  damage up to 5 but rounds a status-only hit percentage down to 4.
- Cover moves the original target to the source field for the animation. A sleeping ally cannot cover.
  Reflect with one charge bounces two successive hits, removing the status on the second. The third lands.
  Haste replaces Slow and vice versa. Sadness and Fury cancel. Absorbing Death restores HP and MP to maximum.
  Absorbing a revival inflicts Death.
- A regular Item bypasses Shield, Resist and Death Force in the affinity check. W-Item takes the normal
  action path. With Shield and Resist, a synthetic Fire and Sleep action gives flags 0 for Item,
  `0x60` for W-Item at zero power and `0x40` for W-Item at nonzero power.

## Unexpected accesses and results

- **Poison and Wind.** In [the scratchpad](../include/PREVIEWS/battle/battle_private.h), offset `0x6C`
  is both `BattleCurrentAction.attackFlags` and `BattleScriptVm.operandValues[1][6]`. The VM copies
  a scalar to every slot of the operand row. AI script `60 01 60 10 96 73` asks about Poison for unit 0.
  With only Poison status protection the returned mask is zero. Change the element byte to `90`
  and the mask becomes one. Wind alone gives zero. Bit `0x80` doubles as the affinity enable bit,
  so status protection contributes to Poison element immunity only in the combined query.
- **Materia.** An empty slot has ID 255. The support-pair check reads the type at that index before rejecting
  the pair. The AP path reads all four thresholds there before rejecting the slot. The table has 100 entries.
  Separately, a five-star info panel reads the halfword after its four thresholds before returning zero AP
  to the next star. These are observed reads. The tests do not infer a visible failure from them.
- **MP Turbo.** With spell flags `0x25` and two more stars, PREVIEWS and JP store `0x60`, losing the
  other support flags. Later versions store `0x65`.
- **Combined drain.** With both drain bits set, an amount of 90, 150 HP and 7 MP, the HP calculation
  reuses the MP-capped amount. Pending MP and HP are both −7. On a healing hit the two sign reversals
  give +7 MP and −7 HP. These are pending deltas, before settlement.
- **Animation queues.** At capacity, [both allocators](../src/common/battle/battle_queue.c) write byte
  three of the first entry past the array, report error `0x28` and return that out-of-range pointer.
  The action queue has 64 entries and writes zero. The target queue has 128 and writes 255.
  These arrays are separate from the action schedule used by Final Attack.
- **JP inventory.** With item 7 and count zero, [BATINI](../src/PREVIEWS/overlays/batini/batini.c)
  clears the inventory slot, signals `0x27` and leaves the zero-initialized battle item intact.
  Other releases keep ID 7. The subsequent [BATRES inventory loop](../src/PREVIEWS/overlays/batres/batres.c)
  would encode the untouched record as zero Potions. The runtime test stops at BATINI.

## WORLD and FIELD

[WORLD](../src/retail/world/world_savemap.c) writes entrance `0x2100` as field 573, position (20, −325),
triangle 257 and direction 136. [FIELD](../src/common/field/field_entity.c) reads that state after the
overlay swap. A flat synthetic triangle at height 23 yields (20, −325, 23) multiplied by 4,096.
The second entrance to field 343, code `0x0301`, has an empty record in JP. In the later releases
it gives (1263, 1465), triangle 79 and direction 204. A zero code wraps to index 510 and reads beyond
[the table](../src/retail/world/world_entrances.c), even on exits where MAIN will ignore the field.

[Saving the Highwind](../src/retail/world/world_script_run.c) uses the previous position. X keeps 19 bits,
Z keeps 18 and height is signed 14-bit. Direction drops its low four bits. Restoring sets both positions
and all three facing angles. The [layout tests](../tools/scripts/test_layouts.py) verify the 12-byte
entrance and the last 76 bytes of bank 4 against the MIPS ABI in each release.
