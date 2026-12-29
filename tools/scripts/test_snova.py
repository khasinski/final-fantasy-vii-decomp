"""Run linked Super Nova helpers and characterize the original timeline in isolated PS1 memory."""

import json
import struct
import unittest
from collections import Counter, defaultdict
from pathlib import Path

from elftools.elf.elffile import ELFFile

from extra_discs import images, verify
from ff7_lzss import lzs_bytes
from ps1_test import LinkedGame
from verify_nonmatching_equiv import GTE, HALT_PC, R3000
from retail import ROOT, read_extent


class SuperNova(LinkedGame):
    version = "JP_INT"

    @classmethod
    def setUpClass(cls):
        path = images(ROOT / "disc")[cls.version, 3]
        cls.sym, functions, files = verify(cls.version, path)
        with path.open("rb") as f:
            overlay = read_extent(f, *files["SNOVA/LASBOSS3.BIN"])
            cls.timeline = overlay[0x7FF4:0xA6A8]
            cls.scenes = [lzs_bytes(read_extent(f, *files[f"SNOVA/SNOVA{i}.LZS"])) for i in range(16)]
        cls.gp = 0
        cls.images = {}
        plan = json.loads((ROOT / "configs/SNOVA" / f"{cls.version}.json").read_text())
        for unit in plan["units"]:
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

    def face_buffers(self):
        names = ("Order", "Age", "Offset", "Velocity")
        buffers = (0x801F8000, 0x801F8400, 0x801F8800, 0x801F9800)
        for name, address in zip(names, buffers):
            self.mem.write32(self.sym["g_SuperNovaFace" + name], address)
        return buffers

    def test_face_order_uses_scratchpad(self):
        s, m = self.sym, self.mem
        order, age, _, _ = self.face_buffers()
        model, origin = 0x80022000, 0x80023000
        # Both faces have the same three vertices but a different first vertex.
        m.write32(model, 24)
        for i, x in enumerate((0, 300, 600)):
            m.write16(model + 4 + 8 * i, x)
        m.write16(model + 28, 2)
        m.write_bytes(model + 32, struct.pack("<3h", 0, 8, 16))
        m.write_bytes(model + 48, struct.pack("<3h", 8, 16, 0))
        slot = s["g_BattleEffectSlots"]
        for residue, expected in ((0, (0, 1)), (-300, (1, 0))):
            self.callbacks.clear()
            m.write32(slot, 0)
            m.write16(0x1F800008, residue)
            self.call(s["MagicStartSuperNovaSort"], model, origin)
            self.assertEqual(self.callbacks, [s["MagicSortSuperNovaFaces"]])
            self.call(self.callbacks[0])  # clear offsets and velocities
            self.call(self.callbacks[0])  # fill the first batch of up to 64 entries
            self.assertEqual(struct.unpack("<2h", m.read_bytes(order, 4)), expected)
            self.assertEqual(m.read32(age), 0)
            self.assertEqual(m.read16(slot), 0xFFFF)

    def test_fragment_velocity_and_damping(self):
        s, m = self.sym, self.mem
        _, age, offset, velocity = self.face_buffers()
        model = 0x80022000
        m.write32(model, 16)
        m.write_bytes(model + 4, struct.pack("<8h", 7, -9, 0, 0, -43, 41, 19, 0))
        m.write16(model + 20, 2)
        m.write16(model + 24, 8)
        m.write16(model + 40, 0)
        self.call(s["MagicSetSuperNovaFaceVelocities"], model, 2)
        self.assertEqual(m.read32(s["g_SuperNovaModel"]), model)
        self.assertEqual(struct.unpack("<8h", m.read_bytes(velocity, 16)), (-21, 20, 9, 0, 3, -4, 0, 0))
        m.write16(s["g_SuperNovaFaceCount"], 2)
        m.write16(age, 1)
        self.call(s["MagicDampSuperNovaFaces"])
        self.assertEqual(struct.unpack("<8h", m.read_bytes(offset, 16)), (-21, 20, 9, 0, 0, 0, 0, 0))
        self.assertEqual(struct.unpack("<8h", m.read_bytes(velocity, 16)), (-19, 18, 9, 0, 3, -4, 0, 0))
        self.assertEqual(m.read32(age), 2)

    def stub_model_draw(self):
        for name in ("ScaleMatrix", "CompMatrix", "SetRotMatrix", "SetTransMatrix", "RotMatrixZYX",
                     "BattleModelAddPrims", "SetFarColor", "rsin"):
            self.services[self.sym[name]] = lambda *_: 0

    def test_fragment_rotation_uses_incoming_argument(self):
        self.stub_model_draw()
        s, m = self.sym, self.mem
        slot, incoming = s["g_BattleEffectSlots"], 0x80022000
        self.callbacks = [None]
        angles = []
        self.services[s["RotMatrixYXZ"]] = lambda rot, *_: angles.append(rot) or 0
        m.write16(slot + 26, 1)
        m.write_bytes(slot + 4, struct.pack("<3h", 13, -27, 38))
        m.write32(s["g_SuperNovaFragmentMeshes"], 0x80022100)
        self.call(s["MagicDrawSuperNovaFragment"], incoming)
        self.assertEqual(angles, [incoming + 12])
        self.assertEqual(self.callbacks[1:], [s["MagicDrawSuperNovaFragmentFlash"]])
        self.assertEqual(struct.unpack("<3h", m.read_bytes(slot + 36, 6)), (13, -27, 38))
        self.assertEqual(m.read16(slot), 0xFFFF)

    def test_vertex_morph_stops_one_step_short(self):
        self.stub_model_draw()
        s, m = self.sym, self.mem
        slot = s["g_BattleEffectSlots"]
        mesh, source, target = 0x80022000, 0x80025000, 0x80028000
        m.write32(s["g_SuperNovaMorphMesh"], mesh)
        m.write32(s["g_SuperNovaMorphSource"], source)
        m.write32(s["g_SuperNovaMorphTarget"], target)
        m.write_bytes(target, struct.pack("<4h", 256, -256, 512, 0) * 1080)
        m.write16(slot + 2, 69)
        for amount in (0, 128, 192, 224, 240, 248, 252, 254, 255, 255):
            self.call(s["MagicDrawSuperNovaMorph"])
            self.assertEqual(m.read16(s["g_SuperNovaMorphAmount"]), amount)
            for vertex in (0, 1079):
                point = struct.unpack("<3h", m.read_bytes(mesh + 4 + 8 * vertex, 6))
                self.assertEqual(point, (amount, -amount, amount * 2))
        self.assertEqual(m.read32(mesh + 4 + 8 * 1080), 0)

    def test_keyframe_ends_before_last_copy(self):
        self.stub_model_draw()
        s, m = self.sym, self.mem
        slot = s["g_BattleEffectSlots"]
        mesh = 0x80022000
        m.write32(s["g_SuperNovaShapeMesh"], mesh)
        for key in range(8):
            ptr = 0x80024000 + 4 * key
            points = 0x80025000 + 0x1800 * key
            m.write32(s["g_SuperNovaKeyframes"] + 4 * key, ptr)
            m.write32(ptr, points)
            m.write_bytes(points, struct.pack("<4h", 9 * key, -6 * key, 3 * key, 0) * 624)
        for frame in (0, 1, 2, 18, 19, 20):
            m.write16(slot, 0)
            m.write16(slot + 2, frame)
            self.call(s["MagicDrawSuperNovaShape"])
            # Frame 19 ends the slot without writing frame 20. Inject 20 to reach the final copy.
            value = 19 if frame == 19 else frame + 1
            for index in (0, 623):
                self.assertEqual(struct.unpack("<3h", m.read_bytes(mesh + 4 + 8 * index, 6)),
                                 (3 * value, -2 * value, value))
            self.assertEqual(m.read16(slot), 0xFFFF if frame == 19 else 0)

    def test_fragment_waves(self):
        s, m = self.sym, self.mem
        slot = s["g_BattleEffectSlots"]
        order, age, _, _ = self.face_buffers()
        m.write_bytes(order, struct.pack("<320h", *reversed(range(320))))
        m.write16(s["g_SuperNovaFaceCount"], 320)
        draws = []
        for name in ("ScaleMatrix", "CompMatrix", "SetRotMatrix", "SetTransMatrix"):
            self.services[s[name]] = lambda *_: 0
        self.services[s["BattleModelAddPrims"]] = lambda *_: draws.append("whole") or 0
        self.services[s["MagicAddSuperNovaFragments"]] = lambda *_: draws.append("split") or 0
        model = 0x80022000
        # The dummy mesh has no vertices. The real motion code still advances the 320 ages.
        for layer, first, batch in (("Outer", 30, 20), ("Inner", 30, 20), ("Shell", 50, 320)):
            with self.subTest(layer=layer):
                draw = s["MagicBreakSuperNova" + layer]
                m.write32(s["g_SuperNova" + layer + "Mesh"], model)
                m.write_bytes(age, bytes(640))
                m.write16(slot + 2, first)
                m.write8(s["g_BattlePaused"], 1)
                self.call(draw)
                self.assertEqual((draws[-1], m.read16(slot + 2)), ("whole", first))
                self.assertEqual(m.read_bytes(age, 640), bytes(640))
                m.write8(s["g_BattlePaused"], 0)
                self.call(draw)
                self.assertEqual(draws[-1], "whole")
                self.assertEqual(m.read32(s["g_SuperNovaModel"]), model)
                self.assertEqual(struct.unpack("<320h", m.read_bytes(age, 640)), (0,) * (320 - batch) + (2,) * batch)
                self.call(draw)
                self.assertEqual(draws[-1], "split")
                self.assertEqual(m.read16(age + 638), 3)
                self.assertEqual(m.read16(age), 3 if batch == 320 else 0)

    def test_debris_emitter(self):
        s, m = self.sym, self.mem
        slot = s["g_BattleEffectSlots"]
        self.callbacks = [None]
        rolls = iter((4111, 6222, 1533, 14400, 5, 10700, 511, 2030, 237, 422, 11265, 3))
        self.services[s["rand"]] = lambda *_: next(rolls)
        m.write16(slot + 2, 138)
        for _ in range(3):
            self.call(s["MagicSpawnSuperNovaDebris"])
        self.assertEqual(self.callbacks[1:], [s["MagicDrawSuperNovaDebris"]] * 2)
        self.assertEqual(m.read16(s["g_SuperNovaDrag"]), 0xF00)
        for i, expected in enumerate(((-2778, 0, -889, 0, -533, 0, 20, 2, 2112, 0),
                                      (-4300, -489, -1970, 0, -87, 758, 20, 0, 1025, 0)), 1):
            self.assertEqual(struct.unpack("<3h2x3h2x4h", m.read_bytes(slot + 32 * i + 4, 24)), expected)

    def test_impact_replaces_one_mesh_with_flash(self):
        s, m = self.sym, self.mem
        slot = s["g_BattleEffectSlots"]
        draws = []
        self.services[s["BattleAddScreenFlash"]] = lambda r, g, b, _: draws.append((r, g, b)) or 0
        self.services[s["BattleSetBillboardMatrix"]] = lambda *_: 0
        self.services[s["BattleModelAddPrims"]] = lambda d, *_: draws.append((m.read32(d), m.read16(d + 10))) or 0
        for frame in range(6):
            ptr = 0x80022000 + frame * 4
            m.write32(s["g_SuperNovaImpactMeshes"] + frame * 4, ptr)
            m.write32(ptr, 100 + frame)
            self.call(s["MagicDrawSuperNovaImpact"])
        self.assertEqual(draws, [(100, 0), (255, 255, 255), (102, 0), (103, 0), (104, 4096), (105, 0)])
        self.assertEqual(m.read16(slot), 0xFFFF)

    def test_spawn_intervals(self):
        s, m = self.sym, self.mem
        slot = s["g_BattleEffectSlots"]
        for name, interval, heights in (("Glow", 5, (-300, -160, -20, 260)),
                                        ("Streak", 10, (-800, -700, -600, -500))):
            with self.subTest(name=name):
                self.callbacks = [None]  # slot zero belongs to the parent
                m.write_bytes(slot, bytes(5 * 32))
                spawn = s["MagicSpawnSuperNova" + name + "s"]
                m.write8(s["g_BattlePaused"], 1)
                self.call(spawn)
                self.assertEqual((len(self.callbacks), m.read16(slot + 2)), (1, 0))
                m.write8(s["g_BattlePaused"], 0)
                for frame in range(3 * interval + 1):
                    self.call(spawn)
                    self.assertEqual(len(self.callbacks), 2 + frame // interval)
                self.assertEqual(m.read16(slot), 0xFFFF)
                self.assertEqual(self.callbacks[1:], [s["MagicDrawSuperNova" + name]] * 4)
                for i, height in enumerate(heights):
                    child = slot + (i + 1) * 32
                    x = 200 if name == "Glow" else -3000
                    self.assertEqual(struct.unpack("<3h", m.read_bytes(child + 4, 6)), (x, height, 4000))
                    self.assertEqual(m.read16(child + 22), i)
                    if name == "Streak":
                        self.assertEqual((m.read16(child + 2), m.read16(child + 12)), (10 * i, 350))

    def test_particle_motion_and_fade(self):
        s, m = self.sym, self.mem
        slot = s["g_BattleEffectSlots"]
        draws, angles = [], []
        for name in ("RotMatrix", "ScaleMatrix", "SetRotMatrix", "SetTransMatrix", "BattleSetBillboardMatrix"):
            self.services[s[name]] = lambda *_: 0
        self.services[s["BattleSpriteAnimAdd"]] = lambda desc, *_: draws.append(desc) or 0
        self.services[s["rsin"]] = self.services[s["rcos"]] = lambda angle, *_: angles.append(angle) or 2048
        m.write_bytes(slot + 12, struct.pack("<3h", 350, 45, -3))
        m.write16(slot + 2, 19)
        m.write8(s["g_BattlePaused"], 1)
        self.call(s["MagicDrawSuperNovaParticle"])
        self.assertEqual((draws, m.read16(slot + 2)), ([s["g_SuperNovaParticle"]], 19))
        m.write8(s["g_BattlePaused"], 0)
        self.call(s["MagicDrawSuperNovaParticle"])
        self.assertEqual(struct.unpack("<3h", m.read_bytes(slot + 4, 6)), (350, 45, -3))
        self.assertEqual((m.read16(slot + 14), m.read16(slot)), (0xFFFB, 0xFFFF))
        m.write_bytes(slot, bytes(32))
        m.write16(slot + 12, 350)
        for _ in range(8):
            self.call(s["MagicDrawSuperNovaStreak"])
        x = m.read16(slot + 4)
        self.assertGreater(x, 350)
        self.call(s["MagicDrawSuperNovaStreak"])
        self.assertEqual((m.read16(slot + 4), m.read16(slot + 26)), (x, 9))
        self.assertEqual(angles[-1], 160)
        m.write16(slot + 22, 1)
        m.write32(s["g_SuperNovaPulseVariants"] + 4, 0x80023000)
        m.write32(0x80023000, 0x80024000)
        for name, duration, angle in (("Glow", 30, 29 * 68), ("Pulse", 7, 6 * (2048 // 7))):
            m.write16(slot, 0)
            m.write16(slot + 2, duration - 1)
            m.write16(slot + 20, duration)
            self.call(s["MagicDrawSuperNova" + name])
            self.assertEqual((angles[-1], m.read16(slot)), (angle, 0xFFFF))
            self.assertEqual(m.read_bytes(draws[-1] + 4, 3), bytes([64] * 3))
        self.assertEqual(m.read32(s["g_SuperNovaPulse"]), 0x80024000)

    def test_rotating_layers(self):
        s, m = self.sym, self.mem
        slot = s["g_BattleEffectSlots"]
        angles, brightness, offsets = [], [], []

        def read_offset(x, y, *_):
            m.write32(x, 123)
            m.write32(y, 97)
            return 0

        self.services[s["ReadGeomOffset"]] = read_offset
        self.services[s["SetGeomOffset"]] = lambda x, y, *_: offsets.append((x, y)) or 0
        self.services[s["RotMatrix"]] = lambda rot, *_: angles.append(m.read16(rot + 4)) or 0
        for name in ("ScaleMatrix", "SetRotMatrix", "SetTransMatrix", "BattleModelAddPrims"):
            self.services[s[name]] = lambda *_: 0
        self.services[s["BattleSpriteAnimAdd"]] = lambda desc, *_: brightness.append(m.read8(desc + 4)) or 0
        self.services[s["rcos"]] = lambda *_: 2048
        m.write8(s["g_SuperNovaPair"] + 4, 99)
        for name in ("Spin", "Pair", "Layer"):
            m.write16(slot, 0)
            m.write16(slot + 2, 69)
            self.call(s["MagicDrawSuperNova" + name])
            self.assertEqual(m.read16(slot), 0xFFFF)
            self.assertEqual(offsets[-2:], [(160, 90), (123, 97)])
        self.assertEqual(angles[:3], [276, 552, (-552) & 0xFFFF])
        self.assertEqual(brightness, [99, 64, 64])
        self.assertEqual(m.read16(s["g_SuperNovaSpinningModel"] + 10), 64)

    def test_face_packets(self):
        s, m = self.sym, self.mem
        _, age, offsets, _ = self.face_buffers()
        model, desc, prim, ot, view = 0x80022000, 0x80023000, 0x80024000, 0x80025000, 0x80026000
        # A degenerate face fails the winding test until its age becomes positive.
        m.write_bytes(model, struct.pack("<I8xHH", 8, 3, 0x1FF))
        for i in range(3):
            m.write_bytes(model + 16 + i * 16, struct.pack("<6xBxIHH", 50 + i, 0x43215678, 123, 456))
        m.write_bytes(age, struct.pack("<3h", 0, 19, 20))
        m.write_bytes(desc, struct.pack("<II2xHH", model, 0x80, 71, 0x20))
        m.write32(view + 28, 1024)
        angles, scales = [], []

        def rotate(rot, *_):
            angles.append(struct.unpack("<3h", m.read_bytes(rot, 6)))
            return 0

        def scale(matrix, size, *_):
            scales.append(struct.unpack("<3i", m.read_bytes(size, 12)))
            return 0

        self.services[s["RotMatrix"]] = rotate
        self.services[s["ScaleMatrix"]] = scale
        for render, count in (("MagicAddRingFaces", 1), ("MagicAddSuperNovaFragments", 2)):
            m.write32(ot, 0xFFFFFF)
            end = self.call(s[render], desc, ot, 12, prim, offsets, age, view)
            self.assertEqual(end, prim + 32 * count)
            self.assertEqual(m.read32(ot), (end - 32) & 0xFFFFFF)
            self.assertEqual(m.read32(prim), 0x07FFFFFF)
            self.assertEqual(m.read32(prim + 4), 0x24333333 if count == 1 else 0x24474747)
            self.assertEqual(m.read32(prim + 12), 0x43215678)
            self.assertEqual(m.read32(prim + 20), 0x01BF007B)
            self.assertEqual(m.read16(prim + 28), 456)
            m.write32(desc + 4, 0)  # use the descriptor color for the second pass
        self.assertEqual(scales, [(4096,) * 3, (296,) * 3])
        self.assertEqual(angles, [(a * 256, a * 128, 0) for a in (0, 19, 0, 19, 20)])

    def test_break_rings(self):
        s, m = self.sym, self.mem
        order, age, offset, velocity = self.face_buffers()
        m.write16(s["g_SuperNovaFaceCount"], 80)
        m.write_bytes(order, struct.pack("<80h", *reversed(range(80))))
        for name in ("MulMatrix2", "SetRotMatrix", "SetTransMatrix", "RotTrans"):
            self.services[s[name]] = lambda *_: 0
        drawn = []
        self.services[s["MagicAddRingFaces"]] = lambda desc, *_: drawn.append(m.read32(desc)) or 0
        for model in (6, 7, 8):
            m.write32(s["g_BattleStage"] + (model + 1) * 4, model * 256)
        slot = s["g_BattleEffectSlots"]
        m.write8(s["g_BattlePaused"], 1)
        self.call(s["MagicBreakSuperNovaRings"])
        bones = s["g_BattleStageBones"]
        self.assertEqual([m.read16(bones + 52 * i + 36) for i in (1, 2, 3)], [8, 6, 4])
        self.assertEqual(drawn, [s["g_BattleStage"] + i * 256 for i in (6, 7, 8)])
        self.assertEqual((m.read16(slot + 2), m.read16(age + 158)), (0, 0))
        m.write8(s["g_BattlePaused"], 0)
        for _ in range(40):
            self.call(s["MagicBreakSuperNovaRings"])
        self.assertEqual(m.read16(age), 2)
        self.assertEqual(m.read16(age + 158), 41)
        self.assertEqual(m.read16(velocity + 4), (-1200) & 0xFFFF)
        self.assertEqual(m.read16(offset + 79 * 8 + 4), (-1200) & 0xFFFF)
        for _ in range(20):
            self.call(s["MagicBreakSuperNovaRings"])
        self.assertEqual(m.read16(slot), 0xFFFF)

    def check_timeline_models(self, frame, models, stage_hide):
        s, m = self.sym, self.mem
        if frame in (0, 1, 99, 100, 1377, 1378, 1717):
            for i, model in enumerate(models):
                self.assertEqual(m.read8(model + 0x25), 16 * i | (2 if 100 <= frame < 1378 else 0))
                fade = (2 if i == 4 and frame >= 1 else 0) | (4 if frame >= 1378 else 0)
                self.assertEqual(m.read8(model + 0x3E), 0x80 | fade)
        self.assertEqual(m.read8(stage_hide), 0x87 if 20 <= frame < 1717 else 0x80)
        self.assertEqual(m.read16(s["g_SuperNovaSkyActive"]), int(21 <= frame < 1378))
        for i, model in enumerate(models[:3]):
            delta = 0
            if 1538 <= frame < 1637:
                delta = 5 * (frame - 1538) + (10 if (frame + i) % 2 else -10)
            self.assertEqual(m.read16(model + 0x16C), 1000 + i + delta)

    def check_timeline_callbacks(self, registrations):
        self.assertEqual(registrations, {
            "MagicSortSuperNovaFaces": [2, 481, 1078, 1168],
            "MagicBreakSuperNovaRings": [21],
            "MagicDrawSuperNovaSky": [21],
            "MagicDrawSuperNovaBackdrop": [21],
            "MagicDrawSuperNovaDistant": [21, 21],
            "MagicDrawSuperNovaRising": [111],
            "MagicSpawnSuperNovaStreaks": [161],
            "MagicSpawnSuperNovaGlows": [211],
            "MagicDrawSuperNovaPulse": [236, 266],
            "MagicDrawSuperNovaSpiral": [236, 326, 481, 616, 711, 871],
            "MagicDrawSuperNovaGrowth": [326],
            "MagicPulseWhite": [441, 1358, 1618],
            "MagicBreakSuperNovaShell": [481],
            "MagicDrawSuperNovaFront": [501, 566, 716, 1078, 1168],
            "MagicDrawSuperNovaSlowFlare": [531],
            "MagicDrawSuperNovaComposite": [566],
            "MagicDrawSuperNovaDetail": [616],
            "MagicDrawSuperNovaBase": [616],
            "MagicDrawSuperNovaFragment": [616] * 32,
            "MagicDrawSuperNovaMorph": [711],
            "MagicDrawSuperNovaRay": list(range(811, 841)),
            "MagicDrawSuperNovaFastFlare": [831],
            "MagicFadeFromWhite": [850, 961],
            "MagicDrawSuperNovaBillboard": [871, 871],
            "MagicDrawSuperNovaObject": [871, 871],
            "MagicDrawSuperNovaScenery": [871],
            "MagicDrawSuperNovaTrail": [961],
            "MagicDrawSuperNovaShape": [991],
            "MagicDrawSuperNovaOrb": [1013],
            "MagicDrawSuperNovaWave": [1021],
            "MagicDrawSuperNovaBurst": [1023],
            "MagicDrawSuperNovaImpact": [1031],
            "MagicBreakSuperNovaInner": [1078],
            "MagicBreakSuperNovaOuter": [1168],
            "MagicDrawSuperNovaBody": [1258],
            "MagicDrawSuperNovaCore": [1398],
            "MagicSpawnSuperNovaDebris": [1398],
            "MagicDrawSuperNovaLayer": [1648],
            "MagicDrawSuperNovaPair": [1648],
            "MagicDrawSuperNovaSpin": [1648],
            "MagicDrawSuperNovaStars": [1648],
        })

    def test_disc_timeline(self):
        # This one routine still comes from the disc. Use the original as a behavioral
        # reference for its replacement. Do not count it as a matched function.
        s, m = self.sym, self.mem
        models = [s["g_BattleModels"] + i * 0xB9C for i in range(10)]
        for i, model in enumerate(models):
            m.write8(model + 0x25, 16 * i)  # specialFlags
            m.write8(model + 0x3E, 0x80)  # animControlFlags
            m.write16(model + 0x16C, 1000 + i)  # rootTrans.vz
        # This global is only referenced by the unmatched timeline and moves between builds.
        retail = json.loads((ROOT / "configs/retail" / f"{self.version}.json").read_text())
        scene = retail["units"]["src/common/battle/battle_scene.c"]["addresses"]
        stage_hide = int(scene["g_BattleStageHideFlags"], 16)
        m.write8(stage_hide, 0x80)
        self.call(s["MagicStart"], 0b101, 4)
        timeline = s["MagicRunSuperNova"]
        m.write_bytes(timeline, self.timeline)
        slots = s["g_BattleEffectSlots"]
        m.write16(s["g_BattleEffectCursor"], 3)
        current = slots + 3 * 32
        event = 0x80022000
        banks = [m.read32(s["g_SuperNovaBanks"] + i * 4) for i in range(2)]
        queued, completed, uploads, hits, fades, flashes = [], [], [], [], [], []
        pending = None
        callback_names = {addr: name for name, addr in s.items() if name.startswith("Magic")}
        registrations = defaultdict(list)
        sounds, draws = [], []
        roll = 11999  # exercise nonzero variants and negative ray angles

        def request(kind, *_):
            self.assertEqual(kind, 7)
            self.assertIsNone(pending)
            queued.append(frame)
            return event

        def wait_cd(*_):
            nonlocal pending
            self.assertIsNotNone(pending)
            file, bank = pending
            self.assertLessEqual(len(self.scenes[file]), 0x20000)
            m.write_bytes(bank, self.scenes[file])
            completed.append((frame, file, banks.index(bank)))
            pending = None
            return 0

        def upload(tim, *_):
            self.assertEqual(m.read32(tim), 0x10)
            bank = int(tim >= banks[1])
            file = next(index for _, index, dest in reversed(completed) if dest == bank)
            offset = tim - banks[bank]
            self.assertEqual(self.scenes[file][offset:offset + 4], struct.pack("<I", 0x10))
            uploads.append((frame, file))
            return 0

        # The same battle service entry points are used by all three Disc 3 builds.
        self.services.update({
            0x800D4FA8: request, 0x800C610C: wait_cd, 0x800D2980: upload,
            0x800D5774: lambda target, *_: hits.append((frame, target)) or 0,
            0x800D52A0: lambda level, time, *_: fades.append((frame, level, time)) or 0,
        })
        self.services[0x800D55F4] = lambda *_: sounds.append(frame) or 0
        self.services[s["rand"]] = lambda *_: draws.append(frame) or roll
        for addr in (s["RotMatrix"], s["ApplyMatrixSV"]):
            self.services[addr] = lambda *_: 0

        # Keep the emulated stack clear of the second 128 KiB scene bank.
        def step():
            cpu = R3000(m, GTE())
            cpu.r[29], cpu.r[31] = 0x80080000, HALT_PC
            cpu.run(timeline, services=self.services)

        for frame in range(1718):
            # Child callbacks are recorded but not executed. Reuse their slots each pass.
            self.callbacks = [None] * 4
            m.write_bytes(slots + 4 * 32, bytes(96 * 32))
            if frame in (1, 11, 616, 831, 1378, 1538, 1637, 1678, 1717):
                m.write8(s["g_BattlePaused"], 1)
                step()
                self.assertEqual(m.read16(current + 2), frame)
                self.assertEqual(len(self.callbacks), 4)
                m.write8(s["g_BattlePaused"], 0)
            step()
            if m.read32(event + 12):
                pending = m.read16(event + 16) - 29, m.read32(event + 12)
                m.write32(event + 12, 0)
            if frame == 1646:
                m.write_bytes(m.read32(s["g_SuperNovaWork"]), bytes([0xFF]) * (256 * 12))
            if frame == 1647:
                stars = m.read_bytes(m.read32(s["g_SuperNovaWork"]), 256 * 12)
                self.assertEqual(stars, (bytes(2) + bytes([0xFF]) * 10) * 256)
            self.check_timeline_models(frame, models, stage_hide)
            for i, callback in enumerate(self.callbacks):
                if not callback:
                    continue
                registrations[callback_names[callback]].append(frame)
                if callback == s["MagicDrawSuperNovaFragment"]:
                    index = i - 6  # detail and base precede the fragment batch
                    slot = slots + i * 32
                    # ApplyMatrixSV is stubbed so we see the position before rotation.
                    pos = (130 * index - 580, 2 * (roll % 500) - 500, 1000 + 2 * (roll % 2500))
                    self.assertEqual(struct.unpack("<3h", m.read_bytes(slot + 4, 6)), pos)
                    self.assertEqual(struct.unpack("<3h", m.read_bytes(slot + 12, 6)), (roll % 1024,) * 3)
                    self.assertEqual(m.read16(slot + 22), roll % 3)
                    self.assertEqual(m.read16(slot + 26), 45 + 3 * index // 2)
                if callback == s["MagicDrawSuperNovaRay"]:
                    slot = slots + i * 32
                    angles = (512 - roll % 1024, 0, roll % 4096)
                    self.assertEqual(struct.unpack("<3h", m.read_bytes(slot + 12, 6)), angles)
                    self.assertEqual(m.read16(slot + 24), 24576 + roll % 7936)
                if callback in (s["MagicPulseWhite"], s["MagicFadeFromWhite"]):
                    flashes.append((frame, callback == s["MagicPulseWhite"], m.read16(slots + i * 32 + 22)))
            self.assertEqual(m.read16(current + 2), frame + 1)
            self.assertEqual(m.read8(s["g_BattleMenuLocked"]), int(frame < 1717))

        self.assertEqual(queued, [1, 11, 461, 471, 546, 596, 851, 861, 873, 993, 1007, 1021, 1378, 1388, 1638, 1708])
        self.assertEqual([t for t, _, _ in completed],
                         [11, 20, 470, 480, 565, 615, 861, 870, 990, 1007, 1012, 1031, 1388, 1397, 1647, 1717])
        self.assertEqual([k for _, k, _ in completed], list(range(16)))
        self.assertEqual([b for _, _, b in completed], [0, 1, 0, 1, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 1, 1])
        self.assertEqual(Counter(uploads), {
            (11, 0): 4, (20, 1): 4, (480, 3): 2, (565, 4): 2, (615, 5): 2, (710, 5): 1,
            (870, 7): 6, (990, 8): 1, (1012, 9): 5, (1397, 13): 2, (1647, 14): 3, (1717, 15): 1,
        })
        self.assertEqual(Counter(draws), {21: 200 * 5, 616: 32 * 6, **{i: 3 for i in range(811, 841)}})
        self.assertEqual(sounds, [2, 21, 21, 111, 161, 236, 326, 341, 441, 481, 511, 531, 566, 656, 686,
                                  691, 696, 711, 711, 781, 811, 871, 961, 991, 1021, 1398, 1648, 1648])
        self.check_timeline_callbacks(registrations)
        self.assertEqual(flashes, [(441, True, 60), (850, False, 40), (961, False, 20),
                                   (1358, True, 60), (1618, True, 50)])
        self.assertEqual(hits, [(1678, 0), (1678, 2)])
        self.assertEqual(fades, [(1648, 4096, 1), (1717, 0, 30)])
        self.assertEqual(m.read16(current), 0xFFFF)


class SuperNovaUSA(SuperNova):
    version = "USA"


class SuperNovaPAL(SuperNova):
    version = "PAL"


if __name__ == "__main__":
    unittest.main()
