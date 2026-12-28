"""Run the linked Disc 3 effect up to the Super Nova timeline handoff."""

import unittest
from pathlib import Path

from elftools.elf.elffile import ELFFile

from extra_discs import images, verify
from ps1_test import LinkedGame
from retail import ROOT


class SuperNova(LinkedGame):
    version = "JP_INT"

    @classmethod
    def setUpClass(cls):
        path = images(ROOT / "disc")[cls.version, 3]
        cls.sym, functions, _ = verify(cls.version, path)
        cls.gp = 0
        cls.images = {}
        # The test runs only the linked code. The timeline and rendering are not entered.
        for unit in ("dispatch", "snova_start", "snova_wait", "snova_flip", "camera"):
            with Path("build/SNOVA", cls.version, f"{unit}.elf").open("rb") as f:
                text = ELFFile(f).get_section_by_name(".text")
                cls.images[text["sh_addr"]] = text.data()
        assert "MagicStart" in functions

    def setUp(self):
        super().setUp()
        self.callbacks = []
        self.services[self.sym["BattleEffectRegister"]] = self.register
        self.services[self.sym["RotMatrixYXZ"]] = lambda *args: 0

    def register(self, callback, *_):
        self.callbacks.append(callback)
        return len(self.callbacks) - 1

    def test_setup_and_primitive_pages(self):
        s, m = self.sym, self.mem
        for i in range(10):
            m.write8(s["g_BattleModels"] + i * 0xB9C + 0x25, 0x80 + i)
        self.call(s["MagicDispatch"], 0x102, 3)
        self.assertEqual(self.callbacks, [s["MagicFlipPage"], s["MagicWaitForSuperNova"]])
        self.assertEqual(m.read16(s["g_MagicTargets"]), 0x102)
        self.assertEqual(m.read16(s["g_MagicCaster"]), 3)
        self.assertEqual(m.read8(s["g_BattleMenuLocked"]), 1)
        for i in range(10):
            self.assertEqual(m.read16(s["g_SuperNovaFlags"] + 2 * i), 0x80 + i)
        m.write16(s["g_BattleEffectCount"], 2)
        for offset in (0x18000, 0x1C000, 0x18000):
            self.call(s["MagicFlipPage"])
            self.assertEqual(m.read32(s["g_MagicPrimBuffer"]), s["g_SuperNovaBuffer"] + offset)
            self.assertNotEqual(m.read16(s["g_BattleEffectSlots"]), 0xFFFF)
        m.write16(s["g_BattleEffectCount"], 1)
        self.call(s["MagicFlipPage"])
        self.assertEqual(m.read16(s["g_BattleEffectSlots"]), 0xFFFF)

    def test_shortest_arc_and_pause(self):
        s, m = self.sym, self.mem
        self.call(s["MagicStart"], 1, 3)
        m.write16(s["g_BattleEffectCursor"], 1)
        for angles, pause in (((0, 0, 0), 0), ((4095, 0, 255), 0), ((4095, 0, 256), 1)):
            for i, rot in enumerate(angles, 1):
                m.write16(s["g_BattleStageBones"] + i * 52 + 36, rot)
            m.write8(s["g_BattlePaused"], pause)
            self.call(s["MagicWaitForSuperNova"])
            self.assertEqual(len(self.callbacks), 2)
        m.write8(s["g_BattlePaused"], 0)
        self.call(s["MagicWaitForSuperNova"])
        self.assertEqual(self.callbacks[2:], [s["MagicUpdateCamera"], s["MagicRunSuperNova"]])
        slots = s["g_BattleEffectSlots"]
        self.assertEqual(m.read16(slots + 32), 0xFFFF)
        self.assertEqual(m.read32(slots + 64 + 12), s["g_MagicCameraScript"])
        self.assertEqual(m.read32(slots + 64 + 16), s["g_MagicCameraMatrix"])
        self.assertEqual(m.read16(slots + 64 + 20), 3)


class SuperNovaUSA(SuperNova):
    version = "USA"


class SuperNovaPAL(SuperNova):
    version = "PAL"


if __name__ == "__main__":
    unittest.main()
