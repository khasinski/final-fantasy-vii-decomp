"""Regression cases for the game header annotations. Run from the repository root."""

import unittest

from check_layouts import RELEASES, TYPES, annotate, annotated_headers, declarations, measure, shared_values


class Layouts(unittest.TestCase):
    def test_bsx_word_copies(self):
        expected = {
            "sizeof(FieldModelPart)": 8 * 4,
            "__builtin_offsetof(FieldModelPart, data)": 6 * 4,
            "sizeof(FieldModelAnimation)": 4 * 4,
            "__builtin_offsetof(FieldModelAnimation, data)": 3 * 4,
        }
        self.assertEqual(shared_values("PREVIEWS", list(expected)), expected)

    def test_battle_task_arrays(self):
        expected = {
            "sizeof(BattleEffectSlot)": 32,
            "sizeof(BattleDetachedSlot)": 32,
            "sizeof(g_BattleEffectSlots)": 100 * 32,
            "sizeof(g_BattleDetachedSlots)": 60 * 32,
            "__builtin_offsetof(BattleEffectSlot, base.id)": 0,
            "__builtin_offsetof(BattleEffectSlot, base.state)": 2,
            "__builtin_offsetof(BattleDetachedSlot, base.id)": 0,
            "__builtin_offsetof(BattleDetachedSlot, base.state)": 2,
        }
        for demo in TYPES:
            self.assertEqual(shared_values(demo, list(expected)), expected)

    def test_committed_annotations(self):
        for demo in TYPES:
            for path, expected in annotated_headers(demo).items():
                with self.subTest(path=path):
                    self.assertEqual(path.read_text(), expected)

    def test_demo_records_and_pointers(self):
        expressions = [
            "sizeof(BattleUnit)",
            "__builtin_offsetof(BattleUnit, curHP)",
            "sizeof(BattleState)",
            "__builtin_offsetof(SaveWork, gil)",
        ]
        self.assertEqual(measure("SAMPLER", "SAMPLER", expressions), [0x3C, 4, 0x4A0, 0xA44])
        expressions.extend(["sizeof(BattleCurrentAction)", "__builtin_offsetof(BattleScriptVm, stack)"])
        self.assertEqual(measure("PREVIEWS", "PREVIEWS", expressions), [0x68, 0x2C, 0x94C, 0xB7C, 0x264, 0x7C])

    def test_battle_scratch_and_masks(self):
        # The VM and the damage code interpret the same bytes differently.
        expected = {
            "sizeof(BattleScratch)": 0x27C,
            "__builtin_offsetof(BattleScratch, action.attackFlags)": 0x6C,
            "__builtin_offsetof(BattleScratch, script.operandValues[1][6])": 0x6C,
            "sizeof(BattleAffinityMasks)": 0x40,
            "__builtin_offsetof(BattleAffinityMasks, byType.statuses)": 0x20,
            "sizeof(BattleTargetMask)": 2,
            "sizeof(ActiveCharEnabledCounter)": 3,
            "sizeof(BattleActionEntry)": 8,
        }
        self.assertEqual(shared_values("PREVIEWS", list(expected)), expected)

    def test_action_and_spell_layouts(self):
        expected = {
            "sizeof(g_BattlePendingActions)": 16 * 8,
            "sizeof(((BattleWork*)0)->actionQueue)": 64 * 8,
            "sizeof(((BattleWork*)0)->delayedActions)": 10 * 8,
            "sizeof(((BattleWork*)0)->nextOrderToExecute)": 7,
            "sizeof(((BattleWork*)0)->nextOrderToAssign)": 7,
            "__builtin_offsetof(BattleActionEntry, orderInPriority)": 1,
            "__builtin_offsetof(BattleActionEntry, unitSlot)": 2,
            "__builtin_offsetof(BattleActionEntry, cmdIndex)": 3,
            "__builtin_offsetof(BattleActionEntry, attackIndex)": 4,
            "__builtin_offsetof(BattleActionEntry, targetMask)": 6,
            "sizeof(BattleCallbackEvent)": 4,
            "sizeof(ActiveCharCommandMenu)": 6,
            "__builtin_offsetof(MagicRecord, allAttacksLeft)": 2,
            "__builtin_offsetof(MagicRecord, quadraAttacksLeft)": 4,
            "__builtin_offsetof(MagicRecord, menuOptionFlags)": 6,
            "__builtin_offsetof(BattleCurrentAction, enabledMagicIndex)": 0x14,
        }
        self.assertEqual(shared_values("PREVIEWS", list(expected)), expected)

    def test_equipment_and_item_layouts(self):
        expected = {
            "sizeof(ActiveCharacterData)": 0x440,
            "sizeof(CurrentCharStats)": 0x1C,
            "sizeof(MagicRecord)": 8,
            "sizeof(MateriaEquipEffect)": 16,
            "__builtin_offsetof(MateriaEquipEffect, hpPercent)": 12,
            "__builtin_offsetof(MateriaEquipEffect, mpPercent)": 14,
            "sizeof(((MateriaInfo*)0)->statBonus)": 16,
            "MATERIA_PANEL_HP": 6,
            "MATERIA_PANEL_MP": 7,
            "STAT_HP": 8,
            "STAT_MP": 9,
            "sizeof(BattleReservedItem)": 4,
            "__builtin_offsetof(BattleReservedItem, itemId)": 2,
        }
        self.assertEqual(shared_values("PREVIEWS", list(expected)), expected)

    def test_world_save_and_entrance(self):
        expected = {
            "sizeof(WorldMapSave)": 0x4C,
            "sizeof(WorldSavedActor)": 8,
            "sizeof(WorldSavedFlag)": 4,
            "__builtin_offsetof(WorldMapSave, actors)": 4,
            "__builtin_offsetof(WorldMapSave, snowFlags)": 0x34,
            "__builtin_offsetof(WorldMapSave, camera)": 0x44,
            "__builtin_offsetof(WorldMapSave, chocoboRating)": 0x48,
            "__builtin_offsetof(WorldMapSave, checksum)": 0x4B,
            "BANK4_LAST_WORLD_BATTLE + sizeof(WorldMapSave)": 0x100,
            "sizeof(WorldEntrance)": 12,
            "__builtin_offsetof(WorldEntrance, triangle)": 4,
            "__builtin_offsetof(WorldEntrance, fieldId)": 6,
            "__builtin_offsetof(WorldEntrance, directions)": 8,
            "WORLD_ENTRANCE_INDEX(WORLD_ENTRANCE_CODE(33, 0))": 64,
            "WORLD_ENTRANCE_INDEX(WORLD_ENTRANCE_CODE(3, 1))": 5,
        }
        for version in RELEASES:
            with self.subTest(version=version):
                values = measure("PREVIEWS", version, list(expected), header="src/retail/world/world_savemap.h")
                self.assertEqual(dict(zip(expected, values)), expected)

    def test_limit_counters_end_before_hp(self):
        expressions = [
            f"__builtin_offsetof(SavePartyMember, limitUseCount[{i}])" for i in range(3)
        ]
        expressions.extend(["__builtin_offsetof(SavePartyMember, curHP)", "sizeof(SavePartyMember)"])
        self.assertEqual(measure("PREVIEWS", "PREVIEWS", expressions), [0x26, 0x28, 0x2A, 0x2C, 0x84])

    def test_profile_dependent_layout_rejected(self):
        # The localized names of the attacks and enemies shift the AI script.
        with self.assertRaisesRegex(ValueError, "formationAI.*varies across profiles"):
            shared_values("PREVIEWS", ["__builtin_offsetof(SceneContainer, formationAI)"])

    def test_offsets_and_size_corrected_without_changing_prose(self):
        lines = [
            "typedef struct Unit {",
            "    /* 0x0F */ u8 status; // unchanged",
            "    // Work area",
            "    volatile u32 work[2][4];",
            "} Unit;   // size:0x10",
        ]
        for _ in range(2):
            (decl,) = declarations(lines, {"Unit"})
            self.assertEqual(decl.members, {1: "status", 3: "work"})
            annotate(lines, decl.closing, decl.expressions(), {
                "__builtin_offsetof(Unit, status)": 0,
                "__builtin_offsetof(Unit, work)": 4,
                "sizeof(Unit)": 0x24,
            })
            self.assertEqual(lines[1], "    /* 0x00 */ u8 status; // unchanged")
            self.assertEqual(lines[2], "    // Work area")
            self.assertEqual(lines[3], "    /* 0x04 */ volatile u32 work[2][4];")
            self.assertEqual(lines[4], "} Unit;   // size:0x24")

    def test_enum_gaps_and_signed_values(self):
        expressions = ["SCRIPT_OP_NOT", "SCRIPT_OP_EQ", "ACTION_EFFECT_POWER_FROM_AP"]
        self.assertEqual(measure("PREVIEWS", "PREVIEWS", expressions), [0x37, 0x40, 0x20])
        self.assertEqual(measure("SAMPLER", "SAMPLER", ["QUEUE_ENTRY_END", "QUEUE_ENTRY_FADE_OUT"]), [-1, 0])

    def test_unsupported_members_rejected(self):
        for line in ["    u8 x, y;", "#ifdef RETAIL_JP", "    u8 attr : 4;", "    union {"]:
            with self.subTest(line=line), self.assertRaisesRegex(ValueError, "unsupported declaration"):
                list(declarations(["typedef struct {", line, "} Unit;"], {"Unit"}))


if __name__ == "__main__":
    unittest.main()
