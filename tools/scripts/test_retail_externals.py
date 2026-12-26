"""Reproduce the external symbol proofs after make verify-retail (local discs required)."""

import hashlib
import json
import os
import re
import struct
import subprocess
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

from retail import BOOT, address_map
from retail_match import CONFIG, effect_externals, link

SYMBOLS = Path("reference/ff7-decomp/config/symbols.main.us.txt")

# The command sequence distinguishes similar GTE entry points. In particular
# RotAverage3 returns OTZ from AVSZ3, whereas RotAverageNclip3 also runs NCLIP.
GTE = {
    "gteMIMefunc": (0x3D,),  # GPF in a loop adding scaled SVECTORs
    "LoadAverageShort12": (0x3D, 0x3E),  # GPF, GPL
    "DpqColor": (0x10,),  # DPCS
    "DpqColor3": (0x2A,),  # DPCT
    "RotTransSV": (0x12,),  # MVMVA, short stores of IR1 and IR2
    "RotTransPers3": (0x30,),  # RTPT, return SZ3 >> 2
    "RotAverage3": (0x30, 0x2D),
    "RotAverage4": (0x30, 0x01, 0x2E),
}
# Only these three JALs have relocatable operands in the SDK routines below.
CALLS = {"SetDrawArea": ("get_cs", "get_ce"), "SetDrawOffset": ("get_ofs",)}
OTHER = {"ReadGeomOffset", "ScaleMatrixL", "AddPrims", "CatPrim", "SetDrawMove"}
RENDERER = "BattleModelAddPrimsMoved"
# The vector that BattleLookAt gets as the direction up.
CAMERA_UP = "g_BattleCameraUp"
# Its first call in BattleUpdateCameraMatrix.
LOOK_AT_CALL = {"JP": 0x800BBF28}


def image(version, module):
    info = json.loads((Path("build") / version / "disc.json").read_text())["modules"][module]
    data = Path(info["path"]).read_bytes()
    if hashlib.sha1(data).hexdigest() != json.loads(address_map(version).read_text())["modules"][module]:
        raise ValueError(f"{version}: unexpected {module} image")
    return data, info["origin"]


def symbols(path):
    return {name: int(addr, 16) for name, addr in re.findall(
        r"^(\w+)\s*=\s*(0x[\da-fA-F]+);", path.read_text(), re.M
    )}


def unique_offset(data, body):
    """The first match alone is insufficient, including for overlapping copies."""
    offset = data.index(body)
    if offset % 4 or data.find(body, offset + 1) != -1:
        raise ValueError("ambiguous or unaligned function")
    return offset


def sdk_body(data, offset):
    # All selected routines return through one jr ra. Include its delay slot.
    words = []
    for pos in range(offset, offset + 0x200, 4):
        words.append(struct.unpack_from("<I", data, pos)[0])
        if len(words) >= 2 and words[-2] == 0x03E00008:
            return words
    raise ValueError("missing return")


