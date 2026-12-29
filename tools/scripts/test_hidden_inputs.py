"""Conditional controller paths in the Disc 1 executables and overlays."""

import unittest

from ps1_test import LinkedGame, game_layout, profile_suite

L2, R2, L1, R1 = 1, 2, 4, 8
TRIANGLE, CIRCLE, CROSS, SQUARE = 0x10, 0x20, 0x40, 0x80
SELECT, START, UP, RIGHT, DOWN, LEFT = 0x100, 0x800, 0x1000, 0x2000, 0x4000, 0x8000


class Pads(LinkedGame):
    def pads(self, first=0, second=0):
        # InputReadPadsRaw accepts 0x41 reports. The button bytes are active low.
        for port, keys in enumerate((first, second)):
            report = bytes((0, 0x41, 255 ^ (keys >> 8), 255 ^ (keys & 255)))
            self.mem.write_bytes(self.sym["s_PadBuffers"] + port * 34, report)
        self.assertEqual(self.call(self.sym["InputReadPadsRaw"]), first | (second << 16))

    def stub(self, names):
        for name in names.split():
            self.services[self.sym[name]] = lambda *_: 0


class Field(Pads):
    @classmethod
    def setUpClass(cls):
        cls.load_game("field")
        cls.raw, cls.go, cls.stop, cls.step = game_layout(cls.version, [
            "__builtin_offsetof(FieldState, activeKeysRaw)", "DEBUG_RUN_GO", "DEBUG_RUN_STOP", "DEBUG_RUN_STEP"
        ], header="field/field_private.h")

    def test_select_during_field_init(self):
        m, s = self.mem, self.sym
        state, entities, script = 0x801C0000, 0x801C1000, 0x801C2000
        m.write_bytes(script, bytes((2, 5)))  # data and event versions
        self.stub("""DialogResetAll FieldInitDefaultValues FieldEventRunInit FieldEventClearAkaoStruct AkaoExec
                     DialogResetTextAll ResetPositionCursorPrimitives UpdatePositionCursor""")
        if self.version != "JP_INT":
            self.stub("SetDrawMode")
        cycles = []
        self.services[s["FieldEventOpcodeCycle"]] = lambda *_: cycles.append(1) or 0
        m.write8(s["g_WindowCount"], 0)

        def init(first, second):
            self.pads(first, second)
            m.write32(state + self.raw, self.call(s["InputReadPadsRaw"]))
            m.write8(s["g_FieldDebugRunMode"], self.go)
            self.call(s["FieldEventInit"], state, entities, script)
            return m.read8(s["g_FieldDebugRunMode"]), m.read8(s["g_FieldDebugErrorShown"])

        self.assertEqual(init(SELECT, 0), (self.go, 0))
        self.assertEqual(init(0, SELECT | L1), (self.stop, 1))
        self.call(s["FieldEventUpdate"], 0)
        self.assertEqual(len(cycles), 1)
        if self.version == "JP_INT":
            # The stop write survives, but the interpreter ignores it in this build.
            self.assertEqual(m.read8(s["g_FieldDebugRunMode"]), self.stop)
            self.assertEqual(m.read8(s["g_FieldDebugErrorShown"]), 1)
        else:
            self.assertEqual(m.read8(s["g_FieldDebugRunMode"]), self.go)
            self.assertEqual(m.read8(s["g_FieldDebugErrorShown"]), 0)
            m.write8(s["g_FieldDebugRunMode"], self.step)
            self.call(s["FieldEventUpdate"], 0)
            self.assertEqual(len(cycles), 1)
            m.write8(s["g_DebugStepRequest"], 1)
            self.call(s["FieldEventUpdate"], 0)
            self.assertEqual(len(cycles), 2)


