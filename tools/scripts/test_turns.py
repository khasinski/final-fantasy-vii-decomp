"""From the command window to the PS1 battle scheduler and spell handlers.

Run after make verify-all and retail_link.py. SAMPLER has its own battle engine.
"""

import struct
import unittest
from types import SimpleNamespace
from typing import NamedTuple

from check_layouts import measure
from retail import BOOT
from test_mechanics import LinkedGame, offsets


class Order(NamedTuple):
    priority: int
    order: int
    actor: int
    command: int
    index: int
    targets: int


class Turns(LinkedGame):
    version = "PREVIEWS"
    scratch = 0x1F800000

    @classmethod
    def setUpClass(cls):
        version = cls.version
        cls.load_game("battle")
        cls.sym = cls.main | cls.entry["battle"]
        names = """
            CMD_MAGIC CMD_W_MAGIC CMD_SUMMON CMD_W_SUMMON CMD_ENEMY_SKILL CMD_ENEMY_ATTACK
            CMD_ATTACK CMD_DEFEND CMD_LIMIT CMD_ITEM CMD_W_ITEM CMD_STEAL CMD_FLAG_MIMED
            MAGIC_START SUMMON_START ENEMY_SKILL_START NUM_MAGICS_ALL NUM_BATTLE_COMMANDS
            MENU_LIST_COMMAND MENU_LIST_MAGIC MENU_LIST_SUMMON MENU_LIST_ENEMY_SKILL
            MENU_LIST_DIRTY_ALL MENU_LIST_DIRTY_COMMAND MENU_LIST_DIRTY_MAGIC MENU_LIST_DIRTY_SUMMON
            MENU_LIST_DIRTY_ENEMY_SKILL MENU_LIST_DISABLED_MAGIC MENU_LIST_DISABLED_SUMMON
            MENU_OPTION_DISABLED MENU_OPTION_MULTI_TARGET TARGET_TOGGLE_MULTIPLE TARGET_MULTIPLE_DEFAULT
            START_FX_NO_ITEM_COMMAND CURSOR_ACTION_TARGET_IN_REACH BATTLE_MODE_LIMIT_ONLY
            STATUS_SILENCE STATUS_FROG STATUS_DEATH STATUS_SLEEP STATUS_CONFUSE
            UNIT_SKIP_ACTION_CHECKS UNIT_DEFENDING ATTACK_ID_TOAD ANIM_SELF_EFFECT
            ACTION_MIMED ACTION_MULTI_TARGET ACTION_ALL_USED_UP BATTLE_TEXT_SUMMON_DEPLETED
            PRIORITY_REACTION PRIORITY_COUNTER PRIORITY_FOLLOW_UP PRIORITY_LIMIT PRIORITY_COMMAND
            AI_SCRIPT_MAIN AI_SCRIPT_BEFORE_ACTION UNIT_AI_CONTROLLED PRIORITY_AI START_ENEMY
            NUM_PRIORITIES EVENT_QUEUE_MAIN EVENT_QUEUE_VSYNC BATTLE_TEXT_NOT_ENOUGH_MP QUEUE_ENTRY_MESSAGE
        """.split()
        cls.k = SimpleNamespace(**dict(zip(names, measure("PREVIEWS", version, names))))
        cls.work = offsets(version, "BattleWork", "turn actionQueue currentAction nextOrderToAssign nextOrderToExecute "
                           "delayedActions turnReadyUnitMask formationAI aiScriptBuffer")
        cls.state = offsets(version, "BattleState", "combatant setupFlags lastActionCmdIndex")
        cls.turn = offsets(version, "BattleTurnWork", "menuListFlags prevMP atbIncrement turnCount")
        cls.unit = offsets(version, "BattleUnit", "stateFlags status curMP actorId attackMask")
        cls.active = offsets(version, "ActiveCharacterData", "enabledMagic commandMenu")
        cls.magic = offsets(version, "MagicRecord", "allAttacksLeft menuOptionFlags targetFlags")
        cls.command = offsets(version, "ActiveCharCommandMenu", "initialCursorAction menuOptionFlags allCount")
        cls.attack = offsets(version, "AttackData", "targetFlags mpCost")
        cls.action = offsets(version, "BattleCurrentAction", "actorSlot actionFlags queuedCmdIndex cmdIndex "
                             "relativeActionIndex absoluteActionIndex enabledMagicIndex mpCost attackerStatus "
                             "animId materiaEffects quadraHitsLeft failReasonTextId")
        cls.spell_size, cls.command_size, cls.entry_size, cls.attack_size = measure("PREVIEWS", version, [
            "sizeof(MagicRecord)", "sizeof(ActiveCharCommandMenu)", "sizeof(BattleActionEntry)", "sizeof(AttackData)",
        ])
        cls.actor_status, cls.limit_ready, cls.enemy_local, cls.enemy_mp = measure("PREVIEWS", version, [
            "__builtin_offsetof(BattleData, actors[0].status)",
            "__builtin_offsetof(BattleData, limitReadyMask)",
            "__builtin_offsetof(BattleState, scriptUnitVars[START_ENEMY])",
            "__builtin_offsetof(BattleState, combatant[START_ENEMY].curMP)",
        ])

    def setUp(self):
        super().setUp()
        m, s, k = self.mem, self.sym, self.k
        self.base = s["g_BattleWork"]
        self.first = s["g_BattleState"] + self.state.combatant
        self.turn0 = self.base + self.work.turn
        self.flags = self.turn0 + self.turn.menuListFlags
        self.current = self.base + self.work.currentAction
        self.queue = self.base + self.work.actionQueue
        self.spells = s["g_ActiveCharacters"] + self.active.enabledMagic
        self.commands = s["g_ActiveCharacters"] + self.active.commandMenu
        m.write_bytes(self.spells, bytes([0xFF]) * (self.spell_size * k.NUM_MAGICS_ALL))
        m.write_bytes(self.commands, bytes([0xFF]) * (self.command_size * k.NUM_BATTLE_COMMANDS))
        m.write_bytes(self.queue, bytes([0xFF]) * (64 * self.entry_size))
        m.write32(s["g_CurrentAction"], self.scratch)
        m.write32(s["g_EngineErrorCode"], -1)
        m.write8(self.current, k.PRIORITY_COMMAND)
        self.call(s["BattleEventQueueInit"])
        self.call(s["BattleResetReservedItems"])

    def set_action(self, **fields):
        for field, value in fields.items():
            self.mem.write32(self.scratch + getattr(self.action, field), value)

    def get_action(self, field):
        return self.mem.read32(self.scratch + getattr(self.action, field))

    def spell(self, base, spell_id, *, slot=0, cost=7, uses=0, level=0, quadra=0, targets=0, effects=0):
        # The menu stores relative IDs in display order. The kernel uses absolute IDs.
        address = self.spells + self.spell_size * (base + slot)
        self.mem.write_bytes(address, bytes([spell_id, cost, uses, level, quadra, 0, 0, effects]))
        attack = self.sym["g_AttackTable"] + self.attack_size * (base + spell_id)
        self.mem.write8(attack + self.attack.targetFlags, targets)
        self.mem.write16(attack + self.attack.mpCost, 5)
        return address

    def refresh(self, menu, *, status=0, mp=7):
        self.mem.write16(self.turn0 + self.turn.prevMP, mp)
        self.mem.write32(self.sym["g_BattleData"] + self.actor_status, status)
        self.call(self.sym["BattleRefreshMenu"], 0, menu)

    def load_spell(self, command, spell_id, flags=0):
        k, s = self.k, self.sym
        resolver = {
            k.CMD_MAGIC: "BattleResolveMagicActionIndex",
            k.CMD_SUMMON: "BattleResolveSummonActionIndex",
            k.CMD_ENEMY_SKILL: "BattleResolveEnemySkillActionIndex",
        }
        self.set_action(queuedCmdIndex=command, cmdIndex=command, relativeActionIndex=spell_id,
                        enabledMagicIndex=-1, failReasonTextId=-1, actionFlags=flags)
        self.call(s["BattleSetEnabledMagicIndex"], 0)
        self.call(s[resolver[command]])
        self.call(s["BattleActionLoadAttack"])

    def test_dirty_bit_controls_mp_refresh(self):
        m, k = self.mem, self.k
        spell = self.spell(k.MAGIC_START, 3, slot=8)
        m.write8(self.flags, k.MENU_LIST_DIRTY_MAGIC | k.MENU_LIST_DIRTY_SUMMON)
        self.refresh(k.MENU_LIST_MAGIC, mp=6)
        self.assertEqual(m.read8(spell + self.magic.menuOptionFlags), k.MENU_OPTION_DISABLED)
        self.assertEqual(m.read8(self.flags), k.MENU_LIST_DISABLED_MAGIC | k.MENU_LIST_DIRTY_SUMMON)
        self.refresh(k.MENU_LIST_MAGIC, mp=7)
        self.assertEqual(m.read8(spell + self.magic.menuOptionFlags), k.MENU_OPTION_DISABLED)
        self.call(self.sym["BattleUnitAddMenuListFlags"], 0, k.MENU_LIST_DIRTY_MAGIC)
        self.refresh(k.MENU_LIST_MAGIC, mp=7)
        self.assertEqual(m.read8(spell + self.magic.menuOptionFlags), 0)
        self.assertEqual(m.read8(self.flags), k.MENU_LIST_DIRTY_SUMMON)

    def test_frog_can_cast_toad_until_silenced(self):
        m, k = self.mem, self.k
        toad = self.spell(0, k.ATTACK_ID_TOAD, slot=4)
        other = self.spell(0, 3, slot=5)
        for status, disabled in [(k.STATUS_FROG, 0), (k.STATUS_FROG | k.STATUS_SILENCE, k.MENU_OPTION_DISABLED)]:
            m.write8(self.flags, k.MENU_LIST_DIRTY_MAGIC)
            self.refresh(k.MENU_LIST_MAGIC, status=status)
            self.assertEqual(m.read8(toad + self.magic.menuOptionFlags), disabled)
            self.assertEqual(m.read8(other + self.magic.menuOptionFlags), k.MENU_OPTION_DISABLED)

    def test_all_and_quadra_target_modes(self):
        m, k = self.mem, self.k
        toggle, multi = k.TARGET_TOGGLE_MULTIPLE, k.TARGET_MULTIPLE_DEFAULT
        for uses, quadra, targets in [(0, 0, 0), (1, 0, toggle), (0, 1, multi), (1, 1, multi)]:
            spell = self.spell(0, 3, uses=uses, level=1, quadra=quadra, targets=toggle)
            m.write8(self.flags, k.MENU_LIST_DIRTY_MAGIC)
            self.refresh(k.MENU_LIST_MAGIC)
            self.assertEqual(m.read8(spell + self.magic.targetFlags), targets)
            self.assertEqual(m.read8(spell + self.magic.menuOptionFlags), k.MENU_OPTION_MULTI_TARGET if targets else 0)

    def test_empty_summon_and_enemy_skill_counters(self):
        m, k = self.mem, self.k
        summon = self.spell(k.SUMMON_START, 2, quadra=1, level=1)
        skill = self.spell(k.ENEMY_SKILL_START, 2)
        m.write8(self.flags, k.MENU_LIST_DIRTY_SUMMON | k.MENU_LIST_DIRTY_ENEMY_SKILL)
        self.refresh(k.MENU_LIST_SUMMON)
        self.refresh(k.MENU_LIST_ENEMY_SKILL)
        self.assertEqual(m.read8(summon + self.magic.menuOptionFlags), k.MENU_OPTION_DISABLED)
        self.assertEqual(m.read8(skill + self.magic.menuOptionFlags), 0)
        self.assertEqual(m.read8(self.flags), k.MENU_LIST_DISABLED_SUMMON)

    def test_command_menu_combines_frog_and_list_availability(self):
        m, k = self.mem, self.k
        self.spell(0, k.ATTACK_ID_TOAD)
        self.spell(k.SUMMON_START, 3, uses=2)
        commands = [k.CMD_MAGIC, k.CMD_W_MAGIC, k.CMD_SUMMON, k.CMD_W_SUMMON, k.CMD_ITEM, k.CMD_W_ITEM]
        for i, command in enumerate(commands, 1):
            m.write_bytes(self.commands + i * self.command_size, bytes([command, 0, 0, 0, 0, 0]))
        disabled = k.MENU_OPTION_DISABLED
        for restrictions, items in [(0, 0), (k.START_FX_NO_ITEM_COMMAND, disabled)]:
            m.write8(self.sym["g_BattleStartFXFlags"], restrictions)
            m.write8(self.flags, k.MENU_LIST_DIRTY_ALL)
            self.refresh(k.MENU_LIST_COMMAND, status=k.STATUS_FROG)
            options = self.commands + self.command.menuOptionFlags
            actual = [m.read8(options + i * self.command_size) for i in range(1, 7)]
            self.assertEqual(actual, [0, 0, disabled, disabled, items, items])
            self.assertEqual(m.read8(self.flags), k.MENU_LIST_DIRTY_ENEMY_SKILL | k.MENU_LIST_DISABLED_SUMMON)

    def test_attack_replacement_and_forced_limit(self):
        m, s, k = self.mem, self.sym, self.k
        m.write8(s["g_BattleOriginalAttackCmd"], k.CMD_STEAL)
        m.write8(s["g_BattleFallbackAttackCmd"], k.CMD_ATTACK)
        for uses, ready, status, mode, expected in [
            (0, 0, 0, 0, k.CMD_ATTACK), (1, 0, 0, 0, k.CMD_STEAL), (1, 1, 0, 0, k.CMD_LIMIT),
            (1, 1, k.STATUS_FROG, 0, k.CMD_ATTACK), (0, 0, k.STATUS_FROG, k.BATTLE_MODE_LIMIT_ONLY, k.CMD_LIMIT),
        ]:
            m.write8(self.commands + self.command.allCount, uses)
            m.write16(s["g_BattleData"] + self.limit_ready, ready)
            m.write16(s["g_BattleState"] + self.state.setupFlags, mode)
            m.write8(self.flags, k.MENU_LIST_DIRTY_COMMAND)
            self.refresh(k.MENU_LIST_COMMAND, status=status)
            self.assertEqual(m.read8(self.commands), expected)

    def test_steal_loses_all_and_changes_cursor(self):
        m, k = self.mem, self.k
        cmd = self.commands + self.command_size
        targets = k.TARGET_MULTIPLE_DEFAULT | k.TARGET_TOGGLE_MULTIPLE
        m.write_bytes(cmd, bytes([k.CMD_STEAL, 0, targets, 0, 1, 0]))
        m.write8(self.flags, k.MENU_LIST_DIRTY_COMMAND)
        self.refresh(k.MENU_LIST_COMMAND)
        self.assertEqual(m.read8(cmd + self.command.menuOptionFlags), k.MENU_OPTION_MULTI_TARGET)
        m.write8(cmd + self.command.allCount, 0)
        m.write8(self.flags, k.MENU_LIST_DIRTY_COMMAND)
        self.refresh(k.MENU_LIST_COMMAND)
        cursor = cmd + self.command.initialCursorAction
        self.assertEqual(m.read_bytes(cursor, 3), bytes([k.CURSOR_ACTION_TARGET_IN_REACH, 0, 0]))

    def test_sorted_spell_uses_first_matching_slot(self):
        m, k = self.mem, self.k
        self.spell(0, 3, slot=2, cost=13, effects=1)
        self.spell(0, 3, slot=4, cost=18, effects=2)
        summon = self.spell(k.SUMMON_START, 3, slot=1, cost=21, uses=1)
        self.load_spell(k.CMD_MAGIC, 3)
        self.assertEqual(self.get_action("enabledMagicIndex"), 2)
        self.assertEqual(self.get_action("mpCost"), 13)
        self.assertEqual(self.get_action("materiaEffects"), 1)
        self.load_spell(k.CMD_SUMMON, 3)
        self.assertEqual(self.get_action("enabledMagicIndex"), k.SUMMON_START + 1)
        self.assertEqual(self.get_action("absoluteActionIndex"), k.SUMMON_START + 3)
        self.assertEqual(self.get_action("mpCost"), 21)
        self.assertEqual(m.read8(summon + self.magic.allAttacksLeft), 0)

    def test_unlisted_spell_uses_kernel_cost(self):
        self.spell(self.k.ENEMY_SKILL_START, 3, slot=2, cost=15)
        self.mem.write16(self.sym["g_AttackTable"] + 3 * self.attack_size + self.attack.mpCost, 11)
        self.load_spell(self.k.CMD_MAGIC, 3)
        self.assertEqual(self.get_action("enabledMagicIndex"), 0xFFFFFFFF)
        self.assertEqual(self.get_action("mpCost"), 11)
        self.load_spell(self.k.CMD_ENEMY_SKILL, 3)
        self.assertEqual(self.get_action("enabledMagicIndex"), self.k.ENEMY_SKILL_START + 2)
        self.assertEqual(self.get_action("mpCost"), 15)

    def process_menu_events(self):
        # Main forwards this event to the VSync queue. Only the latter writes the flags.
        self.call(self.sym["BattleProcessEventQueue"], self.k.EVENT_QUEUE_MAIN)
        self.assertEqual(self.mem.read8(self.flags), 0)
        self.call(self.sym["BattleProcessEventQueue"], self.k.EVENT_QUEUE_VSYNC)

    def test_quadra_precedes_all_then_marks_all_depleted(self):
        m, k = self.mem, self.k
        spell = self.spell(0, 3, uses=1, level=2, quadra=1, targets=k.TARGET_TOGGLE_MULTIPLE)
        self.load_spell(k.CMD_MAGIC, 3, k.ACTION_MULTI_TARGET)
        self.assertEqual(self.get_action("quadraHitsLeft"), 5)
        self.assertEqual(m.read_bytes(spell + self.magic.allAttacksLeft, 3), bytes([1, 2, 0]))
        self.assertEqual(m.read8(self.flags), 0)
        self.process_menu_events()
        self.assertEqual(m.read8(self.flags), k.MENU_LIST_DIRTY_MAGIC | k.MENU_LIST_DIRTY_SUMMON)
        m.write8(self.flags, 0)
        self.load_spell(k.CMD_MAGIC, 3, k.ACTION_MULTI_TARGET)
        self.assertEqual(m.read8(spell + self.magic.allAttacksLeft), 0)
        self.process_menu_events()
        self.assertEqual(m.read8(self.flags), k.MENU_LIST_DIRTY_MAGIC)
        self.load_spell(k.CMD_MAGIC, 3, k.ACTION_MULTI_TARGET)
        self.assertTrue(self.get_action("actionFlags") & k.ACTION_ALL_USED_UP)
        self.assertEqual(self.get_action("failReasonTextId"), 0xFFFFFFFF)

    def test_infinite_summons_but_finite_quadra(self):
        m, k = self.mem, self.k
        spell = self.spell(k.SUMMON_START, 2, uses=255)
        self.load_spell(k.CMD_SUMMON, 2)
        self.assertEqual(m.read8(spell + self.magic.allAttacksLeft), 255)
        self.process_menu_events()
        self.assertEqual(m.read8(self.flags), 0)
        # Inject the same boundary into Quadra, which always pays one charge.
        self.spell(k.SUMMON_START, 2, uses=255, level=8, quadra=255)
        self.load_spell(k.CMD_SUMMON, 2)
        self.assertEqual(m.read_bytes(spell + self.magic.allAttacksLeft, 3), bytes([255, 8, 254]))
        self.assertEqual(self.get_action("quadraHitsLeft"), 8)

    def test_mime_preserves_charges_and_context(self):
        m, k = self.mem, self.k
        spell = self.spell(0, 3, uses=2, level=1, quadra=3, effects=1)
        self.set_action(materiaEffects=2)
        self.load_spell(k.CMD_MAGIC, 3, k.ACTION_MIMED | k.ACTION_MULTI_TARGET)
        self.assertEqual(m.read_bytes(spell + self.magic.allAttacksLeft, 3), bytes([2, 1, 3]))
        self.assertEqual(self.get_action("mpCost"), 0)
        self.assertEqual(self.get_action("materiaEffects"), 2)

    def test_priority_controls_mp_and_materia_separately(self):
        m, k = self.mem, self.k
        self.spell(0, 3, cost=7, effects=1)
        for priority, cost, effects in [(k.PRIORITY_COUNTER, 7, 2), (k.PRIORITY_FOLLOW_UP, 0, 2),
                                        (k.PRIORITY_LIMIT, 7, 1), (k.PRIORITY_COMMAND, 7, 1)]:
            m.write8(self.current, priority)
            self.set_action(materiaEffects=2)
            self.load_spell(k.CMD_MAGIC, 3)
            self.assertEqual(self.get_action("mpCost"), cost)
            self.assertEqual(self.get_action("materiaEffects"), effects)

    def test_live_mp_checked_after_spending_all(self):
        m, s, k = self.mem, self.sym, self.k
        spell = self.spell(0, 3, uses=1, targets=k.TARGET_TOGGLE_MULTIPLE)
        m.write8(self.flags, k.MENU_LIST_DIRTY_MAGIC)
        self.refresh(k.MENU_LIST_MAGIC, mp=7)
        self.assertFalse(m.read8(spell + self.magic.menuOptionFlags) & k.MENU_OPTION_DISABLED)
        m.write16(self.first + self.unit.curMP, 6)
        self.load_spell(k.CMD_MAGIC, 3, k.ACTION_MULTI_TARGET)
        self.call(s["BattleActionExecute"])
        self.assertEqual(m.read8(spell + self.magic.allAttacksLeft), 0)
        self.assertEqual(m.read16(self.first + self.unit.curMP), 6)
        self.assertEqual(self.get_action("mpCost"), 0)
        # The failure animation is followed by the reason and the idle animation.
        message = s["g_BattleActionQueue"] + 12
        self.assertEqual(m.read8(message + 1), k.QUEUE_ENTRY_MESSAGE)
        self.assertEqual(m.read16(message + 6), k.BATTLE_TEXT_NOT_ENOUGH_MP)

    def test_status_checks_and_one_time_mp_payment(self):
        m, s, k = self.mem, self.sym, self.k
        live_mp = self.first + self.unit.curMP
        for status, spell, failed in [(k.STATUS_FROG, 3, 1), (k.STATUS_SILENCE, k.ATTACK_ID_TOAD, 1),
                                       (k.STATUS_FROG, k.ATTACK_ID_TOAD, 0)]:
            m.write16(live_mp, 7)
            self.set_action(cmdIndex=k.CMD_MAGIC, absoluteActionIndex=spell, mpCost=7, attackerStatus=status)
            self.assertEqual(self.call(s["BattleCheckActionBlocked"]), failed)
            self.assertEqual(m.read16(live_mp), 7 if failed else 0)
            self.assertEqual(self.get_action("mpCost"), 0)
        self.assertEqual(self.call(s["BattleCheckActionBlocked"]), 0)
        self.assertEqual(m.read16(live_mp), 0)

    def test_self_effect_and_skip_flag_waive_cost(self):
        m, s, k = self.mem, self.sym, self.k
        m.write16(self.first + self.unit.curMP, 2)
        for state, anim in [(k.UNIT_SKIP_ACTION_CHECKS, 0), (0, k.ANIM_SELF_EFFECT)]:
            m.write32(self.first + self.unit.stateFlags, state)
            self.set_action(cmdIndex=k.CMD_MAGIC, mpCost=7, animId=anim, attackerStatus=k.STATUS_SILENCE)
            self.assertEqual(self.call(s["BattleCheckActionBlocked"]), 0)
            self.assertEqual(m.read16(self.first + self.unit.curMP), 2)
            self.assertEqual(self.get_action("mpCost"), 0)

    def test_enemy_attack_status_check_depends_on_cost(self):
        k = self.k
        mp = self.sym["g_BattleState"] + self.enemy_mp
        for status in (k.STATUS_FROG, k.STATUS_SILENCE):
            for cost, failed in [(0, 0), (3, 1)]:
                self.mem.write16(mp, 10)
                self.set_action(actorSlot=k.START_ENEMY, cmdIndex=k.CMD_ENEMY_ATTACK,
                                attackerStatus=status, mpCost=cost)
                self.assertEqual(self.call(self.sym["BattleCheckActionBlocked"]), failed)
                self.assertEqual(self.mem.read16(mp), 10)

    def prepare_dispatch(self):
        m, s = self.mem, self.sym
        self.call(s["BattleCmdScriptInitTbl"])
        # A zero offset points at bytecode. Mark every table empty before installing test scripts.
        m.write_bytes(s["g_PartyAIScripts"], b"\xff" * 24)
        m.write_bytes(self.base + self.work.aiScriptBuffer, b"\xff" * 6)
        m.write_bytes(self.base + self.work.formationAI, b"\xff" * 8)
        m.write16(self.turn0 + self.turn.atbIncrement, 1)

    def schedule(self, priority, command, index=0, mask=1, actor=0):
        self.call(self.sym["BattleQueueImmediateAction"], actor, priority, command, index, mask)

    def execute(self, limit=None):
        if limit is None:
            limit = self.k.NUM_PRIORITIES
        return self.call(self.sym["BattleExecuteQueuedActions"], limit)

    def read_entry(self, address):
        return Order(*struct.unpack("<BBbbHH", self.mem.read_bytes(address, self.entry_size)))

    def test_w_summon_spends_last_use_then_reports_depletion(self):
        m, k = self.mem, self.k
        self.prepare_dispatch()
        spell = self.spell(k.SUMMON_START, 3, slot=1, uses=1)
        # A forced MP shortage lets the first dispatch reach the failure path after loading the summon.
        for _ in range(2):
            self.schedule(k.PRIORITY_COMMAND, k.CMD_W_SUMMON, 3)
        self.assertEqual(self.execute(), 0)
        self.assertEqual(self.get_action("queuedCmdIndex"), k.CMD_W_SUMMON)
        self.assertEqual(self.get_action("cmdIndex"), k.CMD_SUMMON)
        self.assertEqual(self.get_action("enabledMagicIndex"), k.SUMMON_START + 1)
        self.assertEqual(m.read8(spell + self.magic.allAttacksLeft), 0)
        self.assertEqual(self.get_action("failReasonTextId"), 0xFFFFFFFF)
        self.assertEqual(self.get_action("mpCost"), 0)
        self.assertEqual(self.execute(), 0)
        self.assertEqual(self.get_action("failReasonTextId"), k.BATTLE_TEXT_SUMMON_DEPLETED)
        self.assertEqual(self.get_action("mpCost"), 7)  # failure precedes the payment check
        self.assertEqual(m.read32(self.sym["g_EngineErrorCode"]), 0xFFFFFFFF)

    def test_pending_ring_defers_defend_stance(self):
        m, s, k = self.mem, self.sym, self.k
        state = self.first + self.unit.stateFlags
        self.call(s["BattleQueuePendingAction"], 0, k.CMD_DEFEND, 0, 1)
        self.assertFalse(m.read32(state) & k.UNIT_DEFENDING)
        self.assertEqual(m.read8(self.queue), 255)
        self.call(s["BattleFrameUpdate"])
        self.assertTrue(m.read32(state) & k.UNIT_DEFENDING)
        self.assertEqual(self.read_entry(self.queue), (k.PRIORITY_COMMAND, 0, 0, k.CMD_DEFEND, 0, 1))
        self.schedule(k.PRIORITY_COUNTER, k.CMD_ATTACK)
        self.assertTrue(m.read32(state) & k.UNIT_DEFENDING)
        self.schedule(k.PRIORITY_COMMAND, k.CMD_ATTACK)
        self.assertFalse(m.read32(state) & k.UNIT_DEFENDING)
        self.schedule(k.PRIORITY_COMMAND, k.CMD_DEFEND | k.CMD_FLAG_MIMED)
        self.assertTrue(m.read32(state) & k.UNIT_DEFENDING)

    def test_pending_ring_keeps_one_slot_free(self):
        m, s, k = self.mem, self.sym, self.k
        read = s["g_BattlePendingActionReadIdx"]
        write = s["g_BattlePendingActionWriteIdx"]
        m.write32(read, 15)
        m.write32(write, 15)
        for i in range(16):
            self.call(s["BattleQueuePendingAction"], 0, k.CMD_LIMIT if i == 0 else k.CMD_ATTACK, i, 1)
        self.assertEqual(m.read32(write), 14)
        self.call(s["BattleFrameUpdate"])
        self.assertEqual(m.read32(read), 14)
        self.assertEqual(self.read_entry(self.queue).priority, k.PRIORITY_LIMIT)
        indices = [self.read_entry(self.queue + self.entry_size * i).index for i in range(15)]
        self.assertEqual(indices, list(range(15)))
        self.assertEqual(m.read8(self.queue + self.entry_size * 15), 255)

    def test_full_schedule_drops_pending_without_assigning_order(self):
        m, s, k = self.mem, self.sym, self.k
        for i in range(64):
            self.schedule(k.PRIORITY_COMMAND, k.CMD_ATTACK, i)
        self.call(s["BattleQueuePendingAction"], 0, k.CMD_DEFEND, 0, 1)
        self.call(s["BattleFrameUpdate"])
        self.assertEqual(m.read32(s["g_BattlePendingActionReadIdx"]), 1)
        self.assertEqual(m.read8(self.base + self.work.nextOrderToAssign + k.PRIORITY_COMMAND), 64)
        self.assertFalse(m.read32(self.first + self.unit.stateFlags) & k.UNIT_DEFENDING)
        self.assertEqual(self.read_entry(self.queue + 63 * self.entry_size).index, 63)

    def test_priority_cutoff_only_executes_reactions(self):
        k = self.k
        self.prepare_dispatch()
        self.schedule(k.PRIORITY_COMMAND, k.CMD_DEFEND, 1)
        self.schedule(k.PRIORITY_COUNTER, k.CMD_DEFEND, 2)
        self.schedule(k.PRIORITY_REACTION, k.CMD_DEFEND, 3)
        self.assertEqual(self.execute(k.PRIORITY_COUNTER), 0)
        self.assertEqual(self.read_entry(self.current).index, 3)
        self.assertEqual(self.execute(k.PRIORITY_COUNTER), 1)
        self.assertEqual(self.execute(), 0)
        self.assertEqual(self.read_entry(self.current).index, 2)
        self.assertEqual(self.execute(), 0)
        self.assertEqual(self.read_entry(self.current).index, 1)
        self.assertEqual(self.execute(), 1)

    def test_order_wrap_and_reused_slot(self):
        m, k = self.mem, self.k
        self.prepare_dispatch()
        for counter in (self.work.nextOrderToAssign, self.work.nextOrderToExecute):
            m.write8(self.base + counter + k.PRIORITY_COMMAND, 255)
        for i in (11, 12):
            self.schedule(k.PRIORITY_COMMAND, k.CMD_DEFEND, i)
        self.execute()
        self.assertEqual(self.read_entry(self.current), (k.PRIORITY_COMMAND, 255, 0, k.CMD_DEFEND, 11, 1))
        self.schedule(k.PRIORITY_COMMAND, k.CMD_DEFEND, 13)
        self.assertEqual(self.read_entry(self.queue).index, 13)
        for order, index in [(0, 12), (1, 13)]:
            self.execute()
            self.assertEqual(self.read_entry(self.current), (k.PRIORITY_COMMAND, order, 0, k.CMD_DEFEND, index, 1))

    def test_cancellation_keeps_slot_until_consumed(self):
        m, s, k = self.mem, self.sym, self.k
        self.prepare_dispatch()
        self.schedule(k.PRIORITY_COMMAND, k.CMD_DEFEND, 11)
        self.schedule(k.PRIORITY_COUNTER, k.CMD_DEFEND, 12)
        self.call(s["BattleCancelQueuedActions"], 0, k.PRIORITY_COMMAND)
        self.schedule(k.PRIORITY_COMMAND, k.CMD_DEFEND, 13)
        self.assertEqual(self.read_entry(self.queue).actor, -1)
        self.assertEqual(self.read_entry(self.queue + 2 * self.entry_size).index, 13)
        self.execute()
        self.assertEqual(self.get_action("relativeActionIndex"), 12)
        self.assertEqual(self.execute(), 0)
        self.assertEqual(self.read_entry(self.current).actor, -1)
        self.assertEqual(m.read8(self.queue), 255)
        self.assertEqual(self.get_action("relativeActionIndex"), 12)
        self.execute()
        self.assertEqual(self.get_action("relativeActionIndex"), 13)

    def test_death_allows_reactions_but_skips_counters(self):
        m, k = self.mem, self.k
        self.prepare_dispatch()
        m.write32(self.first + self.unit.status, k.STATUS_DEATH)
        self.schedule(k.PRIORITY_COUNTER, k.CMD_DEFEND, 7)
        self.schedule(k.PRIORITY_REACTION, k.CMD_DEFEND, 8)
        self.execute()
        self.assertEqual(self.get_action("relativeActionIndex"), 8)
        self.execute()
        self.assertEqual(self.read_entry(self.current).index, 7)
        self.assertEqual(self.get_action("relativeActionIndex"), 8)

    def test_stopped_actor_keeps_only_last_delayed_order(self):
        m, s, k = self.mem, self.sym, self.k
        delayed = self.base + self.work.delayedActions
        m.write16(self.base + self.work.turnReadyUnitMask, 1)
        for index in (11, 12):
            self.schedule(k.PRIORITY_COMMAND, k.CMD_DEFEND, index)
            self.assertEqual(self.execute(), 0)
            self.assertEqual(self.read_entry(delayed).index, index)
        m.write32(self.first + self.unit.status, k.STATUS_SLEEP)
        self.call(s["BattleRestoreBattleActionIfCan"], 0, 0, 0)
        self.assertEqual(m.read8(self.queue), 255)
        # Confuse still blocks the turn check but allows an existing order back into the queue.
        m.write32(self.first + self.unit.status, k.STATUS_CONFUSE)
        self.call(s["BattleRestoreBattleActionIfCan"], 0, 0, 0)
        self.assertEqual(m.read8(delayed), 255)
        self.assertEqual(self.read_entry(self.queue), (k.PRIORITY_COMMAND, 2, 0, k.CMD_DEFEND, 12, 1))

    def install_script(self, table, event, code):
        # Record zero points to a table of relative offsets, then the script itself.
        self.mem.write16(table, 0x20)
        self.mem.write_bytes(table + 0x20, b"\xff" * 0x20)
        self.mem.write16(table + 0x20 + 2 * event, 0x20)
        self.mem.write_bytes(table + 0x40, bytes(code))

    def test_before_action_ai_reads_command_and_index(self):
        m, s, k = self.mem, self.sym, self.k
        self.prepare_dispatch()
        # Copy the command and index at bit address 0x2000 to local halfword zero.
        self.install_script(self.base + self.work.aiScriptBuffer, k.AI_SCRIPT_BEFORE_ACTION,
                            [0x12, 0, 0, 0x02, 0, 0x20, 0x90, 0x73])
        previous = bytes([k.CMD_ATTACK, 7])
        incoming = bytes([k.CMD_DEFEND, 12])
        history = s["g_BattleState"] + self.state.lastActionCmdIndex
        m.write_bytes(history, previous)
        self.schedule(k.PRIORITY_COMMAND, k.CMD_DEFEND, 12)
        self.execute()
        local = s["g_BattleState"] + self.enemy_local
        self.assertEqual(m.read_bytes(local, 2), previous if self.version in ("PREVIEWS", "JP") else incoming)
        self.assertEqual(m.read_bytes(history, 2), incoming)

    def test_deferred_command_rescans_after_ai(self):
        m, s, k = self.mem, self.sym, self.k
        self.prepare_dispatch()
        # The party member's main script queues Defend with index 12.
        self.install_script(s["g_PartyAIScripts"], k.AI_SCRIPT_MAIN, [0x60, k.CMD_DEFEND, 0x60, 12, 0x92, 0x73])
        m.write32(self.first + self.unit.stateFlags, k.UNIT_AI_CONTROLLED)
        self.schedule(k.PRIORITY_COMMAND, -1)
        self.schedule(k.PRIORITY_COMMAND, k.CMD_DEFEND, 13)
        self.assertEqual(self.execute(), 0)
        self.assertEqual(self.read_entry(self.current), (k.PRIORITY_AI, 0, 0, k.CMD_DEFEND, 12, 0))
        self.assertEqual(self.get_action("relativeActionIndex"), 12)
        self.assertEqual(m.read8(self.turn0 + self.turn.turnCount), 1)
        self.execute()
        self.assertEqual(self.get_action("relativeActionIndex"), 13)

    def test_script_captures_targets_and_converts_spell_ids(self):
        m, s, k = self.mem, self.sym, self.k
        self.prepare_dispatch()
        # Set the target mask, queue a summon, then replace it before queuing Enemy Skill.
        self.install_script(s["g_PartyAIScripts"], k.AI_SCRIPT_MAIN, [
            0x12, 0x70, 0x20, 0x60, 0x10, 0x90,
            0x60, k.CMD_SUMMON, 0x60, k.SUMMON_START + 3, 0x92,
            0x12, 0x70, 0x20, 0x60, 0x20, 0x90,
            0x60, k.CMD_ENEMY_SKILL, 0x60, k.ENEMY_SKILL_START + 2, 0x92, 0x73,
        ])
        self.call(s["BattleRunUnitScript"], 0, k.AI_SCRIPT_MAIN, k.PRIORITY_AI)
        self.assertEqual(self.read_entry(self.queue), (k.PRIORITY_AI, 0, 0, k.CMD_SUMMON, 3, 0x10))
        second = self.read_entry(self.queue + self.entry_size)
        self.assertEqual(second, (k.PRIORITY_AI, 1, 0, k.CMD_ENEMY_SKILL, 2, 0x20))
        self.assertEqual(m.read16(self.first + self.unit.attackMask), 0x20)

    def test_focus_ends_only_after_last_command(self):
        m, s, k = self.mem, self.sym, self.k
        self.prepare_dispatch()
        self.schedule(k.PRIORITY_COMMAND, k.CMD_DEFEND)
        self.schedule(k.PRIORITY_COMMAND, k.CMD_DEFEND)
        self.execute()
        self.assertEqual(m.read32(s["g_BattleFocusedUnit"]), 0)
        self.assertEqual(self.execute(k.PRIORITY_COMMAND), 1)
        self.assertEqual(m.read8(self.turn0 + self.turn.turnCount), 0)
        self.execute()
        self.assertEqual(m.read8(self.turn0 + self.turn.turnCount), 0)
        self.assertEqual(self.execute(), 1)
        self.assertEqual(m.read8(self.turn0 + self.turn.turnCount), 1)
        self.assertEqual(m.read32(s["g_BattleFocusedUnit"]), 0xFFFFFFFF)

    def test_removed_actor_does_not_dispatch(self):
        m, k = self.mem, self.k
        self.prepare_dispatch()
        m.write8(self.first + self.unit.actorId, 0xFF)
        self.schedule(k.PRIORITY_REACTION, k.CMD_DEFEND, 12)
        self.assertEqual(self.execute(), 0)
        self.assertEqual(self.read_entry(self.current).index, 12)
        self.assertEqual(self.get_action("relativeActionIndex"), 0)
        self.assertEqual(self.execute(), 1)


def load_tests(loader, tests, pattern):
    suite = loader.loadTestsFromTestCase(Turns)
    for version in BOOT:
        case = type(f"Turns_{version}", (Turns,), {"version": version})
        suite.addTests(loader.loadTestsFromTestCase(case))
    return suite


if __name__ == "__main__":
    unittest.main()
