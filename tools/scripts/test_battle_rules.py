"""Run MAIN and BATTLE together on the R3000 interpreter, with synthetic records."""

import struct
import unittest
from unittest.mock import patch

from check_layouts import measure
from retail import BOOT
from test_mechanics import LinkedGame, offsets


class BattleRules(LinkedGame):
    version = "PREVIEWS"
    scratch = 0x1F800000

    @classmethod
    def setUpClass(cls):
        version = cls.version
        cls.later = version not in ("PREVIEWS", "JP")
        cls.load_game("battle")
        cls.sym = cls.main | cls.entry["battle"]
        cls.action = offsets(
            version, "BattleCurrentAction",
            "actorSlot targetSlot materiaEffects power basePower targetCount targetStatus attackFlags damageFlags "
            "targetHP targetMP effectId targetStatusChanges statusChanges affinityFlags animId multiHitsLeft "
            "damage targetAttackPercent powerBonusPercent quadraHitsLeft queuedCmdIndex elements "
            "attackerStatus attackPercent characterLevel statusChangeChance sequenceActions cmdIndex targetFlags "
            "sequenceLength initialTargetMask allowedTargetsMask actionFlags failReasonTextId endTextId",
        )
        cls.work = offsets(
            version, "BattleWork",
            "turn party aiScriptBuffer currentAction actionQueue postExecAction postExecContext currentQueuePriority",
        )
        cls.turn = offsets(
            version, "BattleTurnWork",
            "prevHP turnCount miscFlags reflectsLeft statusProtectionMask pendingHpAbsorb pendingMpAbsorb",
        )
        cls.state = offsets(version, "BattleState", "combatant playerUnitMask scriptTargetMask")
        cls.unit = offsets(version, "BattleUnit", "status curHP maxHP curMP maxMP attackerMask")
        cls.active = offsets(version, "ActiveCharacterData", "enabledCounters coverChance")
        cls.orb = offsets(version, "MateriaData", "materiaType materiaAttributes")
        cls.party = offsets(version, "BattlePartyWork", "mimeContexts partyMember")
        cls.save = offsets(version, "SavePartyMember", "kill_count materia_weapon materia_armor")
        cls.zone, cls.unit_size, cls.active_size, cls.orb_size, cls.attack_size, cls.target_flags = measure(
            "PREVIEWS", version, [
                "__builtin_offsetof(BattleData, unitZoneMask)", "sizeof(BattleUnit)", "sizeof(ActiveCharacterData)",
                "sizeof(MateriaData)", "sizeof(AttackData)", "__builtin_offsetof(AttackData, targetFlags)",
            ])

    def setUp(self):
        super().setUp()
        s = self.sym
        self.mem.write32(s["g_CurrentAction"], self.scratch)
        self.battle = s["g_BattleState"]
        self.first = self.battle + self.state.combatant
        self.work_base = s["g_BattleWork"]
        self.turn_base = self.work_base + self.work.turn
        self.queue = self.work_base + self.work.actionQueue
        self.mem.write_bytes(self.queue, b"\xff" * (64 * 8))
        self.actor = s["g_ActiveCharacters"]

    def set_action(self, **fields):
        for name, value in fields.items():
            self.mem.write32(self.scratch + getattr(self.action, name), value)

    def get_action(self, name):
        return self.mem.read32(self.scratch + getattr(self.action, name))

    def test_ai_poison_and_wind(self):
        # Push the unit mask and the element mask, query affinities, end.
        script = 0x80180000
        self.mem.write32(self.turn_base + self.turn.statusProtectionMask, 8)  # Poison status only
        for elements, affected in ((0x10, 0), (0x90, 1), (0x80, 0)):
            self.mem.write_bytes(script, bytes([0x60, 1, 0x60, elements, 0x96, 0x73]))
            self.call(self.sym["BattleOpcodeCycle"], 4, script, 0)
            self.assertEqual(self.get_action("attackFlags"), elements)
            self.assertEqual(self.mem.read16(self.battle + self.state.scriptTargetMask), affected)

    def test_empty_slots_are_read_before_rejection(self):
        empty = 0xFFFFFFFF
        invalid = self.sym["g_MateriaData"] + 255 * self.orb_size
        with patch.object(self.mem, "read8", wraps=self.mem.read8) as reads:
            self.call(self.sym["SysResolveSupportPair"], empty, 1, 0, 0, 0)
            reads.assert_any_call(invalid + self.orb.materiaType)
        with patch.object(self.mem, "read16", wraps=self.mem.read16) as reads:
            self.call(self.sym["SysUnpackMateria"], empty, 0x80160000, 0x80160010)
            for i in range(4):
                reads.assert_any_call(invalid + i * 2)

    def test_mastered_materia_panel(self):
        orb = self.sym["g_MateriaData"]
        self.mem.write_bytes(orb, struct.pack("<4H", 1, 2, 3, 4))
        self.mem.write32(self.sym["g_MateriaInfoMode"], 1)
        self.mem.write32(self.sym["g_MateriaInfo"], 0x80160000)
        with patch.object(self.mem, "read16", wraps=self.mem.read16) as reads:
            self.assertEqual(self.call(self.sym["SysGetMateriaActivatedStars"], 0, 400), 5)
            reads.assert_any_call(orb + 8)  # the halfword after the four limits
        self.assertEqual(self.mem.read32(self.sym["g_MateriaApToNextStar"]), 0)

    def test_absorb_uses_the_same_amount_twice(self):
        self.set_action(targetSlot=1, targetHP=150, targetMP=7)
        for heal, mp, hp in ((0, -7, -7), (1, 7, -7)):
            self.set_action(damageFlags=heal)
            self.mem.write32(self.turn_base + self.turn.pendingMpAbsorb, 0)
            self.mem.write32(self.turn_base + self.turn.pendingHpAbsorb, 0)
            self.call(self.sym["BattleAddPendingAbsorb"], 0, 1, 90, 3)
            self.assertEqual(self.mem.read32(self.turn_base + self.turn.pendingMpAbsorb), mp & 0xFFFFFFFF)
            self.assertEqual(self.mem.read32(self.turn_base + self.turn.pendingHpAbsorb), hp & 0xFFFFFFFF)

    def test_morph_weapon_effects(self):
        self.call(self.sym["BattleActionMorph"])
        self.assertEqual(self.get_action("power"), 2)
        self.mem.write16(self.turn_base + self.turn.prevHP, 500)
        self.mem.write32(self.first + self.unit.maxHP, 500)
        self.set_action(basePower=2, effectId=0x1E)  # HP Shout
        self.call(self.sym["BattleApplyActionEffect"], 0)
        self.assertEqual(self.get_action("power"), 7 if self.later else 49)
        self.mem.write32(self.work_base + self.work.party + self.party.partyMember, 0x80160000)
        self.mem.write16(0x80160000 + self.save.kill_count, 128)
        self.set_action(effectId=0x21)  # Death Penalty
        self.call(self.sym["BattleApplyActionEffect"], 0)
        self.assertEqual(self.get_action("power"), 10 if self.later else 11)

    def queued_action(self, index=0):
        return struct.unpack("<4B2H", self.mem.read_bytes(self.queue + 8 * index, 8))

    def test_support_pair_to_action_queue(self):
        m, s = self.mem, self.sym
        m.write32(s["s_Character"], self.actor)
        support = s["g_MateriaData"]
        magic = support + self.orb_size
        counters = self.actor + self.active.enabledCounters
        for orb, kind in ((support, 5), (magic, 9)):
            m.write_bytes(orb, struct.pack("<4H", 1, 2, 0xFFFF, 0xFFFF))
            m.write8(orb + self.orb.materiaType, kind)
        # Three stars on Magic, but the third entry has no spell.
        m.write_bytes(magic + self.orb.materiaAttributes, bytes([2, 3, 0xFF]))
        for ability, value in ((0x57, 2), (0x56, 100), (0x55, 100)):
            m.write_bytes(support + self.orb.materiaAttributes, bytes([ability, 0, value]))
            self.call(s["SysApplyLinkedSlots"], 6, 7, 100 << 8, (200 << 8) | 1, 0, 0, 0)
        self.assertEqual(m.read_bytes(counters, 9), bytes([1, 3, 2, 4, 3, 100, 7, 3, 100]))

        # The same spell targets the attacker for Magic Counter, starts with
        # no selected target for Sneak Attack, and loses enemy bits for Final Attack.
        m.write16(self.first + self.unit.attackerMask, 0x12)
        m.write8(s["g_AttackTable"] + 3 * self.attack_size + self.target_flags, 2)
        trigger = s["BattleAddAutoBattleActionByChance"]
        self.call(trigger, 0, 0)
        self.assertEqual(self.queued_action(), (0, 0, 0, 2, 3, 2))
        self.assertEqual(m.read8(counters + 2), 1)
        self.call(trigger, 0, 1)
        self.assertEqual(self.queued_action(1), (1, 0, 0, 2, 3, 0))
        self.assertTrue(m.read8(self.turn_base + self.turn.miscFlags) & 4)
        self.call(trigger, 0, 2)
        self.assertEqual(self.queued_action(2), (1, 1, 0, 2, 3, 0x12))
        m.write32(self.first + self.unit.status, 4)  # Sleep blocks counters, but not Final Attack.
        for mode in (2, 1, 0, 0):
            self.call(trigger, 0, mode)
        self.assertEqual(self.queued_action(3), (0, 1, 0, 2, 3, 2))
        self.assertEqual(m.read8(counters + 2), 0)
        self.assertEqual(self.queued_action(4)[0], 0xFF)

    def test_final_attack_full_queue(self):
        counters = self.actor + self.active.enabledCounters
        self.mem.write_bytes(counters, bytes([1, 3, 1]))
        self.mem.write_bytes(self.queue, bytes(64 * 8))
        self.call(self.sym["BattleAddAutoBattleActionByChance"], 0, 0)
        self.assertEqual(self.mem.read8(counters + 2), 0)
        self.assertEqual(self.mem.read_bytes(self.queue, 64 * 8), bytes(64 * 8))

    def test_mime_two_actions_in_counter_priority(self):
        m = self.mem
        history = self.work_base + self.work.postExecAction
        m.write_bytes(history, struct.pack("<4B2H", 3, 0, 1, 2, 9, 0x10))
        m.write_bytes(history + 8, struct.pack("<4B2H", 3, 1, 1, 2, 10, 0x20))
        m.write16(self.work_base + self.work.currentQueuePriority, 1)
        contexts = bytes.fromhex("01 02 10 00")
        m.write_bytes(self.work_base + self.work.postExecContext, contexts)
        self.call(self.sym["BattleActionMime"])
        priority = 1 if self.later else 4
        self.assertEqual(self.queued_action(), (priority, 0, 0, 0x42, 9, 0x10))
        self.assertEqual(self.queued_action(1), (priority, 1, 0, 0x42, 10, 0x20))
        self.assertEqual(m.read_bytes(self.work_base + self.work.party + self.party.mimeContexts, 4), contexts)
        if self.later:
            self.assertEqual(m.read32(self.sym["g_BattleMimedActionsLeft"]), 2)

    def test_dispatch_counts_mime_and_both_copies_as_one_turn(self):
        m, s = self.mem, self.sym
        m.write32(s["g_EngineErrorCode"], -1)
        self.call(s["BattleCmdScriptInitTbl"])
        # Both AI tables use 0xFFFF for absent scripts. Zero is a valid offset.
        m.write_bytes(s["g_PartyAIScripts"], b"\xff" * 24)
        m.write_bytes(self.work_base + self.work.aiScriptBuffer, b"\xff" * 6)
        current = self.work_base + self.work.currentAction
        history = self.work_base + self.work.postExecAction
        turns = self.turn_base + self.turn.turnCount
        # Two synthetic Defend records isolate dispatch from damage. Each
        # carries a distinct context even when the first copy rewrites history.
        for i in range(2):
            m.write_bytes(history + i * 8, struct.pack("<4B2H", 3, 0, 1, 0x13, 0, 2))
        m.write_bytes(self.work_base + self.work.postExecContext, bytes.fromhex("01 02 10 00"))
        m.write16(self.work_base + self.work.currentQueuePriority, 1)
        m.write_bytes(current, struct.pack("<4B2H", 1, 0, 0, 0x0C, 0, 0))
        dispatch = s["BattleCmdScriptDispatch"]
        self.call(dispatch, current)
        self.assertEqual(m.read8(turns), 0 if self.later else 1)
        for i, (effects, casts) in enumerate(((1, 5), (16, 0))):
            m.write_bytes(current, m.read_bytes(self.queue + 8 * i, 8))
            m.write16(self.work_base + self.work.currentQueuePriority, m.read8(current))
            self.call(dispatch, current)
            self.assertEqual(self.get_action("materiaEffects"), effects)
            self.assertEqual(self.get_action("quadraHitsLeft"), casts)
            self.assertEqual(m.read8(turns), i if self.later else 1)
        self.assertEqual(m.read32(s["g_EngineErrorCode"]), 0xFFFFFFFF)

    def test_mime_skips_another_mime(self):
        history = self.work_base + self.work.postExecAction
        self.mem.write_bytes(history, struct.pack("<4B2H", 3, 0, 1, 0x0C, 0, 0))
        self.mem.write_bytes(history + 8, struct.pack("<4B2H", 3, 1, 1, 2, 10, 0x20))
        self.call(self.sym["BattleActionMime"])
        self.assertEqual(self.queued_action(), (4, 0, 0, 0x42, 10, 0x20))
        self.assertEqual(self.queued_action(1)[0], 0xFF)
        self.assertEqual(self.mem.read16(self.work_base + self.work.party + self.party.mimeContexts), 0xFFFF)

    def test_cover_eligibility(self):
        entry = self.sym["g_BattleQueueTargets"]
        m = self.mem
        m.write16(self.battle + self.state.playerUnitMask, 3)
        m.write16(self.sym["g_BattleData"] + self.zone, 3)
        m.write8(self.actor + self.active_size + self.active.coverChance, 100)
        self.set_action(actorSlot=4, power=1)
        for status, magic, count, covered in ((4, 0, 1, False), (0, 4, 1, False), (0, 0, 2, False), (0, 0, 1, True)):
            m.write_bytes(entry, bytes([0, 4]))
            m.write32(self.first + self.unit_size + self.unit.status, status)
            self.set_action(targetCount=count, attackFlags=magic)
            self.call(self.sym["BattleResolveCover"], entry)
            self.assertEqual(m.read_bytes(entry, 2), bytes([1, 0] if covered else [0, 4]))

    def test_item_and_w_item_against_shield_and_resist(self):
        self.mem.write32(self.first + self.unit.status, 0x20100000)
        self.set_action(attackFlags=0x80, elements=1, statusChanges=4)  # Fire and Sleep
        for cmd, expected in ((4, 0), (0x17, 0x60)):
            self.set_action(queuedCmdIndex=cmd)
            self.call(self.sym["BattleCalcAffinityFlags"])
            self.assertEqual(self.get_action("affinityFlags"), expected)
        self.set_action(power=3)
        self.call(self.sym["BattleCalcAffinityFlags"])
        self.assertEqual(self.get_action("affinityFlags"), 0x40)  # damage still absorbed

    def test_status_protection_order(self):
        protect = self.sym["BattleGetStatusProtectionMask"]
        self.set_action(attackFlags=0x80)
        self.mem.write32(self.turn_base + self.turn.statusProtectionMask, 0x100)  # Haste also locks Slow
        self.mem.write32(self.first + self.unit.status, 0x10000000)  # Death Force
        self.assertEqual(self.call(protect, 0, 0, 0), 0x300)
        self.assertEqual(self.call(protect, 0, 1, 0), 0x200301)  # Death and Death Sentence
        self.assertEqual(self.call(protect, 0, 1, 1), 0x300)  # party revive
        self.set_action(attackFlags=0)
        self.assertEqual(self.call(protect, 0, 1, 0), 0)

    def test_absorbing_death_and_revive(self):
        m = self.mem
        m.write32(self.first + self.unit.maxHP, 450)
        m.write16(self.first + self.unit.maxMP, 33)
        self.set_action(affinityFlags=0x40, targetStatusChanges=1)
        self.call(self.sym["BattleResolveAffinityPreDamage"])
        self.assertEqual(self.get_action("affinityFlags"), 0x80)
        self.call(self.sym["BattleResolveAffinityPostDamage"])
        self.assertEqual(m.read32(self.first + self.unit.curHP), 450)
        self.assertEqual(m.read16(self.first + self.unit.curMP), 33)
        self.set_action(affinityFlags=0x40)
        m.write32(self.scratch + self.action.targetStatusChanges + 4, 1)
        self.call(self.sym["BattleResolveAffinityPreDamage"])
        self.assertEqual(self.get_action("affinityFlags"), 1)
        self.call(self.sym["BattleResolveAffinityPostDamage"])
        self.assertEqual(self.get_action("targetStatusChanges"), 1)

    def test_damage_rounding(self):
        self.set_action(attackPercent=98, attackFlags=0x2004)
        self.call(self.sym["BattleActionDeathblow"])
        self.assertEqual(self.get_action("attackPercent"), 32)
        self.assertEqual(self.get_action("attackFlags"), 4)
        self.set_action(targetStatus=0x10, targetCount=2, attackFlags=0)
        self.assertEqual(self.call(self.sym["BattleApplySadnessDamageReduction"], 9), 7)
        split = self.sym["BattleApplySplitModifier"]
        self.assertEqual(self.call(split, 9, 0), 6)
        self.assertEqual(self.call(split, 9, 1), 9)
        self.set_action(quadraHitsLeft=1)
        self.assertEqual(self.call(split, 9, 0), 4)
        self.assertEqual(self.call(split, 9, 1), 4)
        self.set_action(targetStatus=0x10000, powerBonusPercent=100)
        self.assertEqual(self.call(self.sym["BattleApplyBarrierModifier"], 9), 8)
        self.set_action(affinityFlags=0x10, damage=9, targetAttackPercent=9)
        self.call(self.sym["BattleResolveAffinityPreDamage"])
        self.assertEqual(self.get_action("targetAttackPercent"), 4)
        self.call(self.sym["BattleResolveAffinityPostDamage"])
        self.assertEqual(self.get_action("damage"), 5)

    def test_near_death_boundary(self):
        self.mem.write32(self.first + self.unit.maxHP, 100)
        for hp, expected in ((26, 40), (25, 80)):
            self.mem.write32(self.first + self.unit.curHP, hp)
            self.set_action(attackerStatus=0x200000, damage=10)
            self.call(self.sym["BattleApplyNearDeathDmgBonus"])
            self.assertEqual(self.get_action("damage"), expected)

    def test_steal_on_ninth_hit_remaining(self):
        # The target has no loot. A steal attempt queues "Nothing to steal"
        # even if the kernel message consists of just the text terminator.
        m, s = self.mem, self.sym
        m.write8(self.call(s["SysGetKernBattleTextPtr"], 0x31), 0xFF)
        self.set_action(actorSlot=4, statusChangeChance=255, attackFlags=0x110,
                        actionFlags=4, effectId=-1, statusChanges=4)
        for hits in (9, 8):
            self.set_action(multiHitsLeft=hits)
            m.write32(s["g_BattleActionQueueIndex"], 0)
            self.call(s["BattleMainDmgCalculation"], 4, 0)
            size = m.read32(s["g_BattleActionQueueIndex"])
            types = [m.read8(s["g_BattleActionQueue"] + 12 * i + 1) for i in range(size)]
            self.assertEqual(types.count(2), int(hits == 8 or self.version == "JP"))

    def test_frog_self_effect_animation(self):
        self.set_action(actorSlot=4, cmdIndex=2, attackerStatus=0x800, animId=0x34)
        self.call(self.sym["BattleQueueCurrentAction"], 0x10)
        animation = self.mem.read8(self.sym["g_BattleActionQueue"] + 5)
        self.assertEqual(animation, 0x34 if self.later else 0x1D)

    def test_quadra_reselects_in_first_jp(self):
        m, s = self.mem, self.sym
        data = offsets(self.version, "BattleData", "targetableMask unitPresentMask")
        for field in (data.targetableMask, data.unitPresentMask):
            m.write16(s["g_BattleData"] + field, 3)
        m.write_bytes(self.scratch + self.action.sequenceActions, b"\xff" * 8)
        # One attack, two possible targets, four casts. Observe the input to
        # each random choice without making assumptions about the RNG sequence.
        self.set_action(actorSlot=4, cmdIndex=2, queuedCmdIndex=2, sequenceLength=1,
                        initialTargetMask=3, allowedTargetsMask=3, targetFlags=3, actionFlags=0x200000,
                        attackFlags=0x110, quadraHitsLeft=4, statusChangeChance=255,
                        failReasonTextId=-1, effectId=-1, endTextId=-1)
        with patch.object(m, "write16", wraps=m.write16) as writes:
            self.call(s["BattleActionExecute"])
        source = s["g_BattlePassTargetMasks"] + 4 * 2
        casts = [value for (address, value), _ in writes.call_args_list if address == source]
        self.assertEqual(len(casts), 4)
        self.assertEqual(casts[0], 3)
        if self.version == "JP":
            self.assertEqual(casts, [3] * 4)
        else:
            self.assertIn(casts[1], (1, 2))
            self.assertEqual(casts[1:], [casts[1]] * 3)

    def test_opposed_status_pairs(self):
        self.set_action(actorSlot=4, statusChangeChance=255, attackFlags=0x110, effectId=-1)
        # Slow is replaced by Haste and vice versa. Opposite moods cancel.
        for before, inflict, after in ((0x100, 0x200, 0x200), (0x200, 0x100, 0x100),
                                       (0x10, 0x20, 0), (0x20, 0x10, 0)):
            self.mem.write32(self.first + self.unit.status, before)
            self.set_action(statusChanges=inflict)
            self.call(self.sym["BattleMainDmgCalculation"], 4, 0)
            self.assertEqual(self.mem.read32(self.first + self.unit.status), after)

    def test_reflect_last_charge(self):
        m, s = self.mem, self.sym
        reflect = 0x40000
        m.write32(self.first + self.unit.status, reflect)
        m.write8(self.turn_base + self.turn.reflectsLeft, 1)
        self.set_action(actorSlot=4, statusChangeChance=255, attackFlags=0x110, effectId=-1, statusChanges=4)
        for expected in (reflect, 0, 4):
            m.write16(s["g_BattleNextPassTargetMasks"], 0)
            self.call(s["BattleMainDmgCalculation"], 4, 0)
            self.assertEqual(m.read16(s["g_BattleNextPassTargetMasks"]), 0 if expected == 4 else 0x10)
            self.assertEqual(m.read32(self.first + self.unit.status), expected)
            self.assertEqual(m.read8(self.turn_base + self.turn.reflectsLeft), 0)

    def test_escape_counter_damage(self):
        bank, = measure("PREVIEWS", self.version, ["__builtin_offsetof(SaveWork, memory_bank_1)"])
        self.mem.write16(self.sym["Savemap"] + bank + 26, 258)
        self.set_action(characterLevel=5)
        self.call(self.sym["BattleSetDamageAsNumOfEscapes"])
        self.assertEqual(self.get_action("damage"), 258 if self.later else 1290)

    def test_mp_turbo_flags(self):
        m, s = self.mem, self.sym
        orb = s["g_MateriaData"]
        m.write_bytes(orb, b"\xff" * 8)
        m.write8(orb + self.orb.materiaAttributes, 3)
        spell = s["g_TempMagics"]
        m.write8(spell, 3)
        m.write8(spell + 4, 0x25)  # one star and two support flags
        self.call(s["SysAddPairMagicWithMpTurbo"], 2, 0, 0)
        self.assertEqual(m.read8(spell + 4), 0x65 if self.later else 0x60)

    def test_missing_score_caps_then_sums_weapon_ap(self):
        m, s = self.mem, self.sym
        member = 0x80160000
        m.write32(self.work_base + self.work.party + self.party.partyMember, member)
        for row in (self.save.materia_weapon, self.save.materia_armor):
            m.write_bytes(member + row, b"\xff" * 32)
        # 9,000 AP is capped to 6,000. The second orb takes the sum across
        # the 10,000 boundary. Armor adds no power but counts for Aire Tam Storm.
        m.write_bytes(s["g_MateriaData"], struct.pack("<4H", 10, 60, 0xFFFF, 0xFFFF))
        m.write32(member + self.save.materia_weapon, 9000 << 8)
        m.write32(member + self.save.materia_armor, 6000 << 8)
        self.set_action(basePower=32)
        for ap, expected in ((3999, 1), (4000, 3 if self.later else 2)):
            m.write32(member + self.save.materia_weapon + 4, ap << 8)
            self.call(s["BattleSetPowerFromWeaponMateriaAp"])
            self.assertEqual(self.get_action("power"), expected)
        if self.later:
            self.call(s["BattleSetDamageAsMateriaCount"])
            self.assertEqual(self.get_action("damage"), 3333)

    def test_animation_queue_overflow(self):
        m, s = self.mem, self.sym
        # Both allocators initialize a field outside the queue before reporting the error.
        for routine, table, index, length, offset, expected in (
            ("BattleActionQueueAlloc", "g_BattleActionQueue", "g_BattleActionQueueIndex", 64, 3, 0),
            ("BattleQueueTargetAlloc", "g_BattleQueueTargets", "g_BattleActionQueueTargIndex", 128, 3, 255),
        ):
            with self.subTest(routine=routine):
                end = s[table] + 12 * length
                m.write8(end + offset, 0x5A)
                m.write32(s[index], length)
                m.write32(s["g_EngineErrorCode"], -1)
                self.assertEqual(self.call(s[routine]), end)
                self.assertEqual(m.read8(end + offset), expected)
                self.assertEqual(m.read32(s[index]), length)
                self.assertEqual(m.read32(s["g_EngineErrorCode"]), 0x28)