class BattleError(Pads):
    @classmethod
    def setUpClass(cls):
        cls.load_game()
        cls.flags, cls.escape = game_layout(cls.version, [
            "__builtin_offsetof(BattleState, cycleFlags)", "BATTLE_END_ESCAPE_EFFECT"])

    def test_exact_chord_only_during_error(self):
        m, s = self.mem, self.sym
        flags = s["g_BattleState"] + self.flags
        chord = L1 | R1 | SELECT
        m.write16(flags, 0)
        m.write32(s["g_EngineErrorCode"], 0xFFFFFFFF)
        m.write16(s["g_Pad0BattleKeys"], chord)
        self.call(s["SysShowEngineError"])
        self.assertEqual(m.read16(flags), 0)

        waits = []

        def advance(*_):
            waits.append(m.read16(s["g_Pad0BattleKeys"]))
            self.assertLessEqual(len(waits), 2)
            m.write16(s["g_Pad0BattleKeys"], chord | START if len(waits) == 1 else chord)
            return 0

        self.stub("BattleActionQueueReset")
        self.services[s["BattleQueue1Execute"]] = advance
        m.write32(s["g_EngineErrorCode"], 3)
        m.write16(s["g_Pad0BattleKeys"], L1 | R1)
        self.call(s["SysShowEngineError"])
        self.assertEqual(waits, [L1 | R1, chord | START])
        self.assertEqual(m.read32(s["g_EngineErrorCode"]), 0x103)
        self.assertEqual(m.read16(flags), self.escape)


class ScenePicker(Pads):
    @classmethod
    def setUpClass(cls):
        cls.load_game("brom")

    def test_triangle_routes_and_priority(self):
        m, s = self.mem, self.sym
        self.stub("""InputUpdateBattleKeyStates SysInitPlayerStatFromEquip SysInitPlayerStatFromMateria
                     SysCalcTotalLureGilPreempVal SysLoadYamadaFile SystemCdWaitCallback ClearOTag
                     SysMenuSetOtag SysMenuSetPoly SysMenuLoadPartyLimits""")
        calls = []

        def enter(name, arg):
            calls.append((name, arg))
            self.pads(SELECT)  # Return to the picker, then leave it.
            return 0

        for name in ("HandleShopMenu", "HandleTitle", "HandleSaveMenu", "HandlePartySelectMenu",
                     "HandleNameMenu", "SysMenuShow"):
            self.services[s[name]] = lambda arg, *_, n=name: enter(n, arg)

        for held, expected in ((0, ["SysMenuShow"]), (L1 | R1, ["HandleShopMenu"]),
                               (R1 | L2, ["HandleTitle", "HandleSaveMenu"]),
                               (L2 | R2, ["HandlePartySelectMenu"]), (R2, ["HandleNameMenu"] * 10)):
            with self.subTest(held=held):
                calls.clear()
                self.pads(TRIANGLE | held)
                self.call(s["ScenePickerMain"])
                self.assertEqual([name for name, _ in calls], expected)
                if held == R2:
                    self.assertEqual([arg for _, arg in calls], [*range(9), 100])
                if held == (R1 | L2):
                    inventory = s["Savemap"] + game_layout(self.version, ["__builtin_offsetof(SaveWork, inventory)"])[0]
                    self.assertEqual([m.read16(inventory + 2 * (319 - i)) for i in range(30)],
                                     [(99 << 9) | (0x47 + i % 6) for i in range(30)])


