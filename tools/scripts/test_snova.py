"""Run the linked Super Nova helpers in isolated PS1 memory."""

import struct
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
        for unit in ("dispatch", "snova_start", "snova_wait", "snova_flip", "camera",
                     "snova_targets", "snova_view", "snova_flash", "snova_stars"):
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

    def test_target_center(self):
        s, m = self.sym, self.mem
        actors = {0: (700, -101, 80), 5: (-50, 201, 60), 9: (500, -126, -60)}
        visited = []

        def bone(actor, index, out, _):
            visited.append(actor)
            self.assertEqual(index, 20 + actor)
            m.write_bytes(out, struct.pack("<3h", *actors[actor]))
            return 0

        self.services[s["BattleGetPartPosition"]] = bone
        for actor in actors:
            m.write8(s["g_BattleModels"] + actor * 0xB9C + 0x2B, 20 + actor)
        result = 0x80022000
        self.call(s["MagicGetTargetCenter"], sum(1 << i for i in actors), result)
        self.assertEqual(visited, list(actors))
        self.assertEqual(struct.unpack("<3h", m.read_bytes(result, 6)), (383, -8, 26))

    def test_camera_space_scale(self):
        s, m = self.sym, self.mem
        transforms = []

        def transform(pos, out, *_):
            m.write_bytes(out, struct.pack("<3i", 30, 40, -50))
            return 0

        def normal(source, out, *_):
            m.write_bytes(out, struct.pack("<3i", 2048, -1024, 1024))
            return 0

        def scale(matrix, size, *_):
            transforms.append((struct.unpack("<3i", m.read_bytes(matrix + 20, 12)),
                               struct.unpack("<3i", m.read_bytes(size, 12))))
            return 0

        for name in ("SetRotMatrix", "SetTransMatrix"):
            self.services[s[name]] = lambda *_: 0
        self.services[s["RotTrans"]] = transform
        self.services[s["ScaleMatrix"]] = scale
        self.services[s["VectorNormal"]] = normal
        self.call(s["MagicSetViewTransform"], 0, 0, 0xFFFF, 80)
        del self.services[s["VectorNormal"]]  # zero bias skips normalization
        size = 0x80022000
        m.write_bytes(size, struct.pack("<3i", 256, 512, 2048))
        self.call(s["MagicSetViewScale"], 0, 0, size, 0)
        self.assertEqual(transforms, [((70, 20, -30), (-1, -1, -1)), ((30, 40, -50), (256, 512, 2048))])

    def test_white_flash(self):
        s, m = self.sym, self.mem
        slot = s["g_BattleEffectSlots"]
        phases = []
        colors = []
        self.services[s["rsin"]] = lambda angle, *_: phases.append(angle) or 2048
        self.services[s["BattleAddScreenFlash"]] = lambda r, g, b, _: colors.append((r, g, b)) or 0x80023000
        for callback, phase, expected in (
            ("MagicPulseWhite", "g_SuperNovaPulsePhase", [*range(20), *([20] * 20), *range(20, 0, -1)]),
            ("MagicFadeFromWhite", "g_SuperNovaWhitePhase", range(20, 0, -1)),
        ):
            with self.subTest(callback=callback):
                m.write16(slot, 0)
                m.write16(slot + 2, 0)
                m.write16(slot + 22, len(expected))
                start = expected[0]
                m.write16(s[phase], start)
                m.write8(s["g_BattlePaused"], 1)
                self.call(s[callback])
                self.assertEqual((m.read16(slot + 2), m.read16(s[phase])), (0, start))
                m.write8(s["g_BattlePaused"], 0)
                phases.clear()
                for _ in expected:
                    self.assertEqual(m.read16(slot), 0)
                    self.call(s[callback])
                self.assertEqual(phases, [i * 51 for i in expected])
                self.assertEqual((m.read16(slot), m.read16(s[phase])), (0xFFFF, start))
                self.assertEqual(m.read32(s["g_BattlePrim"]), 0x80023000)
        self.assertEqual(colors, [(127, 127, 127)] * 82)

    def test_star_pool(self):
        s, m = self.sym, self.mem
        slot = s["g_BattleEffectSlots"]
        pool = s["g_SuperNovaBuffer"] + 0x14000
        m.write32(s["g_SuperNovaWork"], pool)
        draws = []
        offsets = []
        self.services[s["rand"]] = lambda *_: draws.append(1) or len(draws)
        for name in ("ReadGeomOffset", "SetRotMatrix", "SetTransMatrix"):
            self.services[s[name]] = lambda *_: 0
        self.services[s["SetGeomOffset"]] = lambda x, y, *_: offsets.append((x, y)) or 0
        self.services[s["RotTransPers"]] = lambda *_: 0  # all points clipped
        self.call(s["MagicDrawSuperNovaStars"])
        # Eight new stars. The first random draw per star is discarded, then all stars move.
        self.assertEqual(len(draws), 24)
        self.assertEqual(struct.unpack("<5h", m.read_bytes(pool, 10)), (1, 1, -1498, -1497, 11400))
        self.assertEqual(m.read16(pool + 8 * 12), 0)
        m.write8(s["g_BattlePaused"], 1)
        self.call(s["MagicDrawSuperNovaStars"])
        self.assertEqual((len(draws), m.read16(slot + 2), m.read16(pool + 2)), (24, 1, 1))
        self.assertEqual(offsets, [(160, 90), (0, 0)] * 2)
        m.write8(s["g_BattlePaused"], 0)
        m.write16(pool + 2, 19)
        m.write16(slot + 2, 69)
        angles = []
        self.services[s["rcos"]] = lambda angle, *_: angles.append(angle) or 0
        self.call(s["MagicDrawSuperNovaStars"])
        self.assertEqual(angles, [918])
        self.assertEqual((m.read16(pool), m.read16(slot)), (0, 0xFFFF))


class SuperNovaUSA(SuperNova):
    version = "USA"


class SuperNovaPAL(SuperNova):
    version = "PAL"


if __name__ == "__main__":
    unittest.main()