class RetailRules(BattleRules):
    version = "USA"

    def test_inventory_validation(self):
        m = self.mem
        init = self.load_overlay("batini")
        inv, = measure("PREVIEWS", self.version, ["__builtin_offsetof(SaveWork, inventory)"])
        inventory = self.sym["Savemap"] + inv
        m.write_bytes(inventory, b"\xff" * 640)
        m.write16(inventory, 7)  # valid ID but zero count
        entry = init["g_BattleItemList"]
        m.write_bytes(entry, bytes(6))
        self.call(init["BattleInitItemList"])
        if self.version == "JP":
            self.assertEqual(m.read16(inventory), 0xFFFF)
            self.assertEqual(m.read_bytes(entry, 6), bytes(6))
            self.assertEqual(m.read32(self.sym["g_EngineErrorCode"]), 0x27)
        else:
            self.assertEqual(m.read16(inventory), 7)
            self.assertEqual(m.read16(entry), 7)

    def test_world_actor_round_trip(self):
        world = self.load_overlay("world")
        m = self.mem
        actor, saved = 0x80190000, 0x80191000
        m.write32(world["g_WorldSavedActors"], saved)
        m.write8(actor + 0x50, 3)  # Highwind uses slot three
        m.write_bytes(actor + 0x1C, struct.pack("<3i", 0x81234, -321, 0x40567))
        m.write16(actor + 0x40, 0xABC)
        self.call(world["SaveActorState"], actor)
        self.assertEqual(m.read32(saved + 24), 0xAB181234)
        self.assertEqual(m.read32(saved + 28), ((-321 & 0x3FFF) << 18) | 0x567)
        self.call(world["WorldRestoreEntityPosAndDirFromSavemap"], actor)
        for vector in (0x0C, 0x1C):
            self.assertEqual(m.read_bytes(actor + vector, 12), struct.pack("<3i", 0x1234, -321, 0x567))
        for angle in (0x3C, 0x40, 0x4C):
            self.assertEqual(m.read16(actor + angle), 0xAB0)

    def test_world_to_field_spawn(self):
        world = self.load_overlay("world")
        m = self.mem
        state = world["g_FieldState"]
        fields = offsets(self.version, "FieldState",
                         "eventCmdParam pcPosX pcPosY pcPosI pcDirection pcModelId characterLock modelCount")

        def enter(code):
            self.call(world["WorldSetFieldToLoad"], code)
            self.assertEqual(m.read32(world["g_WorldExitField"]), code)
            return tuple(m.read16(state + field) for field in
                         (fields.eventCmdParam, fields.pcPosX, fields.pcPosY, fields.pcPosI, fields.pcDirection))

        self.assertEqual(enter(0x301), (343, 1263, 1465, 79, 204) if self.later else (0,) * 5)
        self.assertEqual(enter(0x2100), (573, 20, -325 & 0xFFFF, 257, 136))
        # Run the next overlay on the same MAIN state, with a synthetic flat triangle.
        field = self.load_overlay("field")
        self.assertEqual(field["g_FieldState"], state)
        for offset in (fields.pcModelId, fields.characterLock, fields.modelCount):
            m.write8(state + offset, 0)
        mesh = 0x80180000
        m.write32(field["g_WalkmeshTriangles"], mesh)
        for i, (x, y) in enumerate(((0, -350), (80, -350), (0, -250))):
            m.write_bytes(mesh + (257 * 3 + i) * 8, struct.pack("<4h", x, y, 23, 0))
        self.call(field["FieldEntityInitPos"])
        entity = field["g_FieldEntity"]
        pos = offsets(self.version, "FieldEntity", "posX posY posZ posI")
        self.assertEqual(m.read16(entity + pos.posI), 257)
        for offset, value in ((pos.posX, 20), (pos.posY, -325), (pos.posZ, 23)):
            self.assertEqual(m.read32(entity + offset), (value << 12) & 0xFFFFFFFF)

    def test_world_zero_entrance_reads_past_table(self):
        world = self.load_overlay("world")
        # A non-field exit also calls this routine with zero. Index 510 is outside the entrance table.
        address = world["g_WorldEntrances"] + 510 * 12
        with patch.object(self.mem, "read16", wraps=self.mem.read16) as reads:
            self.call(world["WorldSetFieldToLoad"], 0)
            reads.assert_any_call(address + 6)


def load_tests(loader, tests, pattern):
    tests = loader.loadTestsFromTestCase(BattleRules)
    for version in BOOT:
        case = type(f"BattleRules_{version}", (RetailRules,), {"version": version})
        tests.addTests(loader.loadTestsFromTestCase(case))
    return tests


if __name__ == "__main__":
    unittest.main()
