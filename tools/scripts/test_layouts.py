"""Regression cases for the game header annotations. Run from the repository root."""

import unittest

from check_layouts import TYPES, annotate, annotated_headers, declarations, measure, shared_values


class Layouts(unittest.TestCase):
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
