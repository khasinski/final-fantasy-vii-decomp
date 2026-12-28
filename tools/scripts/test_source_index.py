"""Source navigation across split demo modules, wrappers and shared effects."""

import unittest
from pathlib import Path

from source_index import BOOT, catalogue, dependency, included_prototypes, prototypes, symbols


class SourceIndex(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = catalogue()

    def test_headers_are_distinct(self):
        rows = [r for r in self.data["symbols"] if r[0] == "BattleUnit.curHP"]
        self.assertEqual(len(rows), 2)
        for _, _, path, line, excerpt in rows:
            self.assertIn("0x04" if "SAMPLER" in path else "0x2C", excerpt)
            self.assertIn("curHP", Path(path).read_text().splitlines()[line - 1])
            self.assertEqual("SAMPLER" in path, "SAMPLER" in self.data["files"][path]["builds"])

    def test_common_and_included_units(self):
        files = self.data["files"]
        battle = files["src/common/battle/battle_turn.c"]
        self.assertEqual(set(battle["builds"]), {"PREVIEWS", *BOOT})
        self.assertIn("include/PREVIEWS/battle/battle_private.h", battle["includes"])
        self.assertNotIn("include/SAMPLER/battle/battle_private.h", battle["includes"])
        shared = files["src/common/battle/battle_anim_read.c"]
        self.assertEqual(set(shared["builds"]), {"SAMPLER", "PREVIEWS", *BOOT})
        effects = "src/common/battle/battle_action_effects.inc"
        self.assertIn(effects, self.data["references"]["ACTION_EFFECT_POWER_FROM_AP"])
        self.assertEqual(files[effects]["builds"], battle["builds"])
        self.assertIn("BattleApplyActionEffect", files[effects]["prototypes"])
        windows = files["src/common/field/field_windows.inc"]
        self.assertIn("OpcodeFuncAsk", windows["prototypes"])

    def test_prototypes(self):
        text = """// void Comment(void);
/* void Ignored(void); */
typedef void Callback(int);
static void Local(void);
void Shared(int a,
            int b);
void Call(void) { Shared(1, 2); }
"""
        rows = list(prototypes(text))
        self.assertEqual(rows, [("Shared", 5, "void Shared(int a, int b);")])
        graph = {"a.c": ["a.h"], "a.h": ["api.h"], "api.h": ["a.h"]}
        headers = {"api.h": rows, "another.h": rows}
        self.assertEqual(included_prototypes("a.c", {"Shared"}, headers, graph),
                         {"Shared": [["api.h", 5, "void Shared(int a, int b);"]]})

    def test_later_discs(self):
        files = self.data["files"]
        self.assertEqual(files["src/GUIDE/monsters.c"]["builds"], {"GUIDE": ["main"]})
        for version in ("USA", "JP_INT", "PAL"):
            for unit in ("snova_wait", "dispatch"):
                self.assertIn("snova", files[f"src/retail/magic/{unit}.c"]["builds"][version])

    def test_dispatch_header(self):
        files = self.data["files"]
        header, line, signature = files["src/retail/magic/knights_sequence.c"]["prototypes"]["MagicStart"][0]
        self.assertEqual(header, "src/retail/magic/dispatch.h")
        self.assertEqual(signature, Path(header).read_text().splitlines()[line - 1])

    def test_thin_wrappers_have_a_search_result(self):
        path = "src/SAMPLER/overlays/battle/battle_anim_read.c"
        self.assertIn(["battle_anim_read.c", "file", path, 1, ""], self.data["symbols"])
        self.assertIn("src/common/battle/battle_anim_read.c", self.data["files"][path]["includes"])

    def test_nested_assembly_includes(self):
        renderer = self.data["files"]["src/common/field/field_model_draw.s"]
        self.assertTrue({"chocobo", "field", "highway"} <= set(renderer["builds"]["USA"]))
        self.assertIn("include/macro.inc", renderer["includes"])

    def test_mechanics(self):
        names = {name for name, kind, *_ in self.data["symbols"] if kind == "function"}
        for guide, steps in self.data["guides"].items():
            with self.subTest(guide=guide):
                self.assertFalse(set(steps) - names)
                self.assertEqual(len(steps), len(set(steps)))
        shared = "src/PREVIEWS/overlays/level_up.inc"
        self.assertIn(shared, self.data["references"]["SysGetRandomByteFromTable"])
        self.assertEqual(self.data["files"][shared]["builds"]["USA"], ["batres", "namemenu"])

    def test_empty_body_and_old_style_parameters(self):
        text = """void Empty(void) {}
s32 Level(s32 unused) { return 1; }
static void Pair();
static void Pair(stars, id, armor)
s32 stars;
u8 id, armor;
{
}
"""
        self.assertEqual(list(symbols(text, ".c")), [
            ("function", "Empty", 1), ("function", "Level", 2), ("function", "Pair", 4),
        ])

    def test_shared_effect(self):
        modules = self.data["files"]["src/retail/magic/kujata_ground_wave.c"]["builds"]["USA"]
        self.assertIn("magic_antlion", modules)
        self.assertIn("magic_kujata", modules)

    def test_include_order(self):
        local = Path("src/common/foo/bar.h")
        header = Path("include/PREVIEWS/bar.h")
        self.assertEqual(dependency(local.with_suffix(".c"), "bar.h", "PREVIEWS", {local, header}), local)

    def test_comment_and_guard(self):
        text = """#ifndef DEMO_H
#define DEMO_H
#define VIEW_H 240
/* void Wrong(void) {
} */
static void Right(void) {}
"""
        self.assertCountEqual(symbols(text, ".h"), [("macro", "VIEW_H", 3), ("function", "Right", 6)])


if __name__ == "__main__":
    unittest.main()
