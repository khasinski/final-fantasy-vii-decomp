"""Exercise the linked PS1 menus with synthetic equipment and inventory records.

Run after make verify-all and retail_link.py. SAMPLER has its own battle engine.
"""

import struct
import unittest
from types import SimpleNamespace

from check_layouts import measure
from retail import BOOT
from test_mechanics import LinkedGame, offsets


class Equipment(LinkedGame):
    version = "PREVIEWS"

    @classmethod
    def setUpClass(cls):
        version = cls.version
        cls.later = version not in ("PREVIEWS", "JP")
        cls.translated = cls.later and version != "JP_INT"
        cls.load_game("battle")
        cls.sym = cls.main | cls.entry["battle"]

        names = (
            "PAD_CIRCLE PAD_CROSS WIDGET_STATUS WIDGET_ITEM CURSOR_ACTION_W_ITEM CMD_W_ITEM "
            "TARGET_MASK_ALL BATTLE_TABLE_ITEM ITEM_CURSE_RING INV_TYPE_ACCESSORY_START "
            "MATERIA_PRE_EMPTIVE MATERIA_TYPE_MAGIC MATERIA_TYPE_SUPPORT MATERIA_SUPPORT_MP_TURBO "
            "ACCESSORY_NONE BATTLE_UNIT_NONE MATERIA_ID_START INV_TYPE_WEAPON_START "
            "ITEM_RESTRICT_SELL ITEM_RESTRICT_THROW ITEM_RESTRICT_BATTLE MAX_INVENTORY_COUNT NUM_ITEMS "
            "CURSOR_ACTION_ITEM CMD_ITEM CURSOR_ACTION_THROW CMD_THROW W_COMMAND_FIRST_PICK W_COMMAND_INACTIVE "
            "SLOT_GROWTH_LINK_LEFT SLOT_GROWTH_LINK_RIGHT NUM_MAGICS"
        ).split()
        cls.k = SimpleNamespace(**dict(zip(names, measure("PREVIEWS", version, names))))
        cls.cursor = offsets(version, "MenuTable", "row column rowOffset numTotalRows numTotalColumns")
        cls.action = offsets(version, "BattleCurrentAction", "relativeActionIndex")
        cls.item = offsets(version, "ItemRecord", "conditionSubmenu restrictionMask targetFlags")
        cls.save = offsets(version, "SaveWork", "party partyID memory_bank_1")
        cls.member = offsets(version, "SavePartyMember",
                             "strength strength_bonus vitality spirit luck accessory "
                             "hp_base mp_base hp_max mp_max curHP curMP materia_weapon materia_armor")
        cls.active = offsets(version, "ActiveCharacterData",
                             "strength vitality luck physAttack physDefence magDefence physicalAttackStatuses "
                             "immuneStatuses maxHp maxMp enabledMagic encounterUpRate encounterDownRate")
        cls.weapon = offsets(version, "WeaponRecord", "attack statusAttack statBonusValue materiaSlot")
        cls.armor = offsets(version, "ArmorRecord", "defense magicDefense statusDefense statBonusId statBonusValue")
        cls.orb = offsets(version, "MateriaData", "equipEffect materiaType materiaAttributes")
        cls.menu_size, cls.stack_size, cls.item_size, cls.party_size, cls.orb_size, cls.actor_size, cls.reach = measure(
            "PREVIEWS", version, [
                "sizeof(MenuTable)", "sizeof(BattleItemEntry)", "sizeof(ItemRecord)", "sizeof(SavePartyMember)",
                "sizeof(MateriaData)", "sizeof(ActiveCharacterData)",
                "__builtin_offsetof(BattleData, longRangeTargetMask)",
            ])

    def setUp(self):
        super().setUp()
        m, s = self.mem, self.sym
        self.inventory = s["g_BattleItemList"]
        m.write_bytes(self.inventory, struct.pack("<H4B", 0xFFFF, 0, 0, 0, 0) * self.k.MAX_INVENTORY_COUNT)
        self.call(s["BattleResetReservedItems"])
        m.write32(s["g_CurrentAction"], 0x1F800000)
        self.table = s["g_BattleMenuTables"] + self.k.BATTLE_TABLE_ITEM * self.menu_size
        self.party = s["Savemap"] + self.save.partyID
        m.write_bytes(self.party, bytes([0, 0xFF, 0xFF]))

    def stack(self, index):
        return self.inventory + index * self.stack_size

    def stock(self, index, item, count, restrictions=0):
        self.mem.write_bytes(self.stack(index), struct.pack("<H4B", item, count, 1, restrictions, 0))

    def read_stack(self, index):
        return struct.unpack("<HB", self.mem.read_bytes(self.stack(index), 3))

    def start_menu(self, action, command):
        m, s, k = self.mem, self.sym, self.k
        self.silence(s["AkaoDispatchCommand"])
        m.write8(s["g_BattleItemMenuRowCount"], 4)
        m.write8(s["g_BattleMenuCursorAction"], action)
        m.write8(s["g_BattleMenuCommandId"], command)
        m.write8(s["g_WCommandStep"], k.W_COMMAND_FIRST_PICK if command == k.CMD_W_ITEM else k.W_COMMAND_INACTIVE)
        m.write16(s["g_BattleMenuModalWidgetId"], k.WIDGET_ITEM)
        m.write8(s["g_BattleTargetMaskType"], k.TARGET_MASK_ALL)
        m.write16(s["g_BattleData"] + self.reach, 1)
        self.call(s["BattleMenuItemInit"])

    def start_w_item(self):
        self.start_menu(self.k.CURSOR_ACTION_W_ITEM, self.k.CMD_W_ITEM)

    def pick(self, index, *, disabled=False):
        m, s, k = self.mem, self.sym, self.k
        self.assertEqual(m.read16(s["g_BattleMenuModalWidgetId"]), k.WIDGET_ITEM)
        item_id, _ = self.read_stack(index)
        if item_id < k.NUM_ITEMS:
            m.write8(s["g_ItemTable"] + item_id * self.item_size + self.item.conditionSubmenu, 0xFF)
        columns = m.read16(self.table + self.cursor.numTotalColumns)
        row, column = divmod(index, columns)
        m.write8(self.table + self.cursor.column, column)
        m.write8(self.table + self.cursor.row, row % 3)
        m.write16(self.table + self.cursor.rowOffset, row - row % 3)
        m.write32(s["g_BattleMenuInputLocked"], 0)
        m.write16(s["g_Pad0KeysRepeat"], k.PAD_CIRCLE)
        self.call(s["BattleMenuItemUpdate"])
        if disabled:
            self.assertEqual(m.read16(s["g_BattleMenuModalWidgetId"]), k.WIDGET_ITEM)
            return
        self.assertEqual(m.read16(s["g_BattleMenuModalWidgetId"]), k.WIDGET_STATUS)
        self.assertEqual(m.read16(s["g_BattleMenuListIndex"]), index)

    def target(self, button):
        self.mem.write16(self.sym["g_Pad0KeysRepeat"], button)
        self.call(self.sym["BattleMenuUpdate"])

    def test_item_target_cancel_and_confirm(self):
        m, s, k = self.mem, self.sym, self.k
        self.stock(4, 7, 2, k.ITEM_RESTRICT_THROW)
        self.stock(5, 8, 1, k.ITEM_RESTRICT_BATTLE)
        self.start_menu(k.CURSOR_ACTION_ITEM, k.CMD_ITEM)
        self.pick(5, disabled=True)
        self.pick(4)
        self.target(k.PAD_CROSS)
        self.assertEqual(self.read_stack(4), (7, 2))
        self.assertEqual(m.read32(s["g_BattlePendingActionWriteIdx"]), 0)
        self.pick(4)
        self.target(k.PAD_CIRCLE)
        self.assertEqual(self.read_stack(4), (7, 1))
        self.assertEqual(m.read32(s["g_BattlePendingActionWriteIdx"]), 1)
        self.assertEqual(m.read_bytes(s["g_BattleReservedItems"], 4), struct.pack("<hh", 0, 7))

    def test_throw_uses_its_own_restriction_bit(self):
        k = self.k
        weapon = k.INV_TYPE_WEAPON_START
        self.stock(4, weapon, 1, k.ITEM_RESTRICT_THROW)
        self.stock(5, weapon + 1, 1, k.ITEM_RESTRICT_BATTLE)
        self.start_menu(k.CURSOR_ACTION_THROW, k.CMD_THROW)
        self.pick(4, disabled=True)
        self.pick(5)
        self.target(k.PAD_CIRCLE)
        self.assertEqual(self.read_stack(4), (weapon, 1))
        self.assertEqual(self.read_stack(5), (0xFFFF, 0))
        self.assertEqual(self.mem.read_bytes(self.sym["g_BattleReservedItems"], 4), struct.pack("<hh", 0, weapon + 1))

    def test_inventory_change_preempts_confirmation(self):
        m, s, k = self.mem, self.sym, self.k
        self.stock(1, 7, 2)
        self.start_menu(k.CURSOR_ACTION_ITEM, k.CMD_ITEM)
        self.pick(1)
        self.receive(7)
        self.target(k.PAD_CIRCLE)
        self.assertEqual(m.read16(s["g_BattleMenuModalWidgetId"]), k.WIDGET_ITEM)
        self.assertEqual(m.read32(s["g_BattlePendingActionWriteIdx"]), 0)
        self.assertEqual(self.read_stack(1), (7, 3))

    def test_w_item_cancel_twice(self):
        self.stock(5, 7, 1)
        self.stock(6, 8, 2)
        self.start_w_item()
        self.pick(5)
        self.target(self.k.PAD_CIRCLE)
        self.assertEqual(self.read_stack(5), (0xFFFF, 0))
        for count in (1, 2):
            self.pick(6)
            self.target(self.k.PAD_CROSS)
            self.assertEqual(self.read_stack(5), (7, count) if self.later else (0xFFFF, 0))
            self.assertEqual(self.read_stack(6), (8, 2))
            self.assertEqual(self.mem.read8(self.sym["g_WCommandStep"]), 2)
            self.assertEqual(self.mem.read32(self.sym["g_BattlePendingActionWriteIdx"]), 0)

    def test_w_item_commit_and_interrupt(self):
        m, s = self.mem, self.sym
        self.stock(2, 7, 3)
        self.start_w_item()
        for i in (0, 1):
            self.pick(2)
            self.target(self.k.PAD_CIRCLE)
            self.assertEqual(m.read32(s["g_BattlePendingActionWriteIdx"]), 2 * i)
        self.assertEqual(self.read_stack(2), (7, 1))
        self.assertEqual(m.read_bytes(s["g_BattleReservedItems"], 8), struct.pack("<4h", 0, 7, 0, 7))
        # One use runs, the other is canceled. Only the unused copy comes back.
        m.write32(0x1F800000 + self.action.relativeActionIndex, 7)
        self.call(s["BattleActionUseItem"])
        self.call(s["BattleReleaseUnitReservedItems"], 0)
        self.assertEqual(self.read_stack(2), (7, 1))
        self.call(s["BattleProcessIncomingItems"])
        self.assertEqual(self.read_stack(2), (7, 2))

    def test_w_item_with_one_pending_slot_left(self):
        # A forced queue boundary. Both stacks empty before the second enqueue fails.
        m, s = self.mem, self.sym
        self.stock(0, 7, 1)
        self.stock(1, 8, 1)
        self.start_w_item()
        m.write32(s["g_BattlePendingActionWriteIdx"], 14)
        for index in (0, 1):
            self.pick(index)
            self.target(self.k.PAD_CIRCLE)
            self.assertEqual(self.read_stack(index), (0xFFFF, 0))
        self.assertEqual(m.read32(s["g_BattlePendingActionWriteIdx"]), 15)
        self.call(s["BattleReleaseUnitReservedItems"], 0)
        self.call(s["BattleProcessIncomingItems"])
        self.assertEqual(self.read_stack(0), (7, 1))
        self.assertEqual(self.read_stack(1), (0xFFFF, 0))

    def test_item_menu_columns(self):
        self.start_w_item()
        columns = 1 if self.translated else 2
        self.assertEqual(self.mem.read16(self.table + self.cursor.numTotalColumns), columns)
        self.assertEqual(self.mem.read16(self.table + self.cursor.numTotalRows), 8 // columns)

    def receive(self, *item_ids):
        for item_id in item_ids:
            self.call(self.sym["BattleReceiveItem"], 0, item_id)
        self.call(self.sym["BattleReleaseUnitReservedItems"], self.k.BATTLE_UNIT_NONE)
        self.call(self.sym["BattleProcessIncomingItems"])

    def test_w_item_refund_follows_slot(self):
        self.stock(0, 7, 1)
        self.stock(1, 8, 2)
        self.start_w_item()
        self.pick(0)
        self.target(self.k.PAD_CIRCLE)
        self.receive(9)  # fills the slot emptied by the first pick
        self.assertEqual(self.read_stack(0), (9, 1))
        self.call(self.sym["BattleMenuItemUpdate"])  # consume the dirty-list notification
        self.pick(1)
        self.target(self.k.PAD_CROSS)
        self.assertEqual(self.read_stack(0), (9, 2 if self.later else 1))

    def test_w_item_refund_cap(self):
        self.stock(0, 7, 99)
        self.stock(1, 8, 1)
        self.start_w_item()
        self.pick(0)
        self.target(self.k.PAD_CIRCLE)
        for _ in range(2):
            self.pick(1)
            self.target(self.k.PAD_CROSS)
        self.assertEqual(self.read_stack(0), (7, 99 if self.later else 98))

    def test_full_stack_beats_earlier_empty_slot(self):
        self.stock(4, 7, 98)
        self.receive(7, 7, self.k.MATERIA_ID_START)
        self.assertEqual(self.read_stack(4), (7, 99))
        self.assertEqual(self.read_stack(0), (0xFFFF, 0))

    def test_incoming_item_rows_and_flags(self):
        m, s = self.mem, self.sym
        for index in range(6):
            self.stock(index, 1, 1)
        m.write8(s["g_BattleItemMenuRowCount"], 3)
        record = s["g_ItemTable"] + 7 * self.item_size
        m.write8(record + self.item.targetFlags, 0x13)
        m.write16(record + self.item.restrictionMask, 0xFF)
        self.receive(7)
        self.assertEqual(m.read_bytes(self.stack(6), 5), bytes([7, 0, 1, 0x13, 0x0B]))
        # The seventh item starts a fourth row but does not extend the list yet.
        self.assertEqual(m.read8(s["g_BattleItemMenuRowCount"]), 3)
        self.receive(8)
        self.assertEqual(m.read8(s["g_BattleItemMenuRowCount"]), 4)

    def test_full_return_ring_looks_empty(self):
        self.receive(*range(16))
        self.assertEqual(self.mem.read32(self.sym["g_BattleIncomingItemWriteIdx"]), 0)
        self.assertEqual(self.read_stack(0), (0xFFFF, 0))
        self.receive(7)
        self.assertEqual(self.read_stack(0), (7, 1))

    def test_throw_checks_restrictions_before_removal(self):
        weapon = self.k.INV_TYPE_WEAPON_START
        self.stock(0, weapon, 1, self.k.ITEM_RESTRICT_THROW)
        self.stock(1, weapon, 2)
        self.assertEqual(self.call(self.sym["BattlePickRandomThrowItem"]), weapon)
        # The queued event carries only an ID. Removal stops at the first matching stack.
        self.call(self.sym["BattleSearchAndRemoveItemFromSlot"], 0, weapon)
        self.assertEqual(self.read_stack(0), (weapon, 1))
        self.assertEqual(self.read_stack(1), (weapon, 2))
        self.stock(0, weapon, 1)
        self.call(self.sym["BattleSearchAndRemoveItemFromSlot"], 0, weapon)
        self.assertEqual(self.read_stack(0), (0xFFFF, 0))

    def test_theft_weights_slots_equally(self):
        frame = offsets(self.version, "BattleWork", "frameRnd")
        self.stock(0, 2, 99)
        self.stock(1, 3, 5, self.k.ITEM_RESTRICT_SELL)
        self.stock(2, 4, 1, self.k.ITEM_RESTRICT_THROW)
        self.mem.write16(self.sym["g_BattleWork"] + frame.frameRnd, 3)
        self.call(self.sym["BattleUnitStealRndPartyItem"], 4, 0)
        self.assertEqual(self.read_stack(0), (2, 99))
        self.assertEqual(self.read_stack(1), (3, 5))
        self.assertEqual(self.read_stack(2), (0xFFFF, 0))

    def make_member(self, slot, char_id):
        # The party slot selects the live stats, the character ID selects the save record.
        m = self.mem
        m.write8(self.party + slot, char_id)
        member = self.sym["Savemap"] + self.save.party + char_id * self.party_size
        m.write8(member + self.member.accessory, self.k.ACCESSORY_NONE)
        for row in (self.member.materia_weapon, self.member.materia_armor):
            m.write_bytes(member + row, b"\xff" * 32)
        m.write16(member + self.member.hp_base, 501)
        m.write16(member + self.member.mp_base, 101)
        m.write16(member + self.member.curHP, 500)
        m.write16(member + self.member.curMP, 100)
        return member, self.sym["g_ActiveCharacters"] + slot * self.actor_size

    def materia(self, index, kind, attributes, effect=0xFF):
        record = self.sym["g_MateriaData"] + index * self.orb_size
        self.mem.write_bytes(record, b"\xff" * 8)
        self.mem.write8(record + self.orb.equipEffect, effect)
        self.mem.write8(record + self.orb.materiaType, kind)
        self.mem.write_bytes(record + self.orb.materiaAttributes, bytes(attributes))
        return record

    def build_member(self, slot):
        self.call(self.sym["SysInitPlayerStatFromEquip"], slot)
        self.call(self.sym["SysInitPlayerStatFromMateria"], slot)

    def test_equipment_then_percentage_then_points(self):
        m, s = self.mem, self.sym
        member, actor = self.make_member(1, 3)
        m.write8(member + self.member.strength, 31)
        m.write8(member + self.member.strength_bonus, 2)
        m.write8(member + self.member.vitality, 20)
        m.write8(member + self.member.spirit, 12)
        m.write8(s["g_WeaponTable"] + self.weapon.attack, 17)
        m.write8(s["g_WeaponTable"] + self.weapon.statBonusValue, 4)
        m.write8(s["g_ArmorTable"] + self.armor.defense, 19)
        m.write8(s["g_ArmorTable"] + self.armor.magicDefense, 29)
        m.write8(s["g_ArmorTable"] + self.armor.statBonusId, 1)
        m.write8(s["g_ArmorTable"] + self.armor.statBonusValue, 3)
        self.materia(0, 0x20, [0, 50], effect=1)  # Strength +50%, then -2 points
        m.write32(member + self.member.materia_weapon, 0)
        self.build_member(1)
        self.assertEqual(m.read8(actor + self.active.strength), 53)  # 37 + 18 - 2
        self.assertEqual(m.read16(actor + self.active.physAttack), 70)
        self.assertEqual(m.read16(actor + self.active.physDefence), 41)  # 19 + 20 + 3 - 1
        self.assertEqual(m.read16(actor + self.active.magDefence), 13)
        self.assertEqual(m.read16(actor + self.active.maxHp), 476)  # 501 - trunc(501 * 0.05)
        self.assertEqual(m.read16(member + self.member.curHP), 476)
        self.assertEqual(m.read16(member + self.member.mp_max), 106)

    def test_curse_ring_and_stat_limits(self):
        m = self.mem
        member, actor = self.make_member(0, 0)
        m.write8(member + self.member.accessory, self.k.ITEM_CURSE_RING - self.k.INV_TYPE_ACCESSORY_START)
        m.write8(member + self.member.strength, 250)
        m.write8(member + self.member.luck, 8)
        self.materia(0, 0, [0], effect=1)
        m.write32(member + self.member.materia_armor, 0)
        self.build_member(0)
        self.assertEqual(m.read8(actor + self.active.strength), 253)  # equipment capped before materia
        self.assertEqual(m.read8(actor + self.active.luck), 18)

    def test_hp_mp_swap_and_removal(self):
        m = self.mem
        member, actor = self.make_member(0, 0)
        m.write16(member + self.member.hp_base, 5000)
        m.write16(member + self.member.mp_base, 4)
        self.materia(0, 0, [0x62])
        m.write32(member + self.member.materia_armor, 0)
        self.build_member(0)
        self.assertEqual(m.read16(actor + self.active.maxHp), 10)
        self.assertEqual(m.read16(actor + self.active.maxMp), 5000)
        self.assertEqual(m.read16(member + self.member.curHP), 10)
        m.write32(member + self.member.materia_armor, 0xFFFFFFFF)
        self.build_member(0)
        self.assertEqual(m.read16(member + self.member.hp_max), 5000)
        self.assertEqual(m.read16(member + self.member.curHP), 10)
        self.assertEqual(m.read16(member + self.member.mp_max), 10)


    def test_mp_turbo_adds_one_even_for_exact_multiples(self):
        m, s, k = self.mem, self.sym, self.k
        member, actor = self.make_member(0, 0)
        # One linked pair, one unlocked spell in the first column of the second row.
        pair = bytes([k.SLOT_GROWTH_LINK_LEFT, k.SLOT_GROWTH_LINK_RIGHT])
        m.write_bytes(s["g_WeaponTable"] + self.weapon.materiaSlot, pair)
        self.materia(0, k.MATERIA_TYPE_SUPPORT, [k.MATERIA_SUPPORT_MP_TURBO])
        self.materia(1, k.MATERIA_TYPE_MAGIC, [3])
        m.write_bytes(member + self.member.materia_weapon, struct.pack("<II", 0, 1))
        m.write_bytes(s["g_MagicSortPlaces"], bytes((i // 18) * 32 + i % 18 for i in range(k.NUM_MAGICS)))
        size, cost = measure("PREVIEWS", self.version, ["sizeof(AttackData)", "__builtin_offsetof(AttackData, mpCost)"])
        spell = actor + self.active.enabledMagic
        for base, expected in [(0, 1), (10, 12), (19, 21), (250, 255)]:
            m.write16(s["g_AttackTable"] + 3 * size + cost, base)
            self.build_member(0)
            self.assertEqual(m.read8(spell), 3)
            self.assertEqual(m.read8(spell + 1), expected, base)

    def test_materia_panel_keeps_equipped_bonuses(self):
        m, s = self.mem, self.sym
        panel = 0x80160000
        bonus = panel + offsets(self.version, "MateriaInfo", "statBonus").statBonus
        m.write32(s["g_MateriaInfo"], panel)
        m.write8(s["g_MateriaInfoMode"], 1)
        points = struct.pack("<6h", *range(1, 7))
        percentages = struct.pack("<12h", *range(1, 13))
        m.write_bytes(s["g_StatBonuses"], points)
        m.write_bytes(s["g_StatPercents"], percentages)
        for effect, expected in [(1, (-2, -1, 2, 1, 0, 0, -5, 5)), (0xFF, (0,) * 8)]:
            self.materia(0, 0, [0], effect)
            self.call(s["SysParseMateriaEquip"], 0)
            self.assertEqual(struct.unpack("<8h", m.read_bytes(bonus, 16)), expected)
            self.assertEqual(m.read_bytes(s["g_StatBonuses"], 12), points)
            self.assertEqual(m.read_bytes(s["g_StatPercents"], 24), percentages)

    def test_only_positive_stat_bonuses_wrap(self):
        # Deliberately inject a total larger than a byte before the final clamp.
        m, s = self.mem, self.sym
        _, actor = self.make_member(0, 0)
        m.write32(s["s_Character"], actor)
        m.write16(s["g_StatBonuses"], 0x105)
        m.write16(s["g_StatBonuses"] + 2, -5)
        stats = offsets(self.version, "CurrentCharStats", "strength vitality")
        m.write16(s["g_TempStats"] + stats.strength, 20)
        m.write16(s["g_TempStats"] + stats.vitality, 20)
        self.call(s["SysCopyBoostedStatToUnitStructure"])
        self.assertEqual(m.read8(actor + self.active.strength), 25 if self.later else 255)
        self.assertEqual(m.read8(actor + self.active.vitality), 15)

    def test_encounter_rate_zero_and_underflow(self):
        m, s = self.mem, self.sym
        _, actor = self.make_member(0, 0)
        for up, down, expected in [(0, 16, 0), (0, 17, 2), (20, 0, 32)]:
            m.write8(actor + self.active.encounterUpRate, up)
            m.write8(actor + self.active.encounterDownRate, down)
            self.call(s["SysCalcTotalLureGilPreempVal"])
            self.assertEqual(m.read8(s["g_EncounterRate"]), expected)

    def test_underwater_preserves_other_field_flags(self):
        m, s = self.mem, self.sym
        member, _ = self.make_member(0, 0)
        flags = s["Savemap"] + self.save.memory_bank_1 + 0x7A
        m.write8(flags, 0x41)
        self.materia(0, 0, [0x0C])
        for orb, expected in [(0, 0xC1 if self.later else 0x41), (0xFFFFFFFF, 0x41)]:
            m.write32(member + self.member.materia_weapon, orb)
            self.build_member(0)
            self.call(s["SysCalcTotalLureGilPreempVal"])
            self.assertEqual(m.read8(flags), expected)

    def test_preemptive_mastery_depends_on_last_character_built(self):
        m, s = self.mem, self.sym
        member, _ = self.make_member(0, 0)
        self.make_member(1, 1)
        orb = self.k.MATERIA_PRE_EMPTIVE
        record = self.materia(orb, 0x21, [3, 10, 20, 30, 40, 50])
        m.write_bytes(record, struct.pack("<4H", 1, 2, 3, 4))
        m.write32(member + self.member.materia_weapon, (400 << 8) | orb)
        self.build_member(1)
        for slot, expected in [(0, 66 | 0x80), (1, 66)]:
            self.build_member(slot)
            self.call(s["SysCalcTotalLureGilPreempVal"])
            self.assertEqual(m.read8(s["g_PreemptiveRate"]), expected)

    def test_status_ids_use_low_five_shift_bits(self):
        m, s = self.mem, self.sym
        _, actor = self.make_member(0, 0)
        for status, bit in [(32, 1), (63, 0x80000000), (64, 1), (65, 0)]:
            m.write8(s["g_WeaponTable"] + self.weapon.statusAttack, status)
            m.write8(s["g_ArmorTable"] + self.armor.statusDefense, status)
            self.call(s["SysInitPlayerStatFromEquip"], 0)
            self.assertEqual(m.read32(actor + self.active.physicalAttackStatuses), bit)
            self.assertEqual(m.read32(actor + self.active.immuneStatuses), bit)


def load_tests(loader, tests, pattern):
    suite = loader.loadTestsFromTestCase(Equipment)
    for version in BOOT:
        case = type(f"Equipment_{version}", (Equipment,), {"version": version})
        suite.addTests(loader.loadTestsFromTestCase(case))
    return suite


if __name__ == "__main__":
    unittest.main()
