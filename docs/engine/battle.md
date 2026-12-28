# BATTLE · from a menu choice to an impact

[Engine walkthrough](../engine.md) · [Decode a targeting script](scripts.md) · [Battle rules by version](../battle-rules.md) · [Data layouts](../layouts.md)

Try following a spell that costs seven MP. There are several moments when the game can say
whether the spell is allowed. Its menu slot, scheduled order, active calculation and on-screen effect
are separate records. A good place to keep open is the [battle work header](../../include/PREVIEWS/battle/battle_private.h).

## 1. Prepare the actors

[`BATTLE_Main`](../../src/common/battle/battle.c) saves the party IDs and copies the incoming mode flags
before clearing the result field. For the first scene it calls `BattleInitMain` in BATINI.
[The setup code](../../src/PREVIEWS/overlays/batini/batini.c) applies equipment and materia,
initializes queues and sets up the encounter. A chained scene uses `BattleInitSetup`.

Keep three identities separate. A character ID indexes the saved roster. A party slot identifies
one of the three active positions. A combatant slot identifies a battle actor and can also refer
to an enemy. A target mask holds one bit per slot. Moving a character in the party changes the
slot without changing whose equipment is saved.

## 2. Accept an order

The [battle menu](../../src/common/battle/battle_menu.c) works with the active character's enabled commands.
[`BattleSetEnabledMagicIndex`](../../src/common/battle/battle_queue.c) searches the sorted list by spell ID.
The same spell can appear in a different menu position. Its list entry carries the cost and remaining uses.

Use these names to tell three queues apart.

| Structure | Producer and consumer | Lifetime |
|---|---|---|
| `g_BattlePendingActions` | `BattleQueuePendingAction` and `BattleFrameUpdate` | New requests waiting to be scheduled |
| `g_BattleWork.actionQueue` | `BattleScheduleAction` and `BattleExecuteQueuedActions` | Orders awaiting their turn within a priority |
| `g_BattleActionQueue` | `BattleActionQueueAdd` and the presentation code | Actions, animations and messages the player will see |

The [scheduler](../../src/common/battle/battle_turn.c) advances a 16-entry ring with one slot
reserved to distinguish full from empty. It assigns orders to a 64-entry table. Immediate commands
can bypass the ring. The [dispatcher](../../src/common/battle/battle.c) searches by priority and
order number. A lower array index does not guarantee an earlier turn.

## 3. Run scripts and calculate the result

[`BattleActionRunScript`](../../src/common/battle/battle_commands.inc) calls
[`BattleRunUnitScript`](../../src/common/battle/battle_turn.c) for selected units.
Follow the [AI interpreter](../../src/common/battle/battle_ai.inc) with `g_CurrentAction` in view.
Unit scripts can make choices and react to events. The current action holds the actor, command,
targets, power and flags while the game resolves the command.
`SysLoadKernel` points this record at the PS1 scratchpad.

For a damage discrepancy, follow [the applicable formula](../../src/common/battle/battle_formulas.inc),
such as `BattleSetDamageAsMagical`, then check affinity handling and
[`BattleApplyDamageAndChargeLimitGauge`](../../src/common/battle/battle_impact.inc).
A missed hit, absorbed element and lethal hit can share an animation but change the target in different ways.

**Why the seven-MP spell can fail.** A character can afford it at selection time and have only six MP
when the dispatcher reaches the order. The multi-target use can already be spent at that point.
The [turn tests](../../tools/scripts/test_turns.py) reproduce the failure. The
[spell example](../battle-rules.md#from-a-menu-slot-to-a-spell) identifies which counters change.

## 4. Show the impact while time advances

There are two paths through a battle frame. The main loop processes orders, timers, status changes
and `EVENT_QUEUE_MAIN`. Separately, the vertical blank callback calls
[`BattleMenuVsyncUpdate`](../../src/common/battle/battle_sys.c). When the game permits it,
`BattleVSyncUpdate` advances combat time. `BattleProcessTimers` consumes pending timer work on
the main side. Look at both paths for bugs involving pause, a full ATB bar or a stale menu.

[Animation code](../../src/common/battle/battle_anim.c) can call `BattleCommitImpactHpMp` when
an impact reaches the screen. That function updates the party's previous HP and MP for display.
For a late damage number, compare the combatant's current HP, the queued impact and the display value
before changing a damage formula.

For a summon, start at `BattleDispatchModelRunMagic` and `BattleLoadActionEffect`. Follow the
[effect map](../../configs/retail/effects.txt) to the shared MAGIC sources, then follow [Knights of the Round from disc to impact](magic.md).
Several overlays reuse the same code at different addresses. Their
[camera scripts](../matching.md#shared-battle-effects) can assign different meanings to a command number.

## 5. Finish the fight

When a side runs out of eligible actors, BATTLE can still execute reactions. Once the scene chain ends,
[`BattleResultsMain`](../../src/PREVIEWS/overlays/batres/batres.c) runs battle-end scripts and handles
rewards or an escape or defeat. [The level-up example](../layouts.md#following-a-level-up) follows
experience into the character records. MAIN decides which map should resume.

## Compare the earlier demo

[SAMPLER](../../src/SAMPLER/overlays/battle/battle_damage.c) has its own hit and damage code.
A guaranteed physical hit skips the accuracy and critical rolls. A guaranteed magical hit consumes
its accuracy roll. Critical physical damage triples. The [SAMPLER tests](../../tools/scripts/test_sampler_damage.py)
check the random table position as well as the final damage, since consuming one extra roll can change
every subsequent attack.