class Race(Pads):
    @classmethod
    def setUpClass(cls):
        cls.load_game("chocobo")
        cls.rider, cls.rider_model, cls.models = game_layout(cls.version, [
            "__builtin_offsetof(SaveWork, memory_bank_3) + CHOCOBO_VAR_RIDER",
            "__builtin_offsetof(Chocobo, riderModel)",
            "__builtin_offsetof(FieldModelData, models)"], header="src/retail/chocobo/chocobo_retail.h")

    def test_rider_check(self):
        m, s = self.mem, self.sym
        rider = s["Savemap"] + self.rider
        faces = TRIANGLE | CIRCLE | CROSS | SQUARE
        for pad1, pad2, expected in ((faces | R1, 0, 0), (0, (faces ^ CROSS) | R1, 0),
                                     (0, faces | R1, 1), (0, faces | R2, 2), (0, faces | R1 | R2, 2)):
            m.write8(rider, 0)
            self.pads(pad1, pad2)
            self.call(s["ChocoboRaceInit"])
            self.assertEqual(m.read8(rider), expected)

    def test_rider_report_format(self):
        m, s = self.mem, self.sym
        rider = s["Savemap"] + self.rider
        self.pads()
        # The same five buttons may arrive as a digital or an analog report.
        for report, expected in (("0041ff07", 1), ("0041ff0d", 2), ("0073ff07", 0),
                                 ("0053ff0d", 0), ("ff41ff07", 0)):
            with self.subTest(report=report):
                m.write8(rider, 0)
                m.write_bytes(s["s_PadBuffers"] + 34, bytes.fromhex(report))
                self.call(s["ChocoboRaceInit"])
                self.assertEqual(m.read8(rider), expected)

    def test_rider_model_is_chosen_before_second_read(self):
        m, s = self.mem, self.sym
        self.stub("KawaiInitModel KawaiAddColorToModel")
        data = 0x801C0000
        m.write32(data + self.models, 0x801C1000)
        cid = TRIANGLE | CIRCLE | CROSS | SQUARE | R1
        tifa = TRIANGLE | CIRCLE | CROSS | SQUARE | R2
        for racing, early, late, stored, model in (
                (1, cid, 0, 1, 7), (1, tifa, tifa, 2, 8), (1, 0, cid, 1, 6),
                (1, cid, tifa, 2, 7), (0, cid, cid, 1, 10), (0, tifa, tifa, 2, 10)):
            with self.subTest(racing=racing, early=early, late=late):
                m.write8(s["Savemap"] + self.rider, 0)
                m.write8(s["Savemap"] + 0xDAC, 0)
                m.write8(s["Savemap"] + 0xDAD, racing)
                self.pads(0, early)
                self.call(s["ChocoboRaceInit"])
                self.call(s["ChocoboInitModels"], data, 0)
                self.pads(0, late)
                self.call(s["ChocoboRaceInit"])
                self.assertEqual(m.read8(s["Savemap"] + self.rider), stored)
                self.assertEqual(m.read16(s["g_ChocoboRacers"] + self.rider_model), model)

    def test_race_participation_flag(self):
        # Absolute offsets in the save record let us compare with the published Savemap.
        m, s = self.mem, self.sym
        self.assertEqual(self.rider, 0xDAA)
        self.pads(0, 0)
        for no_betting, initial, stored in ((0, 0, 0), (0, 1, 1), (1, 0, 0xFF), (1, 1, 0xFF)):
            m.write8(s["Savemap"] + 0xDAC, no_betting)
            m.write8(s["Savemap"] + 0xDAD, initial)
            self.call(s["ChocoboRaceInit"])
            self.assertEqual(m.read8(s["Savemap"] + 0xDAD), stored)
            self.assertEqual(m.read32(s["g_ChocoboPlayerRacing"]), 0xFFFFFFFF if stored else 0)

    def test_preview_requires_first_pad_r2(self):
        m, s = self.mem, self.sym
        self.stub("""RotMatrix TransMatrix SetRotMatrix SetTransMatrix PushMatrix KawaiBuildBoneMatrices
                     KawaiDrawModel PopMatrix""")
        m.write32(s["g_ChocoboModelData"], 0x801C0000)
        m.write32(0x801C0000 + self.models, 0x801C1000)
        m.write32(s["g_ChocoboFrame"], 0)  # suppress automatic rotation
        fields = [s["g_ChocoboPreview" + name] for name in ("X", "Y", "Z", "Yaw", "Pitch", "Roll")]
        initial = (320, 240, 900, 0, 64, 128)
        for addr, value in zip(fields, initial):
            m.write32(addr, value)

        def preview(first, second):
            self.pads(first, second)
            m.write32(s["g_ChocoboButtons"], self.call(s["InputReadPadsRaw"]))
            self.call(s["ChocoboDrawBetPreview"], 0)
            return tuple(m.read32(addr) for addr in fields)

        controls = LEFT | UP | L1 | R1 | CIRCLE | TRIANGLE
        self.assertEqual(preview(0, controls), initial)
        self.assertEqual(preview(R2, controls), (340, 220, 880, 1, 65, 129))
        self.assertEqual(preview(R2, SELECT), (320, 240, 900, 1, 65, 129))
        self.assertEqual(preview(R2, RIGHT | DOWN | L2 | R2 | SQUARE | CROSS), (300, 260, 920, 0, 64, 128))

        # A player can check the rider chord one button at a time in the preview.
        preview(R2, SELECT)
        keys = 0
        for button, position in ((SQUARE, (300, 240)), (CIRCLE, (300, 240)),
                                 (TRIANGLE, (300, 220)), (CROSS, (300, 220))):
            keys |= button
            self.assertEqual(preview(R2, keys)[:2], position)
        self.assertEqual(preview(R2, keys | R1)[:3], (300, 220, 880))
        self.assertEqual(preview(R2, keys | R2)[:3], (300, 220, 900))