class RetailExternals(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.approved = json.loads((CONFIG / "externals.json").read_text())
        cls.names = symbols(SYMBOLS)

    def test_sdk(self):
        us, origin = image("USA", "main")
        self.assertEqual(set(self.approved), set(BOOT))
        for version in BOOT:
            data, base = image(version, "main")
            saved = self.approved[version]
            self.assertEqual(set(saved), GTE.keys() | CALLS.keys() | OTHER | {RENDERER, CAMERA_UP})
            for name in sorted(set(saved) - {RENDERER, CAMERA_UP}):
                with self.subTest(version=version, name=name):
                    start = self.names[name]
                    words = sdk_body(us, start - origin)
                    self.check_operations(name, words)
                    calls = [i for i, w in enumerate(words) if w >> 26 == 3]
                    helpers = CALLS.get(name, ())
                    self.assertEqual(len(calls), len(helpers))
                    # Anchor on the invariant prefix. Re-encode every JAL at
                    # the original relative distance and compare all 32 bits.
                    prefix = words[:calls[0]] if calls else words
                    offset = unique_offset(data, struct.pack(f"<{len(prefix)}I", *prefix))
                    entry = base + offset
                    for i, helper in zip(calls, helpers):
                        target = self.names[helper]
                        self.assertEqual(words[i], 0x0C000000 | ((target >> 2) & 0x3FFFFFF))
                        dest = entry + target - start
                        words[i] = 0x0C000000 | ((dest >> 2) & 0x3FFFFFF)
                    self.assertEqual(words, sdk_body(data, offset))
                    self.assertEqual(saved[name], hex(entry))

    def test_camera_up(self):
        """The fourth argument of the first BattleLookAt call, and {0, -4096, 0, 0} in the data."""
        for version in BOOT:
            with self.subTest(version=version):
                data, base = image(version, "battle")
                call = LOOK_AT_CALL.get(version, 0x800BB788) - base
                words = struct.unpack_from("<16I", data, call - 56)
                self.assertEqual(words[14] >> 26, 3)
                # lui a3 and addiu a3, the last of them possibly in the delay slot
                high = [w & 0xFFFF for w in words if w >> 16 == 0x3C07]
                low = [w & 0xFFFF for w in words if w >> 16 == 0x24E7]
                self.assertEqual((len(high), len(low)), (1, 1))
                address = (high[0] << 16) + (low[0] ^ 0x8000) - 0x8000
                self.assertEqual(self.approved[version][CAMERA_UP], hex(address))
                # g_BattleOrigin (four halfwords) comes before it.
                vectors = struct.unpack_from("<4h4i", data, address - 8 - base)
                self.assertEqual(vectors, (0, 0, 0, 0, 0, -4096, 0, 0))

    def check_operations(self, name, words):
        commands = tuple(w & 63 for w in words if w >> 25 == 0x25)
        self.assertEqual(commands, GTE.get(name, ()))
        if name == "RotTransSV":
            self.assertIn(0xE8AB0004, words)  # swc2 IR3,4(a1)
            self.assertIn(0xA4A20000, words)  # sh v0,0(a1)
            self.assertIn(0xA4A30002, words)  # sh v1,2(a1)
        elif name == "ReadGeomOffset":
            self.assertEqual(words[:2], [0x4848C000, 0x4849C800])  # OFX, OFY
        elif name == "ScaleMatrixL":
            # Nine matrix components times three row scales, converted from Q12.
            self.assertEqual(sum(w & 0xFC00003F == 0x19 for w in words), 9)
            self.assertEqual(sum(w & 0xFC0007FF == 0x303 for w in words), 9)
        elif name in ("AddPrims", "CatPrim"):
            self.assertIn(0xFF00, [w & 0xFFFF for w in words if w >> 26 == 15])
            self.assertEqual(sum(w >> 26 == 43 for w in words), 2 if name == "AddPrims" else 1)
        elif name == "SetDrawMove":
            self.assertIn(0x34020005, words)  # five words, VRAM-to-VRAM command
            self.assertIn(0x3C028000, words)

    def test_battle_renderer(self):
        # This is hand-written assembly. It supplies an address, never C progress.
        assembler = os.environ.get("FF7D_CROSS", "mipsel-linux-gnu-") + "as"
        with TemporaryDirectory() as tmp:
            obj = Path(tmp) / "draw.o"
            subprocess.run([assembler, "-EL", "-G0", "-march=r3000", "-mtune=r3000",
                            "-32", "-no-pad-sections", "-Iinclude", "-o", obj,
                            "src/PREVIEWS/overlays/battle/battle_draw2.s"], check=True)
            demo = symbols(Path("configs/PREVIEWS/overlays/sym.battle.txt"))[RENDERER]
            code = link(obj, {"addresses": {".text": hex(demo)}})
            # Entry through the first loop, before the two absolute return labels.
            for version in BOOT:
                with self.subTest(version=version):
                    data, origin = image(version, "battle")
                    offset = unique_offset(data, code[:0x80])
                    address = hex(origin + offset)
                    relocated = link(obj, {"addresses": {".text": address}})
                    self.assertEqual(data[offset:offset + len(code)], relocated)
                    self.assertEqual(self.approved[version][RENDERER], address)

    def test_linked_battle(self):
        for version in BOOT:
            with self.subTest(version=version):
                plan = json.loads(address_map(version).read_text())
                report = json.loads((Path("build") / version / "matched.json").read_text())
                _, base = image(version, "battle")
                common = effect_externals(plan, report["matches"], base, version=version)
                for name, address in self.approved[version].items():
                    self.assertEqual(common[name], address)
                for name, usa in (("BattleModelDeactivate", 0x800B8E48),
                                  ("BattleWaitCdrom", 0x800C610C),
                                  ("BattleSpawnKeyframeEffectAt", 0x800D4D6C)):
                    self.assertIn(name, common)
                    if version == "USA":
                        self.assertEqual(common[name], hex(usa))
                # The counter is data just before the bit reader, not its entry point.
                mask = int(common["g_BattleTrianglesTested"], 16)
                self.assertEqual(mask + 4, int(common["BattleModelAnimReadDynamicFrameOffsBits"], 16))
                if version == "USA":
                    self.assertEqual(mask, 0x800D3544)


if __name__ == "__main__":
    unittest.main()
