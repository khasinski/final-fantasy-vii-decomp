"""Load linked PS1 images and invoke their routines in isolated R3000 memory."""

import json
import struct
import unittest
from functools import cache
from pathlib import Path
from types import SimpleNamespace

import yaml
from elftools.elf.elffile import ELFFile

from check_layouts import measure
from retail import BOOT
from verify_nonmatching_equiv import GTE, HALT_PC, PSXMemory, R3000


def game_layout(version, expressions, *, header="battle/battle_private.h"):
    demo = "SAMPLER" if version == "SAMPLER" else "PREVIEWS"
    return measure(demo, version, expressions, header=header)


def constants(version, names):
    return SimpleNamespace(**dict(zip(names, game_layout(version, names))))


def offsets(version, record, fields, **options):
    names = fields.split()
    expressions = [f"__builtin_offsetof({record}, {field})" for field in names]
    return SimpleNamespace(**dict(zip(names, game_layout(version, expressions, **options))))


@cache
def symbols(path):
    with path.open("rb") as f:
        table = ELFFile(f).get_section_by_name(".symtab")
        return {s.name: s["st_value"] for s in table.iter_symbols() if s.name and s["st_shndx"] != "SHN_UNDEF"}


@cache
def demo_gp(version):
    config = yaml.safe_load(Path("configs", version, "main.yaml").read_text())
    return config["options"]["gp_value"]


@cache
def demo_origin(version, name):
    config = yaml.safe_load(Path("configs", version, "overlays", name + ".yaml").read_text())
    for segment in config["segments"]:
        if isinstance(segment, dict) and segment.get("type") == "code":
            return segment["vram"]
    raise ValueError(f"{version}/{name}: missing code segment")


def profile_suite(loader, demo=None, retail=None):
    """Run the demo case once and a separate subclass for each Disc 1 build."""
    suite = unittest.TestSuite()
    if demo:
        suite.addTests(loader.loadTestsFromTestCase(demo))
    base = retail or demo
    for version in BOOT:
        name = f"{(demo or retail).__name__}_{version}"
        case = type(name, (base,), {"version": version, "__module__": base.__module__})
        suite.addTests(loader.loadTestsFromTestCase(case))
    return suite


class LinkedGame(unittest.TestCase):
    version = "PREVIEWS"

    @classmethod
    def load_game(cls, *overlays):
        """Keep immutable images for the fixture. Every test starts with fresh RAM."""
        build = Path("build", cls.version)
        if cls.version in ("PREVIEWS", "SAMPLER"):
            main = build / "main.exe"
            if not main.exists():
                raise unittest.SkipTest("run make verify-all first")
            cls.gp = demo_gp(cls.version)
            cls.images = {0x80010000: main.read_bytes()[0x800:]}
        else:
            main = build / "link/main/module.bin"
            if not main.exists():
                raise unittest.SkipTest(f"run retail_link.py {cls.version} first")
            cls.disc = json.loads((build / "disc.json").read_text())
            cls.gp = cls.disc["gp"]
            cls.images = {cls.disc["modules"]["main"]["origin"]: main.read_bytes()}
        cls.main = symbols(main.with_suffix(".elf"))
        cls.entry = {}
        cls.sym = cls.main.copy()
        for name in overlays:
            origin, path = cls.overlay(name)
            cls.images[origin] = path.read_bytes()
            cls.entry[name] = symbols(path.with_suffix(".elf"))
            cls.sym.update(cls.entry[name])

    @classmethod
    def overlay(cls, name):
        build = Path("build", cls.version)
        if cls.version in ("PREVIEWS", "SAMPLER"):
            return demo_origin(cls.version, name), build / "overlays" / name / f"{name}.bin"
        return cls.disc["modules"][name]["origin"], build / "link" / name / "module.bin"

    def setUp(self):
        self.services = {}
        self.mem = m = PSXMemory()
        for address, data in self.images.items():
            m.write_bytes(address, data)

    def load_overlay(self, name):
        origin, path = self.overlay(name)
        self.mem.write_bytes(origin, path.read_bytes())
        return symbols(path.with_suffix(".elf"))

    def silence(self, address):
        # Return without entering the sound driver. Only the test's RAM image is changed.
        self.mem.write_bytes(address, struct.pack("<II", 0x03E00008, 0))  # jr ra, nop

    def call(self, address, *args, gte=None):
        cpu = R3000(self.mem, GTE() if gte is None else gte)
        cpu.r[28:30] = [self.gp, 0x801F0000]
        cpu.r[31] = HALT_PC
        # o32 puts the first four arguments in registers and reserves their stack slots.
        for i, value in enumerate(args):
            if i < 4:
                cpu.r[4 + i] = value
            else:
                self.mem.write32(cpu.r[29] + 4 * i, value)
        cpu.run(address, services=self.services)
        return cpu.r[2]


class LinkedBattle(LinkedGame):
    """The later battle engine uses the PS1 scratchpad as BattleCurrentAction."""
    scratch = 0x1F800000

    @classmethod
    def setUpClass(cls):
        cls.load_game("battle")
        cls.later = cls.version not in ("PREVIEWS", "JP")

    def setUp(self):
        super().setUp()
        self.mem.write32(self.sym["g_CurrentAction"], self.scratch)

    def set_action(self, **fields):
        for name, value in fields.items():
            self.mem.write32(self.scratch + getattr(self.action, name), value)

    def get_action(self, name):
        return self.mem.read32(self.scratch + getattr(self.action, name))