class FortCondor(Pads):
    @classmethod
    def setUpClass(cls):
        cls.load_game("condor")
        cls.nav_tri, = game_layout(cls.version, ["__builtin_offsetof(CondorUnit, navTri)"],
                                   header="src/retail/condor/condor.h")

    def test_navigation_layers_and_triangle_tracking(self):
        m, s = self.mem, self.sym
        self.stub("""CondorDrawHud CondorUpdatePopups CondorDrawDeployLine CondorDrawUnits
                     CondorDrawRing CondorDrawExplosion VSync DrawSync PutDrawEnv PutDispEnv
                     DrawOTag ClearOTagR CondorUpdateColorQueue""")
        layers = []
        self.services[s["CondorDrawMap"]] = lambda *_: layers.append("map") or 0
        self.services[s["CondorDrawNavDebug"]] = lambda *_: layers.append("mesh") or 0
        self.services[s["ClearImage"]] = lambda _, r, g, b: layers.append((r, g, b)) or 0
        m.write32(s["g_CondorSubMode"], 0)
        m.write16(s["g_CondorUploadTextId"], -1)
        m.write16(s["g_CondorUploadPopups"], 0)
        m.write16(s["g_CondorCurUnit"], 0)
        m.write16(s["g_CondorUnits"] + self.nav_tri, 37)
        m.write32(s["g_CondorDrawBuf"], s["g_CondorBuffers"])
        m.write32(s["g_CondorBufIdx"], 0)
        for mode, expected in ((0, ["map"]), (1, ["map"]), (2, ["mesh", (0, 0, 48)]), (3, ["map", "mesh"])):
            with self.subTest(mode=mode):
                m.write32(s["g_CondorDebugMode"], mode)
                m.write32(s["g_CondorDebugTriIdx"], -1)
                m.write32(s["g_CondorUiState"], 0)
                layers.clear()
                self.call(s["CondorDrawScene"])
                m.write32(s["g_CondorUiState"], 1)
                self.call(s["CondorSwapFrame"])
                self.assertEqual(layers, expected)
                self.assertEqual(m.read32(s["g_CondorDebugTriIdx"]), 37 if mode else 0xFFFFFFFF)


class SpeedSquare(Pads):
    @classmethod
    def setUpClass(cls):
        cls.load_game("jet")

    def test_manual_speed_requires_zero_mode(self):
        m, s = self.mem, self.sym
        self.stub("JetUpdateLaserSfx JetPlaySfx")
        m.write8(s["g_JetPaused"], 0)
        m.write32(s["g_JetSpeed"], 10000)
        for mode, keys, expected in ((1, L1, 10000), (0, L1, 11024), (0, L2, 10000), (0, START, 0)):
            m.write8(s["g_JetAimMode"], mode)
            self.pads(keys)
            self.call(s["JetInputUpdate"])
            self.assertEqual(m.read32(s["g_JetSpeed"]), expected)
        self.assertEqual(m.read8(s["g_JetPaused"]), 1)


def load_tests(loader, tests, pattern):
    suite = unittest.TestSuite()
    for case in (Field, BattleError, ScenePicker, Race, FortCondor, SpeedSquare):
        suite.addTests(profile_suite(loader, retail=case))
    return suite


if __name__ == "__main__":
    unittest.main()
