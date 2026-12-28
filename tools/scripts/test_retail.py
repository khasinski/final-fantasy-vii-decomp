"""Small synthetic fixtures for the retail reader and match locator. No disc required."""

import gzip
import hashlib
import io
import json
import os
import shutil
import struct
import subprocess
import sys
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

from check_data_names import is_model, shared_addresses, wrong_models
from check_declarations import agree, chosen, declarations, differences
from check_retail_names import reference_names
from effect_progress import function_bytes
from function_signatures import reviewed_signatures
from extract_assets import (
    in_version,
    model_size,
    pages_size,
    place_assets,
    tim_size,
    unit_size,
    write_assets,
)
from magic_assets import ASSET_LIST, Asset, Overlay, check, describe, find_assets, stale_rows
from merge_retail_maps import drop_missing
from retail_data import (
    Ranges,
    agrees,
    alignment,
    asset_spans,
    check_asset_names,
    check_variables,
    contradictions,
    empty_tail,
    extra_modules,
    find_data,
    infer_object,
    known_places,
    local_names,
    link_data,
    listed,
    loose_pointers,
    match_assembly,
    module_assets,
    names_for,
    split_assets,
    unique_position,
)
from retail_link import finish
from retail_match import (
    add_constant_pointers,
    check_effect_symbols,
    check_group,
    check_jump_tables,
    check_sprite_animation,
    compile_unit,
    constant_pointers,
    demo_asset_modules,
    disc_size,
    effect_addresses,
    effect_assets,
    effect_externals,
    find_groups,
    fixed_bytes,
    function_addresses,
    infer,
    infer_beside,
    infer_whole,
    jump_tables,
    link,
    load_module,
    locate,
    map_symbols,
    module_for,
    not_in_maps,
    object_code,
    prepare_retail_assets,
    run,
)
from spain_revision import descriptions

from retail import BOOT, effect_units, header, identify, layout, read_directory, unpack


def fixture(name):
    image = bytearray(2352 * 21)

    def sector(i):
        start = i * 2352 + 24
        return memoryview(image)[start : start + 2048]

    def record(label, lba, size):
        row = bytearray(33 + len(label))
        row[0] = len(row)
        struct.pack_into("<I", row, 2, lba)
        struct.pack_into("<I", row, 10, size)
        row[32] = len(label)
        row[33:] = label
        return row

    sector(16)[:7] = b"\x01CD001\x01"
    sector(16)[156:190] = record(b"\0", 17, 2048)
    config = f"BOOT = cdrom:\\{name};1\r\n".encode()
    records = record(b"SYSTEM.CNF;1", 18, len(config)) + record(
        name.encode() + b";1", 19, 2048
    )
    sector(17)[: len(records)] = records
    sector(18)[: len(config)] = config
    return io.BytesIO(image)


class RetailTests(unittest.TestCase):
    def test_effect_binding(self):
        plan = {
            "units": {
                "first": {"addresses": {"rsin": "0x80039a74", "other": "0x80011000"}},
                "second": {"groups": [{"addresses": {"other": "0x80011100"}}]},
            }
        }
        common = effect_externals(plan)
        self.assertEqual(common, {"rsin": "0x80039a74"})
        local = {".text": "0x801b0040", "MagicUpdateCamera": "0x801b0060"}
        rel = [(0, 4, 1, "rsin", 0), (12, 4, 2, "MagicUpdateCamera", 0)]
        self.assertEqual(effect_addresses(rel, common, local), {**local, **common})
        with self.assertRaisesRegex(ValueError, "overlay-local"):
            effect_addresses(rel, common, dict(local, rsin="0x80012340"))
        with self.assertRaisesRegex(ValueError, "unresolved"):
            effect_addresses(rel + [(16, 4, 3, "other", 0)], common, local)

    def test_animation_register_uses_battle_address(self):
        symbol = "MagicAnimationRegister"
        rel = [(0, 4, 1, symbol, 0)]
        common = {symbol: "0x800d5444"}
        local = {".text": "0x801b0200"}
        self.assertEqual(effect_addresses(rel, common, local), {**local, **common})
        with self.assertRaisesRegex(ValueError, "overlay-local"):
            effect_addresses(rel, common, {**local, symbol: "0x801b0100"})

    def test_internal_battle_callback(self):
        symbol = "BattleModelScaleTick"
        unit = {"module": "battle", "offset": "0x200", "symbols": {symbol: [32, 220]}}
        plan = {"units": {}}
        rows = [unit, dict(unit, module="magic_other", offset="0x300")]
        self.assertEqual(
            effect_externals(plan, rows, 0x800A0000), {symbol: "0x800a0220"}
        )
        # A conflicting reference must never silently override the linked body.
        plan["units"]["caller"] = {"addresses": {symbol: "0x800a0420"}}
        self.assertNotIn(symbol, effect_externals(plan, rows, 0x800A0000))

    def test_partial_battle_unit(self):
        row = {"module": "battle", "offset": "0x18e48", "function": "BattleModelDeactivate"}
        rows = [row, dict(row, module="world", offset="0x20")]
        self.assertEqual(
            effect_externals({"units": {}}, rows, 0x800A0000),
            {"BattleModelDeactivate": "0x800b8e48"},
        )

    def test_external_conflict(self):
        plan = {"units": {"caller": {"addresses": {"RotAverage3": "0x8003bdfc"}}}}
        with patch("retail_match.CONFIG") as cfg:
            (cfg / "externals.json").read_text.return_value = (
                '{"USA": {"RotAverage3": "0x8003bd1c", "RotTransSV": "0x8003badc"}}'
            )
            self.assertEqual(effect_externals(plan, version="USA"), {"RotTransSV": "0x8003badc"})

    def test_sprite_frame_limit(self):
        origin = 0x801B0000
        data = (origin + 12).to_bytes(4, "little") + bytes(16)
        impact = {
            "g_MagicImpact": hex(origin),
            "g_MagicImpactFrameCount": hex(origin + 16),
        }
        drift = {"g_MagicDrift": hex(origin), "g_MagicDriftFrames": hex(origin + 12)}
        check_sprite_animation(impact, data, origin)
        check_sprite_animation(drift, data, origin)
        with self.assertRaisesRegex(ValueError, "frame limit"):
            check_sprite_animation(
                dict(impact, g_MagicImpactFrameCount=hex(origin + 12)), data, origin
            )
        with self.assertRaisesRegex(ValueError, "header outside"):
            check_sprite_animation(drift, data[:-1], origin)
        with self.assertRaisesRegex(ValueError, "descriptor outside"):
            check_sprite_animation(impact, data[:8], origin)

    def test_effect_callback_and_definition(self):
        known = {}
        check_effect_symbols(
            known, {".text": "0x801b0000", "MagicUpdateCamera": "0x801b0060"}, {}
        )
        check_effect_symbols(
            known, {".text": "0x801b0040"}, {"MagicUpdateCamera": (32, 80)}
        )
        with self.assertRaisesRegex(ValueError, "disagrees"):
            check_effect_symbols(
                known, {".text": "0x801b0040"}, {"MagicUpdateCamera": (36, 80)}
            )

    def test_effect_byte_count(self):
        row = {"source": "a.c", "bytes": 8, "symbols": {"a": (0, 4), "b": (4, 4)}}
        bodies = [body for _, body in function_bytes(row, b"abcdabcd")]
        self.assertEqual(sum(map(len, bodies)), 8)
        self.assertEqual(sum(map(len, set(bodies))), 4)
        for invalid in [(0, 4), (5, 3), (4, 0), (4, 3), (4, 8)]:
            row["symbols"]["b"] = invalid
            with self.assertRaises(ValueError):
                list(function_bytes(row, b"abcdabcd"))

    def test_effect_assets_follow_the_version(self):
        listing = [
            "magic_choco0 0x801B2094 u_long 32952 g_Choco0Texture",
            "magic_choco0 0x801D269C u_long 19510 g_Choco0Model",
            "magic_fire 0x801B039C u_long 16424 g_FireTexture",
        ]
        for version, texture, model in (
            ("JP", 0x801B2094, 0x801D269C),
            ("JP_INT", 0x801B2074, 0x801D267C),
            ("USA", 0x801B2074, 0x801D267C),
            ("PAL", 0x801B2074, 0x801D267C),
        ):
            rows = effect_assets(listing, "magic_choco0", version)
            self.assertEqual([int(r[1], 16) for r in rows], [texture, model])
            rows = effect_assets(listing, "magic_fire", version)
            self.assertEqual(rows, [listing[2].split()])

    def test_verify_requires_a_reviewed_map(self):
        with TemporaryDirectory() as tmp:
            profile = Path(tmp)
            (profile / "candidate.json").write_text('{"exe":"abc"}')
            with (
                patch(
                    "retail_match.address_map", return_value=profile / "missing.json"
                ),
                self.assertRaisesRegex(ValueError, "missing reviewed map"),
            ):
                run(str(profile), {"sha1": "abc"}, "verify")
            with (
                patch(
                    "retail_match.address_map", return_value=profile / "candidate.json"
                ),
                self.assertRaisesRegex(ValueError, "wrong executable revision"),
            ):
                run(str(profile), {"sha1": "xyz"}, "verify")

    def test_japanese_overlay_layout(self):
        for version in BOOT:
            folder = "FIELD" if version == "JP" else "MINI"
            self.assertEqual(
                layout(version)["submar"], (folder + "/SUBMAR.BIN", 0x800A0000)
            )
            self.assertEqual(layout(version)["world"][0], "WORLD/WORLD.BIN")

    def test_signed_relocations(self):
        source = struct.pack("<3I", 0x3C020000, 0x24420004, 0x8F830000)
        target = struct.pack("<3I", 0x3C02800B, 0x2442F004, 0x8F83FFFC)
        rel = [(0, 5, 1, "x", 0), (4, 6, 1, "x", 0), (8, 7, 2, "y", 0)]
        result = infer(source, rel, target, 0x800A0000, 0x80011000)
        self.assertEqual(result["addresses"]["x"], "0x800af000")
        self.assertEqual(result["addresses"]["y"], "0x80010ffc")
        with self.assertRaisesRegex(ValueError, "unknown gp"):
            infer(source, rel, target, 0x800A0000, 0)
        with self.assertRaisesRegex(ValueError, "unpaired"):
            infer(source[4:8], [(0, 6, 1, "x", 0)], target, 0x800A0000, 0)

    def test_library_file_beside_its_neighbours(self):
        # The same function three times: only the place beside a neighbour tells them apart.
        text = struct.pack("<8I", *range(1, 7), 0x03E00008, 0)
        code = (text, [], {"f": (0, 32)})
        first = 0x800  # behind the header of the executable
        target = bytes(first) + text * 3 + bytes(32)

        def place(before, after, taken=()):
            neighbours = [n and (first + n[0], first + n[1]) for n in (before, after)]
            ranges = [(first + a, first + b) for a, b in taken]
            entry = infer_beside(code, neighbours, target, {"origin": 0x80010000}, 0, ranges)
            return entry["addresses"][".text"]

        self.assertEqual(place((0, 32), None), "0x80010820")
        self.assertEqual(place(None, (96, 128)), "0x80010840")
        for args in (
            (None, None),
            ((64, 96), None),  # other instructions behind it
            ((0, 32), None, [(32, 64)]),  # taken by another file
        ):
            with self.assertRaisesRegex(ValueError, "beside"):
                place(*args)

    def test_function_filter(self):
        body = bytes(range(32))
        code = (body, [], {"f": (0, 32), "tiny": (0, 16)})

        def groups(target, occupied=()):
            return find_groups(
                code, target, {"origin": 0x800A0000}, 0, "test", occupied
            )

        self.assertEqual(groups(body + body), [])
        self.assertEqual(groups(b"x" + body), [])
        self.assertEqual(groups(body, [(28, 36)]), [])
        self.assertEqual(groups(body)[0]["functions"], {"f": [0, 32]})

    def test_relink_one_function(self):
        cross = os.environ.get("FF7D_CROSS", "mipsel-linux-gnu-")
        if not all(shutil.which(cross + cmd) for cmd in ("as", "ld")):
            self.skipTest("MIPS binutils unavailable")
        with TemporaryDirectory() as tmp:
            obj = Path(tmp) / "unit.o"
            subprocess.run(
                [cross + "as", "-EL", "-march=r3000", "-o", obj, "-"],
                check=True,
                input=b""".set noreorder
.text
.ent unrelated
unrelated:
jal missing
nop
.end unrelated
.ent selected
selected:
lui $2,%hi(counter)
lw $2,%lo(counter)($2)
nop
addiu $2,$2,2
sll $3,$2,4
addu $2,$3,$2
jr $31
nop
.end selected
""",
            )
            original = obj.read_bytes()
            code = object_code(obj)
            info = {"origin": 0x800A0000}
            data = (
                bytes(16) + struct.pack("<II", 0x3C02800B, 0x8C42F004) + code[0][16:40]
            )
            (group,) = find_groups(code, data, info, 0, "test", [])
            self.assertEqual(
                group["addresses"], {".text": "0x800a0008", "counter": "0x800af004"}
            )

            def check(target):
                return check_group(obj, code, group, "test", target, info, [])

            self.assertEqual(check(data), [("selected", 16, 32)])
            self.assertEqual(obj.read_bytes(), original)
            with self.assertRaisesRegex(ValueError, "differs"):
                check(data[:-1] + b"x")
            with self.assertRaisesRegex(ValueError, "overlapping"):
                check_group(obj, code, group, "test", data, info, [(44, 48)])
            del group["addresses"]["counter"]
            with self.assertRaisesRegex(ValueError, "missing relocation target"):
                check(data)
            group["functions"]["selected"][1] -= 4
            with self.assertRaisesRegex(ValueError, "boundaries"):
                check(data)

    def assemble(self, folder, source):
        cross = os.environ.get("FF7D_CROSS", "mipsel-linux-gnu-")
        if not all(shutil.which(cross + cmd) for cmd in ("as", "ld")):
            self.skipTest("MIPS binutils unavailable")
        obj = Path(folder) / "unit.o"
        subprocess.run(
            [cross + "as", "-EL", "-march=r3000", "-no-pad-sections", "-o", obj, "-"],
            check=True,
            input=source,
        )
        return obj

    def test_constant_pointers(self):
        """A variable that only a constant names gets its address from the constant in the target."""
        source = b""".set noreorder
.text
.globl reader
reader:
lui $2,%hi(table)
jr $31
addiu $2,$2,%lo(table)
.section .rodata
.word 7
table:
.word g_MagicTexture+8, rsin, table
"""
        origin = 0x801B0000
        with TemporaryDirectory() as tmp:
            pointers = constant_pointers(self.assemble(tmp, source))
        self.assertEqual(pointers, [(4, "g_MagicTexture", 8), (8, "rsin", 0)])
        target = bytes(20) + struct.pack("<I", origin + 0x108)
        addresses = {".text": hex(origin), ".rodata": hex(origin + 16)}
        add_constant_pointers(pointers, addresses, target, origin)
        self.assertEqual(addresses["g_MagicTexture"], hex(origin + 0x100))
        self.assertNotIn("rsin", addresses)  # of the engine: every effect must agree on it
        add_constant_pointers(pointers, {"g_MagicTexture": "0x801b0004"}, b"", origin)  # the code shows it
        for places, end in (({".text": hex(origin)}, 24), ({".rodata": hex(origin + 16)}, 23)):
            with self.assertRaisesRegex(ValueError, "constants with g_MagicTexture"):
                add_constant_pointers(pointers, places, target[:end], origin)

    def test_missing_delay_slot(self):
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "module.bin"
            info = {"path": path, "size": 8}
            path.write_bytes(struct.pack("<II", 0x24020001, 0x03E00008))
            self.assertEqual(load_module(info), path.read_bytes() + bytes(4))
            self.assertEqual(disc_size(info, 0, 12), 8)
            self.assertEqual(disc_size(info, 0, 4), 4)
            path.write_bytes(struct.pack("<II", 0x03E00008, 0))
            self.assertEqual(load_module(info), path.read_bytes())

    def test_short_function_between_neighbours(self):
        def function(name, first):
            body = "".join(f"addiu $2,$2,{first + i}\n" for i in range(8))
            return f".ent {name}\n{name}:\n{body}jr $31\nnop\n.end {name}\n"

        with TemporaryDirectory() as tmp:
            empty = ".ent empty\nempty:\njr $31\nnop\n.end empty\n"
            source = (
                ".set noreorder\n.text\n"
                + function("before", 10)
                + empty
                + function("after", 30)
            )
            code = object_code(self.assemble(tmp, source.encode()))
            text = code[0]
            info = {"origin": 0x800A0000}
            (group,) = find_groups(code, bytes(8) + text, info, 0, "test", [])
            self.assertEqual(group["functions"]["empty"], [40, 8])
            # Equal functions have no unique position, but a run of them has
            twins = function("one", 50) + function("two", 50)
            source = function("before", 10) + twins + function("after", 30)
            source = ".set noreorder\n.text\n" + source
            run_code = object_code(self.assemble(tmp, source.encode()))
            (group,) = find_groups(run_code, bytes(8) + run_code[0], info, 0, "t", [])
            self.assertEqual(group["functions"]["one"], [40, 40])
            self.assertEqual(group["functions"]["two"], [80, 40])
            # With other code in between the neighbours no longer fix its place
            moved = text[:48] + bytes(4) + text[48:]
            groups = find_groups(code, moved, info, 0, "test", [])
            self.assertFalse(any("empty" in g["functions"] for g in groups))
            changed = text[:40] + bytes(8) + text[48:]
            (group,) = find_groups(code, changed, info, 0, "test", [])
            self.assertNotIn("empty", group["functions"])

    def test_data_padding(self):
        data = bytes([1, 2, 3, 4, 5, 0, 0, 0])

        def size(target):
            return infer_object(data, [], 0, 8, target, 0)[0]

        self.assertEqual(size(data), 8)
        self.assertEqual(size(bytes([1, 2, 3, 4, 5, 9, 8, 0])), 5)
        self.assertEqual(size(bytes([1, 2, 3, 4, 5, 0, 8, 7])), 6)
        with self.assertRaisesRegex(ValueError, "contents"):
            size(bytes([1, 2, 3, 4, 6, 0, 0, 0]))
        self.assertEqual(size(data[:6]), 6)
        for cut in (0, 4):
            with self.assertRaisesRegex(ValueError, "outside"):
                size(data[:cut])
        with self.assertRaisesRegex(ValueError, "outside"):
            infer_object(data, [(4, "pointer", 0)], 0, 8, data[:6], 0)

    def test_garbage_only_up_to_the_next_word(self):
        """Wrong values must not pass for the garbage of Sony's assembler."""
        data = bytes([1, 2, 3, 0, 0, 7])
        for end, target in ((5, [1, 2, 3, 9, 8]), (6, [1, 2, 3, 9, 8, 7])):
            with self.assertRaisesRegex(ValueError, "contents"):
                infer_object(data[:end - 1] + bytes(1), [], 0, end, bytes(target), 0)
        # One byte aligns a short, and zeros with garbage would fit nearly anything
        self.assertEqual(infer_object(b"\1\0", [], 0, 2, b"\1\5", 0)[0], 1)
        with self.assertRaisesRegex(ValueError, "contents"):
            infer_object(bytes(4), [], 0, 4, bytes([0, 5, 6, 7]), 0)

    def test_constant_is_no_address(self):
        """lui and addiu with a constant look like the address of a variable."""
        source = struct.pack("<2I", 0x3C020000, 0x24420000)
        rel = [(0, 5, 1, "x", 0), (4, 6, 1, "x", 0)]
        with self.assertRaisesRegex(ValueError, "x would be at 0x10001, outside RAM"):
            infer(source, rel, struct.pack("<2I", 0x3C020001, 0x24420001), 0x800A0000, 0)

    def test_missing_source_and_section(self):
        """A map may name a file that is gone, or one that no longer has code or data."""
        with self.assertRaisesRegex(RuntimeError, "gone.c does not exist.*discover"):
            compile_unit(Path("src/retail/test/gone.c"), "USA", Path("build/USA"), {}, b"")
        with TemporaryDirectory() as tmp:
            obj = self.assemble(tmp, b".data\n.word 7\n")
            with self.assertRaisesRegex(ValueError, "no code"):
                link(obj, {"addresses": {".text": "0x800a0000"}}, Path(tmp) / "code.elf")
            group = {"section": ".rodata", "address": "0x800a0000", "objects": [[0, 4]], "symbols": {}}
            with self.assertRaisesRegex(ValueError, r"a.c: has no .rodata.*discover"):
                check_variables("a.c", obj, group, 0x800A0000, bytes(4), {})

    def test_changed_variables(self):
        """verify must not go on comparing the part of a variable that an older map has."""
        with TemporaryDirectory() as tmp:
            source = b".data\n.globl first\nfirst: .word 7, 9\n.globl second\nsecond: .byte 5, 0, 0, 0\n"
            obj = self.assemble(tmp, source)
            origin = 0x800A0000

            def verify(objects, size=12, own=()):
                group = {"section": ".data", "address": hex(origin), "objects": objects, "symbols": {}}
                check_variables("a.c", obj, group, origin, bytes(size), dict(own))

            verify([[0, 8], [8, 4]])
            verify([[8, 1]])  # garbage behind it
            verify([[8, 2]], size=10)  # the end of the file
            for objects in ([[0, 4]], [[4, 4]], [[0, 12]], [[12, 4]]):
                with self.assertRaisesRegex(ValueError, "a.c.*discover"):
                    verify(objects)
            verify([[0, 8]], own={"first": origin})
            with self.assertRaisesRegex(ValueError, "the code uses second at 0x800a0004"):
                verify([[8, 4]], own={"second": origin + 4})

    def find(self, obj, target, hint=0, unit=None, own=(), places=None):
        """The placement of every variable of an object in a module that has nothing else."""
        common = {name: hex(value) for name, value in dict(own).items()}
        places = places or known_places(obj, unit, {name: {value} for name, value in dict(own).items()})
        free = Ranges([], len(target))
        groups = find_data(obj, target, 0x800A0000, unit, common, dict(own), free, places, hint)
        return {(g["section"], g["address"]): g["objects"] for g in groups}

    def test_zeros_need_something_that_shows_their_place(self):
        origin = 0x800A0000
        source = b".data\n.globl first\nfirst: .word 7, 8\n.globl second\nsecond: .space 32\n"
        with TemporaryDirectory() as tmp:
            obj = self.assemble(tmp, source)
            good = struct.pack("<2I", 7, 8) + bytes(32)
            wrong = struct.pack("<2I", 5, 6) + bytes(32)
            place = ".data", hex(origin)
            self.assertEqual(self.find(obj, good, hint=origin), {place: [[0, 8], [8, 32]]})
            self.assertEqual(self.find(obj, wrong, hint=origin), {})
            self.assertEqual(self.find(obj, wrong, own={"first": origin}), {})
            self.assertEqual(self.find(obj, wrong, own={"second": origin + 8}), {place: [[8, 32]]})

    def test_listed_address_must_agree_with_the_code(self):
        origin = 0x800A0000
        with TemporaryDirectory() as tmp:
            obj = self.assemble(tmp, b".data\n.globl first\nfirst: .word 7\n")
            target = struct.pack("<2I", 7, 7)
            self.assertEqual(self.find(obj, target, hint=origin), {(".data", hex(origin)): [[0, 4]]})
            self.assertEqual(self.find(obj, target, hint=origin, own={"first": origin + 4}), {})

    def test_short_variable_that_fits_twice(self):
        """Only contents of some length decide between several places."""
        origin = 0x800A0000
        with TemporaryDirectory() as tmp:
            for size, found in ((4, 0), (32, 1)):
                obj = self.assemble(tmp, f".data\n.byte 7\n.space {size - 1}\n".encode())
                target = (b"\7" + bytes(size - 1)) * 2
                places = {".data": {0: {origin, origin + size}}}
                self.assertEqual(len(self.find(obj, target, places=places)), found)

    def test_static_names(self):
        """Static variables of two files may share a name, so it tells nothing about the other file."""
        with TemporaryDirectory() as tmp:
            obj = self.assemble(tmp, b".data\n.globl shared\nshared: .word 1\nown: .word 2\n")
            names = local_names(obj)
            self.assertIn("own", names)
            self.assertNotIn("shared", names)
            # A static variable must also not inherit a candidate address from another file's global of the same name.
            places = known_places(obj, None, {"shared": {0x80010000}, "own": {0x80020000}})
            self.assertEqual(places[".data"], {0: {0x80010000}})

    def test_pointer_to_other_contents(self):
        """The bytes of a pointer are equal also if the string that it leads to is another one."""
        origin = 0x800A0000
        source = b'.section .rodata\n.ascii "yes\\0"\n.data\n.globl table\ntable: .word .rodata, 7\n'
        with TemporaryDirectory() as tmp:
            obj = self.assemble(tmp, source)
            own = {"table": origin + 4}
            table = struct.pack("<2I", origin, 7)
            unit = {"size": 0, "addresses": {".text": hex(origin), ".rodata": hex(origin)}}
            places = known_places(obj, unit, {"table": {origin + 4}})
            places[".rodata"] = {0: {origin}}
            good = self.find(obj, b"yes\0" + table, own=own, unit=unit, places=places)
            self.assertEqual(good, {(".rodata", hex(origin)): [[0, 4]], (".data", hex(origin + 4)): [[0, 8]]})
            self.assertEqual(self.find(obj, b"no!\0" + table, own=own, unit=unit, places=places), {})
            group = {"section": ".data", "address": hex(origin + 4), "objects": [[0, 8]]}
            group["symbols"] = {".rodata": hex(origin)}
            self.assertEqual(list(loose_pointers(obj, [group])), [(".data", hex(origin + 4), 0)])

    def test_relink_data(self):
        with TemporaryDirectory() as tmp:
            obj = self.assemble(
                tmp,
                b""".set noreorder
.text
.ent user
user:
lui $2,%hi(table)
lw $2,%lo(table)($2)
jr $31
nop
.end user
.data
.globl first
first: .word 7, 0
.globl table
table: .word 5, other, first
""",
            )
            origin = 0x800A0000
            unit = {
                "size": 16,
                "addresses": {".text": hex(origin), ".data": hex(origin + 16)},
            }
            data = struct.pack("<5I", 7, 0, 5, 0x80012340, origin + 16)
            places = known_places(obj, unit, {})
            self.assertEqual(places[".data"], {8: {origin + 24}})

            def find(target, common):
                free = Ranges([(0, 16)], len(target))
                return find_data(obj, target, origin, unit, common, {}, free, places, 0)

            (group,) = find(bytes(16) + data, {})
            self.assertEqual(group["objects"], [[0, 8], [8, 12]])
            self.assertEqual(group["symbols"]["other"], "0x80012340")
            self.assertEqual(link_data(obj, group, Path(tmp) / "data.elf"), data)
            # A pointer has to agree with the code, and different contents are left out
            (group,) = find(bytes(16) + data, {"other": "0x80012344"})
            self.assertEqual(group["objects"], [[0, 8]])
            (group,) = find(bytes(20) + data[4:], {})
            self.assertEqual(group["objects"], [[8, 12]])

    def test_relink_small_data(self):
        """Variables of -G sources are found through $gp, also between the halves of an address."""
        with TemporaryDirectory() as tmp:
            obj = self.assemble(
                tmp,
                b""".set noreorder
.text
.ent user
user:
lui $2,%hi(table)
lw $3,%gp_rel(small)($gp)
lw $2,%lo(table)($2)
lw $4,%gp_rel(hidden)($gp)
jr $31
nop
.end user
.data
.word 1
table: .word 5, small
.section .sdata
.globl small
small: .word 7, table
hidden: .word 9
""",
            )
            origin, gp = 0x800A0000, 0x800A8000
            table, small = origin + 28, origin + 36
            code = struct.pack(
                "<6I",
                0x3C02800A,
                0x8F830000 | (small - gp) & 0xFFFF,
                0x8C420000 | table & 0xFFFF,
                0x8F840000 | (small + 8 - gp) & 0xFFFF,
                0x03E00008,
                0,
            )
            values = struct.pack("<3I", 7, table, 9)
            target = code + struct.pack("<3I", 1, 5, small) + values
            text, relocs, _ = object_code(obj)
            unit = infer(text, relocs, target, origin, gp)
            self.assertEqual(unit["addresses"][".sdata"], hex(small))
            places = known_places(obj, unit, {})
            self.assertEqual(places[".data"], {4: {table}})
            self.assertEqual(places[".sdata"], {0: {small}, 8: {small + 8}})

            def find(target, places, taken=(), hint=0):
                free = Ranges([(0, 24), *taken], len(target))
                groups = find_data(obj, target, origin, unit, {}, {}, free, places, hint)
                return {g["section"]: g for g in groups}

            groups = find(target, places)
            self.assertEqual(groups[".data"]["objects"], [[0, 4], [4, 8]])
            self.assertEqual(groups[".sdata"]["objects"], [[0, 8], [8, 4]])
            linked = link_data(obj, groups[".sdata"], Path(tmp) / "small.elf")
            self.assertEqual(linked, values)
            # The address in the list belongs to the other sections
            self.assertEqual(find(target, places, hint=origin + 24), groups)
            # Bytes of others, other contents and two possible places are not counted
            taken = find(target, places, [(44, 48)])[".sdata"]
            self.assertEqual(taken["objects"], [[0, 8]])
            changed = find(target[:-4] + bytes(4), places)[".sdata"]
            self.assertEqual(changed["objects"], [[0, 8]])
            twice = {**places, ".sdata": {8: {small + 8, small + 20}}}
            self.assertNotIn(".sdata", find(target + values, twice))

    def test_jump_table_is_part_of_the_function(self):
        """The code of a switch is equal whatever its table says, so the table is compared too."""
        with TemporaryDirectory() as tmp:
            obj = self.assemble(
                tmp,
                b""".set noreorder
.text
.ent select
select:
lui $2,%hi(table)
addu $2,$2,$4
lw $2,%lo(table)($2)
nop
jr $2
nop
first: jr $31
li $2,1
second: jr $31
li $2,2
.end select
.section .rodata
.word 0
table: .word first, second, select
""",
            )
            origin = 0x800A0000
            text, relocs, functions = code = object_code(obj)
            tables = jump_tables(obj)
            # A pointer to the start of a function is data, not a jump
            self.assertEqual(tables, [(4, 24), (8, 32)])
            body = struct.pack("<I", 0x3C02800A) + text[4:8]
            body += struct.pack("<I", 0x8C420000 | len(text) + 4) + text[12:]
            words = [0, origin + 24, origin + 32, origin]
            good = body + struct.pack("<4I", *words)
            wrong = body + struct.pack("<4I", *words[:2], origin + 24, origin)
            info = {"origin": origin, "size": len(good)}
            entry = infer(text, relocs, good, origin, 0)
            spans = [(0, len(text))]
            check_jump_tables(tables, spans, entry["addresses"], good, origin)
            with self.assertRaisesRegex(ValueError, "jump table"):
                check_jump_tables(tables, spans, entry["addresses"], wrong, origin)
            with self.assertRaisesRegex(ValueError, "jump table"):
                check_jump_tables(tables, spans, entry["addresses"], body, origin)
            (group,) = find_groups(code, good, info, 0, "test", [], tables)
            self.assertEqual(find_groups(code, wrong, info, 0, "test", [], tables), [])
            check_group(obj, code, group, "test", good, info, [])
            with self.assertRaisesRegex(ValueError, "jump table"):
                check_group(obj, code, group, "test", wrong, info, [])

    def test_jump_table_of_assembly(self):
        with TemporaryDirectory() as tmp:
            obj = self.assemble(
                tmp,
                b""".set noreorder
.text
.ent select
select:
lui $2,%hi(table)
addu $2,$2,$4
lw $2,%lo(table)($2)
addiu $5,$5,1
addiu $6,$6,1
jr $2
nop
first: jr $31
li $2,1
second: jr $31
li $2,2
.end select
.section .rodata
table: .word first, second
""",
            )
            origin = 0x800A0000
            text = object_code(obj)[0]
            body = struct.pack("<I", 0x3C02800A) + text[4:8] + struct.pack("<I", 0x8C420000 | len(text)) + text[12:]
            source = Path("src/retail/test/select.s")
            path = Path(tmp) / "module.bin"

            def match(discover, plan, *cases):
                path.write_bytes(body + struct.pack("<2I", *(origin + case for case in cases)))
                manifest = {"gp": 0, "modules": {"test": {"path": path, "origin": origin}}}
                ranges = {"test": Ranges([], len(body) + 8)}
                with (
                    patch("retail_data.assemble", return_value=obj),
                    patch("retail_data.listed", return_value=[source]),
                ):
                    return match_assembly("USA", manifest, plan, discover, Path(tmp), ranges)

            plan = {}
            with patch("builtins.print") as printed:
                self.assertEqual(match(True, {}, 28, 28), [])
            self.assertIn("jump table differs", printed.call_args[0][0])
            self.assertEqual([row["bytes"] for row in match(True, plan, 28, 36)], [len(text)])
            self.assertEqual(len(match(False, plan, 28, 36)), 1)
            with self.assertRaisesRegex(ValueError, "jump table"):
                match(False, plan, 28, 28)

    def test_pointer_without_an_address(self):
        """ld leaves the pointer to an unknown name zero, which must not pass for a null pointer."""
        with TemporaryDirectory() as tmp:
            obj = self.assemble(tmp, b".data\n.word 7, other\n.word 8\n")
            group = {
                "section": ".data",
                "address": "0x800a0000",
                "objects": [[0, 8]],
                "symbols": {},
            }
            output = Path(tmp) / "data.elf"
            with self.assertRaisesRegex(ValueError, "no address for other"):
                link_data(obj, group, output)
            group["symbols"] = {"other": "0x80012340"}
            linked = link_data(obj, group, output)
            self.assertEqual(linked, struct.pack("<3I", 7, 0x80012340, 8))
            # Only the variables that are counted need their pointers
            group.update(symbols={}, objects=[[8, 4]])
            self.assertEqual(link_data(obj, group, output)[8:], struct.pack("<I", 8))

    def test_zeros_have_no_unique_position(self):
        target = b"\1" * 32 + bytes(32) + b"\1" * 32
        self.assertIsNone(unique_position(bytes(32), [], 0, 32, target, {}))
        # The same with a few other values
        self.assertIsNone(unique_position(b"\1" * 4 + bytes(28), [], 0, 32, target, {}))
        self.assertEqual(unique_position(b"\1" * 8 + bytes(24), [], 0, 32, target, {}), 24)

    def test_short_file_needs_fixed_bytes(self):
        """A whole file is found like a single function: 24 bytes besides the addresses."""
        self.assertEqual(fixed_bytes(32, [(0, 4), (4, 5), (8, 6)]), 24)
        calls = [(at, 4, 1, "x", 0) for at in range(0, 12, 4)]
        with self.assertRaisesRegex(ValueError, "too few"):
            infer_whole(bytes(32), calls, bytes(32), 0x800A0000, 0)

    def test_saved_module_cannot_be_skipped(self):
        """verify checks what the map has, also if the lists do not name the module any more."""
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "module.bin"
            path.write_bytes(b"data")
            info = {"path": path, "origin": 0x800A0000, "size": 4}
            info["sha1"] = hashlib.sha1(b"data").hexdigest()
            manifest = {"modules": {"main": info, "gone": info}}

            def saved(part, module, **more):
                return {"units": {}, "modules": {}, part: {f"src/retail/{module}/a.c": []}, **more}

            def modules(plan, discover=False):
                with patch("retail_data.listed", return_value={}):
                    return extra_modules(plan, manifest, discover)

            self.assertEqual(modules(saved("data", "gone")), {"gone"})
            self.assertEqual(modules(saved("assembly", "gone")), {"gone"})
            with self.assertRaisesRegex(ValueError, "absent from disc"):
                modules(saved("data", "other"))
            with self.assertRaisesRegex(ValueError, "SHA-1"):
                modules(saved("data", "gone", modules={"gone": "another"}))
            path.write_bytes(b"file")
            with self.assertRaisesRegex(ValueError, "SHA-1"):
                modules(saved("data", "gone"))

    def test_contradicting_names(self):
        modules = {
            "main": {"origin": 0x80010000, "size": 0x1000},
            "world": {"origin": 0x800A0000, "size": 0x1000},
            "field": {"origin": 0x800A0000, "size": 0x1000},
        }
        body = {"source": "b.c", "module": "world", "offset": "0x100"}
        rows = [{**body, "function": "Light"}, {**body, "module": "field", "function": "Own"}]

        def found(module, **addresses):
            plan = {"units": {f"src/retail/{module}/a.c": {"addresses": addresses}}}
            return contradictions(plan, rows, modules, module_for)

        self.assertEqual(found("world", Light="0x800a0100"), [])
        (line,) = found("world", Light="0x800a0200")
        for part in ("Light", "0x800a0100", "0x800a0200", "src/retail/world/a.c", "b.c"):
            self.assertIn(part, line)
        # Modules in the same memory may share a name, others may not
        self.assertEqual(found("world", Own="0x800a0200"), [])
        self.assertEqual(len(found("main", Light="0x800a0200")), 1)
        effects = {"units": {}, "effects": {"world": {"flash": {"addresses": {"Light": "0x800a0200"}}}}}
        self.assertEqual(len(contradictions(effects, rows, modules, module_for)), 1)
        two = {f"src/retail/world/{n}.c": {"addresses": {"g_X": a}} for n, a in (("c", "0x1"), ("d", "0x2"))}
        self.assertEqual(len(contradictions({"units": two}, rows, modules, module_for)), 1)

    def test_files_in_no_map(self):
        plans = [{"units": {"a.c": {}}, "effects": {"magic_x": {"beam": {}}}}, {"data": {"t.c": []}}]
        lists = {
            "units": ["a.c", "new.c"],
            "data": ["t.c", "u.c"],
            "assembly": [],
            "effects": ["magic_x/beam", "magic_y/beam"],
        }
        self.assertEqual(
            not_in_maps(lists, plans),
            {"units": ["new.c"], "data": ["u.c"], "effects": ["magic_y/beam"]},
        )

    def test_empty_tail(self):
        target = b"code" + bytes(12)
        self.assertEqual(empty_tail(Ranges([(0, 4)], 16), target), 12)
        # A matched variable may be zero, and zeros in front of other contents are not the end
        self.assertEqual(empty_tail(Ranges([(0, 6), (8, 10)], 16), target), 8)
        self.assertEqual(empty_tail(Ranges([], 17), target + b"x"), 0)

    def test_unreferenced_pointers(self):
        """A table that no code uses is placed by its pointers into the strings of the file."""
        with TemporaryDirectory() as tmp:
            obj = self.assemble(
                tmp,
                b""".section .rodata
.ascii "a string that occurs once, forty bytes.."
.data
.word .rodata + 8, .rodata, .rodata + 16, .rodata + 4
.word .rodata + 12, .rodata + 20, .rodata + 24, .rodata + 28
""",
            )
            origin = 0x800A0000
            strings = b"a string that occurs once, forty bytes.."
            offsets = (8, 0, 16, 4, 12, 20, 24, 28)
            table = struct.pack("<8I", *(origin + n for n in offsets))

            def find(target):
                free = Ranges([], len(target))
                return find_data(
                    obj, target, origin, None, {}, {}, free, known_places(obj, None, {}), 0
                )

            places = [
                (g["section"], g["address"]) for g in find(strings + bytes(4) + table)
            ]
            self.assertEqual(
                places, [(".rodata", hex(origin)), (".data", hex(origin + 44))]
            )
            # Two copies of the table, or pointers to other strings, do not decide
            self.assertEqual(len(find(strings + table + table)), 1)
            self.assertEqual(len(find(strings + struct.pack("<8I", *offsets))), 1)

    def test_data_ranges(self):
        ranges = Ranges([(0, 16)], 32)
        ranges.claim(16, 24, "table")
        for start, end in ((8, 20), (20, 28), (28, 36), (24, 24)):
            with self.assertRaisesRegex(ValueError, "overlapping or invalid"):
                ranges.claim(start, end, "table")

    def test_alignment(self):
        def gaps(taken, variables, target):
            return list(alignment(Ranges(taken, len(target)), variables, target))

        # Garbage after a variable, and a zero word in front of a file
        target = b"abcde\x99\x98\x97" + bytes(4) + b"code"
        self.assertEqual(gaps([(0, 5), (8, 12)], {5}, target[:12]), [(5, 3)])
        self.assertEqual(gaps([(0, 8), (12, 16)], set(), target), [(8, 4)])
        # Not after a variable, too long, not zero, not up to a word, or at the end
        self.assertEqual(gaps([(0, 5), (8, 12)], set(), target[:12]), [])
        self.assertEqual(gaps([(0, 5), (12, 16)], {5}, target), [])
        self.assertEqual(gaps([(0, 8), (12, 16)], {8}, b"x" * 16), [])
        self.assertEqual(gaps([(0, 5), (7, 16)], {5}, target), [])
        self.assertEqual(gaps([(0, 8)], set(), target[:12]), [])

    def test_linked_file(self):
        row = {"offset": "0x5", "bytes": 3}
        image = b"abcde\x99\x98\x97" + b"code"
        self.assertEqual(finish(b"abcde\0\0\0code", image, [row])[0], image)
        # Only a place that is listed, and only where the source has nothing
        self.assertEqual(finish(b"abcde\0\0\0code", image, []), (b"abcde\0\0\0code", []))
        self.assertEqual(finish(b"abcde\0\1\0code", image, [row]), (b"abcde\0\1\0code", []))
        # Zeros behind the end of the file, but no other bytes
        self.assertEqual(finish(b"code" + bytes(20), b"code", [])[0], b"code")
        self.assertEqual(finish(b"code" + bytes(3) + b"\1", b"code", [])[0], b"code" + bytes(3) + b"\1")

    def test_reordered_local_call(self):
        cross = os.environ.get("FF7D_CROSS", "mipsel-linux-gnu-")
        if not all(shutil.which(cross + cmd) for cmd in ("as", "ld")):
            self.skipTest("MIPS binutils unavailable")
        with TemporaryDirectory() as tmp:
            obj = Path(tmp) / "unit.o"
            subprocess.run(
                [cross + "as", "-EL", "-march=r3000", "-o", obj, "-"],
                check=True,
                input=b""".set noreorder
.text
.weak caller
.ent caller
caller:
jal other
nop
addiu $2,$2,2
sll $3,$2,4
addu $2,$3,$2
nop
jr $31
nop
.end caller
.weak other
.ent other
other:
jr $31
nop
.end other
""",
            )
            code = object_code(obj, named_calls=True)
            origin = 0x800A0000
            call = struct.pack("<I", 0x0C000000 | (((origin + 64) >> 2) & 0x3FFFFFF))
            target = call + code[0][4:32] + bytes(32) + code[0][32:]
            info = {"origin": origin, "size": len(target)}
            self.assertFalse(find_groups(object_code(obj), target, info, 0, "test", []))
            (group,) = find_groups(code, target, info, 0, "test", [])
            self.assertEqual(
                function_addresses(group, code[2], info, "test"),
                {"caller": origin, "other": origin + 64},
            )
            self.assertEqual(
                check_group(obj, code, group, "test", target, info, []),
                [("caller", 0, 32)],
            )
            group["functions"]["other"] = list(code[2]["other"])
            with self.assertRaisesRegex(ValueError, "disagrees"):
                function_addresses(group, code[2], info, "test")
            for offset in (-4, 1, len(target)):
                group["addresses"]["other"] = hex(origin + offset)
                with self.assertRaisesRegex(ValueError, "outside"):
                    function_addresses(group, code[2], info, "test")

    def test_spanish_revisions(self):
        boot = BOOT["PAL_ES"]
        self.assertEqual(boot, BOOT["PAL_ES_REV1"])
        variants = {"PAL_ES": b"first", "PAL_ES_REV1": b"later"}
        hashes = {key: hashlib.sha1(data).hexdigest() for key, data in variants.items()}
        entries = {"INIT/KERNEL.BIN": (1, 5)}
        with patch("retail.ES_KERNEL", hashes):
            for key, data in variants.items():
                f = io.BytesIO(bytes(2352 + 24) + data + bytes(2048))
                self.assertEqual(identify(f, boot, entries), key)
            with self.assertRaises(ValueError):
                identify(io.BytesIO(bytes(4704)), boot, entries)

    def test_f9(self):
        packed = struct.pack("<HH", 4, 9) + b"ABCD\xff\xf9\x04\xff"
        self.assertEqual(descriptions(packed), [b"ABCD", b"ABCD"])

    def test_disc_names(self):
        for boot in BOOT.values():
            with self.subTest(boot=boot):
                name, files = read_directory(fixture(boot))
                self.assertEqual(name, boot)
                self.assertEqual(files[name], (19, 2048))

    def test_truncated(self):
        with self.assertRaises(ValueError):
            read_directory(io.BytesIO(bytes(2352 * 16)))

    def test_bad_path(self):
        with self.assertRaises(ValueError):
            read_directory(fixture("../GAME"))

    def test_header_gp(self):
        exe = bytearray(0x1000)
        exe[:8] = b"PS-X EXE"
        struct.pack_into("<4I", exe, 16, 0x80010000, 0, 0x80010000, 0x800)
        struct.pack_into("<II", exe, 0x800, 0x3C1C8006, 0x279CFFFF)
        self.assertEqual(header(exe), (0x80010000, 0x80010000, 0x8005FFFF))
        with self.assertRaises(ValueError):
            header(exe[:-1])

    def test_overlays(self):
        body = b"payload"
        raw = gzip.compress(body)
        for data in (body, raw, struct.pack("<II", len(body), 20) + raw):
            self.assertEqual(unpack(data), body)
        with self.assertRaises(ValueError):
            unpack(bytes(8) + raw)

    def test_unique_match(self):
        obj = b"ABCD1234"
        self.assertEqual(locate(obj, [(4, 7)], b"....ABCDxx34"), 4)
        for bad in (b"ABCDzz44", obj + obj, b"." + obj):
            with self.assertRaises(ValueError):
                locate(obj, [(4, 7)], bad)


class DataSymbolTest(unittest.TestCase):
    modules = {
        "main": {"origin": 0x1000, "size": 0x1000},
        "snobo": {"origin": 0x4000, "size": 0x1000},
        "snobo2": {"origin": 0x4000, "size": 0x2000},
    }

    def test_overlays_in_the_same_memory_may_share_a_name(self):
        places = {}
        self.assertTrue(agrees(places, "snobo", 0x4100, self.modules))
        self.assertTrue(agrees(places, "snobo2", 0x4200, self.modules))
        self.assertEqual(places, {"snobo": 0x4100, "snobo2": 0x4200})

    def test_other_contradictions_are_found(self):
        self.assertFalse(agrees({"snobo": 0x4100}, "snobo", 0x4200, self.modules))
        self.assertFalse(agrees({"main": 0x1100}, "snobo", 0x4200, self.modules))
        self.assertTrue(agrees({"main": 0x1100}, "snobo", 0x1100, self.modules))

    def test_names_come_from_the_module_and_its_neighbours(self):
        code = {
            "main": {"rand": "0x1100", "Draw": "0x1200"},
            "snobo": {"SnowStart": "0x4100", "Draw": "0x4200"},
            "snobo2": {"SnowStart": "0x4300"},
        }

        def find(names):
            return {k: v for m in sorted(names) for k, v in code[m].items()}

        self.assertEqual(
            names_for("snobo", self.modules, find),
            {"rand": "0x1100", "SnowStart": "0x4100", "Draw": "0x4200"},
        )
        self.assertEqual(
            names_for("snobo2", self.modules, find),
            {"rand": "0x1100", "SnowStart": "0x4300", "Draw": "0x1200"},
        )


class RetailAssetTest(unittest.TestCase):
    def test_demo_assets_of_a_retail_source(self):
        """src/retail/itemmenu/itemmenu.c includes the source of the demo, which includes a texture."""
        sources = [
            "src/retail/itemmenu/itemmenu.c",
            "src/PREVIEWS/overlays/savemenu/savemenu.c",
            "src/retail/world/world.c",
        ]
        self.assertEqual(demo_asset_modules(sources), {"itemmenu", "savemenu"})

    BASE = 0x800A0000

    def place(self, lines, data, symbols=None, version="USA"):
        rows, missing = place_assets(lines, version, "game", symbols or {}, data, self.BASE)
        return {name: (int(at, 16) - self.BASE, int(count)) for _, at, _, count, name in rows}, missing

    def test_versions(self):
        self.assertTrue(in_version("*", "JP"))
        self.assertTrue(in_version("USA,PAL_ES", "PAL_ES_REV1"))
        self.assertFalse(in_version("USA,PAL_ES", "PAL"))
        self.assertFalse(in_version("!JP", "JP"))
        self.assertTrue(in_version("!JP", "JP_INT"))

    def test_places(self):
        data = struct.pack("<4I", 0, self.BASE + 12, self.BASE + 4, 0) + bytes(16)
        lines = [
            "# comment",
            "other * @ u8 1 g_Other",
            "game USA 0x800A0010 u8 5 g_Number",
            "game JP 0x800A0000 u8 5 g_Number",
            "game * + s16*3,u16 1 g_Behind",
            "game * @ u32 1 g_Used",
            "game * *g_Table+0x4 u32 1 g_Pointer",
            "game * **g_Table+0x8 u32 1 g_Twice",
        ]
        symbols = {"g_Used": self.BASE + 8, "g_Table": self.BASE}
        found, missing = self.place(lines, data, symbols)
        self.assertEqual(missing, [])
        self.assertEqual(
            found,
            {
                "g_Number": (16, 5),
                "g_Behind": (24, 1),
                "g_Used": (8, 1),
                "g_Pointer": (12, 1),
                "g_Twice": (12, 1),
            },
        )
        found, _ = self.place(lines, data, symbols, "JP")
        self.assertEqual((found["g_Number"], found["g_Behind"]), ((0, 5), (8, 1)))

    def test_unknown_place(self):
        """What lies behind an asset without a place has none either. Nothing is guessed."""
        lines = ["game * @ u8 4 g_First", "game * + u8 4 g_Second", "game USA 0x800A0000 u8 4 g_Third"]
        self.assertEqual(self.place(lines, bytes(8)), ({"g_Third": (0, 4)}, ["g_First", "g_Second"]))
        for line in ("game * 0x800A0008 u8 1 g_X", "game * *g_Table+0x8 u8 1 g_X"):
            with self.assertRaisesRegex(ValueError, "g_X"):
                self.place([line], bytes(8), {"g_Table": self.BASE})

    def test_texture_size(self):
        pixels = struct.pack("<I4H", 12 + 8, 0, 0, 2, 2) + bytes(8)
        palette = struct.pack("<I4H", 12 + 32, 0, 0, 16, 1) + bytes(32)
        for flags, tim in ((2, pixels), (8, palette + pixels)):
            data = bytes(4) + struct.pack("<2I", 0x10, flags) + tim + bytes(8)
            self.assertEqual(tim_size(data, 4), 8 + len(tim))
            found, _ = self.place(["game * 0x800A0004 u_long tim g_Tim"], data)
            self.assertEqual(found, {"g_Tim": (4, (8 + len(tim)) // 4)})
        with self.assertRaisesRegex(ValueError, "no TIM"):
            tim_size(bytes(8), 0)

    @staticmethod
    def tim(width=2, height=2):
        return struct.pack("<3I4H", 0x10, 2, 12 + 2 * width * height, 0, 0, width, height) + bytes(2 * width * height)

    @staticmethod
    def model(vertices=3, last=16):
        """One textured triangle over the first vertices, and a corner that can be wrong."""
        face = struct.pack("<3H", 0, 8, last) + bytes(10)
        return struct.pack("<I", 8 * vertices) + bytes(8 * vertices) + struct.pack("<2H", 1, 0) + face + bytes(12)

    def test_wrong_texture(self):
        good = self.tim()
        for at, value in ((8, 24), (12, 1024), (14, 512), (18, 3)):
            bad = bytearray(good)
            struct.pack_into("<H", bad, at, value)
            with self.assertRaisesRegex(ValueError, "no TIM"):
                tim_size(bad, 0)

    def test_model_size(self):
        data = bytes(4) + self.model() + bytes(4)
        self.assertEqual(model_size(data, 4), len(data) - 8)
        for bad in (self.model(last=24), self.model(last=9), struct.pack("<I", 24) + bytes(40)):
            with self.assertRaisesRegex(ValueError, "no model"):
                model_size(bad + bytes(8), 0)

    def test_coloured_model_size(self):
        face = struct.pack("<4H", 0, 8, 16, 0) + bytes([128, 128, 128, 0x24]) + b"\x7f" * 8
        data = struct.pack("<I", 24) + bytes(24) + struct.pack("<I", 1) + face + bytes(12)
        self.assertEqual(model_size(data + b"\x05", 0), len(data))

    def test_pages_size(self):
        tim = self.tim()
        image = struct.pack("<4H", 0, 0, 4, 1) + bytes(8)
        words = [2, 3, (12 + len(tim)) // 4]
        data = struct.pack("<3I", *words) + tim + image
        self.assertEqual(pages_size(data, 0), len(data))
        words[2] += 1
        with self.assertRaisesRegex(ValueError, "no pictures"):
            pages_size(struct.pack("<3I", *words) + tim + image, 0)

    def test_unit_size(self):
        """The last part tells the size: a picture, one with only a palette, or an animation."""
        head = struct.pack("<3I", 2, 12, 16) + bytes(4)
        palette = struct.pack("<3I4H", 0x10, 8, 12 + 32, 0, 0, 16, 1) + bytes(32)
        empty = palette + struct.pack("<I4H", 12, 320, 0, 0, 1)
        animation = struct.pack("<2H", 3, 6) + b"\1" * 8
        for last in (self.tim(), empty, animation, bytes(4)):
            self.assertEqual(unit_size(head + last + b"\1" * 4, 0), len(head + last))
        with self.assertRaisesRegex(ValueError, "no TIM"):  # a picture needs pixels if it has no palette
            tim_size(struct.pack("<3I4H", 0x10, 2, 12, 320, 0, 0, 1), 0)

    def test_listed_place_must_agree_with_the_code(self):
        info = {"origin": self.BASE}
        listing = ("game USA 0x800A0004 u8 4 g_A",)
        for address, fails in ((self.BASE + 4, False), (self.BASE, True)):
            plan = {"units": {"src/retail/game/a.c": {"addresses": {"g_A": hex(address)}}}}
            with patch("retail_match.asset_list", lambda: listing):
                if fails:
                    with self.assertRaisesRegex(ValueError, "g_A"):
                        module_assets("USA", "game", info, bytes(8), plan)
                else:
                    sizes, places = module_assets("USA", "game", info, bytes(8), plan)
                    self.assertEqual((sizes, places), ({"A": 4}, {"A": address}))

    def effect(self, move=0):
        """An overlay with a function, a descriptor that names a model, a picture, two models and zeros."""
        tim, model = self.tim(), self.model()
        start = 48 + move
        at = {
            "Texture": start,
            "First": start + len(tim),
            "Second": start + len(tim) + len(model),
        }
        table = struct.pack("<2I", self.BASE + at["First"], 1)
        data = b"\x01" * (40 + move) + table + tim + model + model + bytes(64)
        plan = {
            "units": {},
            "effects": {
                "magic_test": {
                    "test": {
                        "size": 40 + move,
                        "addresses": {
                            ".text": hex(self.BASE),
                            "g_MagicTexture": hex(self.BASE + at["Texture"]),
                            "g_MagicDesc": hex(self.BASE + 40 + move),
                        },
                    }
                }
            },
            "data": {
                "src/retail/magic_test/test_data.c": [
                    {
                        "address": hex(self.BASE + 40 + move),
                        "objects": [[0, 8]],
                        "symbols": {"g_TestFirst": hex(self.BASE + at["First"])},
                    }
                ]
            },
        }
        overlay = Overlay("magic_test", plan, data, self.BASE)
        overlay.symbols = map_symbols(plan, "magic_test")
        found = find_assets(overlay)
        self.assertEqual([(a, kind) for a, _, kind, _ in found], list(zip(at.values(), ("tim", "model", "model"))))
        return overlay, [Asset(overlay, "Test", i, *row) for i, row in enumerate(found)]

    def test_effect_assets_are_found_and_named(self):
        overlays = {}
        versions = {}
        for version, move in (("USA", 0), ("JP", 32)):
            overlays[version], versions[version] = self.effect(move)
        rows, (source,) = describe("magic_test", versions)
        self.assertEqual(
            rows,
            [
                "magic_test * @ u_long tim g_MagicTexture",
                "magic_test * *g_MagicDesc+0x0 s32 model g_TestFirst",
                "magic_test * + s32 model g_TestUnusedModel2",
            ],
        )
        self.assertIn('u_long g_MagicTexture[] = {\n#include "magic_test/g_MagicTexture.inc"\n};', source)
        for version, overlay in overlays.items():
            check("magic_test", version, overlay, versions[version], rows)
        with self.assertRaisesRegex(ValueError, "lead elsewhere"):
            check("magic_test", "USA", overlays["USA"], versions["USA"], rows[:1])

    def test_assets_around_other_data_are_two_files(self):
        _, assets = self.effect()
        assets[2].part = 1
        _, (first, second) = describe("magic_test", {"USA": assets})
        self.assertIn("g_TestFirst[]", first)
        self.assertNotIn("g_TestUnusedModel2", first)
        self.assertIn("g_TestUnusedModel2[]", second)

    def test_name_of_a_part_is_not_the_name_of_the_asset(self):
        overlay, assets = self.effect()
        overlay.code["g_MagicPages"] = assets[0].at
        self.assertEqual(overlay.names(assets[0].at), ["g_MagicPages", "g_MagicTexture"])
        self.assertEqual(Asset(overlay, "Test", 1, assets[0].at, assets[0].size, "tim", True).name, "g_MagicTexture")

    def test_buffer_behind_a_picture(self):
        """The source gives the size of the buffer, and only zeros that nothing covers may follow the picture."""
        overlay, assets = self.effect()
        rows, _ = describe("magic_test", {"USA": assets})
        last = assets[-1]
        with patch.dict("magic_assets.BUFFERS", {("magic_test", last.name): last.size + 64}):
            _, (source,) = describe("magic_test", {"USA": assets})
            self.assertIn(f"s32 {last.name}[{(last.size + 64) // 4:#x}] = {{", source)
            check("magic_test", "USA", overlay, assets, rows)
        for name, size in ((last.name, last.size + 68), (assets[0].name, assets[0].size + 4)):
            with patch.dict("magic_assets.BUFFERS", {("magic_test", name): size}):
                with self.assertRaisesRegex(ValueError, "not a buffer"):
                    check("magic_test", "USA", overlay, assets, rows)

    def test_places_have_a_name_of_the_code(self):
        """A variable that gets another name must get it in the list too, or its content has no place."""
        self.assertEqual(stale_rows(ASSET_LIST.read_text().splitlines(), effect_units()), [])
        row = "magic_fire2 * {} s32 model g_Gone"
        with TemporaryDirectory() as tmp:
            (Path(tmp) / "fire.c").write_text('#include "fire.h"\nextern s32 g_There[];\n')
            (Path(tmp) / "fire.h").write_text("extern s32* g_Table[4];\n")
            rows = [row.format(p) for p in ("@", "*g_There+0x4", "*g_Table+0x0", "*g_Lost+0x0", "+")]
            stale = stale_rows(rows, {"magic_fire2": ["fire"]}, Path(tmp))
            self.assertEqual(stale, [rows[0], rows[3]])

    def test_struct_members(self):
        with TemporaryDirectory() as tmp:
            data = struct.pack("<hhIhhI", -1, 2, 3, 4, 5, 6)
            row = ("game", hex(self.BASE), "s16*2,u32", "2", "g_Pairs")
            write_assets([row], data, self.BASE, Path(tmp))
            text = (Path(tmp) / "g_Pairs.inc").read_text()
            self.assertEqual(
                text.split(),
                ["0xFFFF,", "0x0002,", "0x00000003,", "0x0004,", "0x0005,", "0x00000006,"],
            )

    def test_symbols_of_a_module(self):
        def unit(**names):
            return {"addresses": {".text": "0x1", **names}}

        plan = {
            "units": {
                "src/retail/game/a.c": unit(g_A="0x10", g_B="0x20"),
                "src/retail/game/b.c": {"groups": [unit(g_A="0x10", g_B="0x24")]},
                "src/retail/other/c.c": unit(g_A="0x30", g_C="0x40"),
            },
            "effects": {"game": {"d": unit(g_D="0x50")}, "other": {"d": unit(g_D="0x60")}},
        }
        self.assertEqual(map_symbols(plan, "game"), {"g_A": 0x10, "g_D": 0x50})

    def test_stale_file_is_removed(self):
        """An asset whose place is no longer known must not be compiled from an earlier run."""
        with TemporaryDirectory() as tmp:
            previous = os.getcwd()
            os.chdir(tmp)
            try:
                info = {"origin": self.BASE}
                file = Path("assets/USA/stale_test/g_A.inc")
                with patch("retail_match.asset_list", lambda: ("stale_test * @ u8 4 g_A",)):
                    for names, exists in (({"g_A": hex(self.BASE)}, True), ({}, False)):
                        plan = {"units": {"src/retail/stale_test/a.c": {"addresses": names}}}
                        prepare_retail_assets("USA", "stale_test", info, bytes(8), plan)
                        self.assertEqual(file.exists(), exists)
            finally:
                os.chdir(previous)

    def test_assets_are_counted_apart(self):
        def split(size, *spans):
            return list(split_assets(8, size, spans))

        self.assertEqual(split(16), [(False, 8, 16)])
        self.assertEqual(split(16, (8, 24)), [(True, 8, 16)])
        self.assertEqual(split(16, (0, 8), (24, 30)), [(False, 8, 16)])
        # The zeros up to the next word belong to the asset, but not what follows
        self.assertEqual(split(8, (8, 13)), [(True, 8, 8)])
        self.assertEqual(split(16, (12, 17)), [(False, 8, 4), (True, 12, 8), (False, 20, 4)])

    def test_asset_ranges_of_an_object(self):
        with TemporaryDirectory() as tmp:
            source = b""".data
.globl g_Written
g_Written: .word 1, 2
s_Picture: .word 3, 4, 5
.section .rodata
.globl g_Model
g_Model: .word 6
"""
            obj = RetailTests.assemble(self, tmp, source)
            self.assertEqual(
                asset_spans(obj, {"Picture": 12, "Model": 4}),
                {".data": [(8, 20, "Picture")], ".rodata": [(0, 4, "Model")]},
            )

    def test_included_assets_need_their_variable(self):
        spans = {".data": [(8, 20, "Picture")], ".rodata": []}
        inputs = [os.devnull, "assets/USA/retail_files.h", "assets/USA/game/s_Picture.inc"]
        check_asset_names("a.c", inputs, spans)
        with self.assertRaisesRegex(ValueError, "g_Model.inc"):
            check_asset_names("a.c", [*inputs, "assets/USA/game/g_Model.inc"], spans)

    def test_asset_in_another_variable(self):
        """The extracted bytes would be counted as written data, although their own variable exists too."""
        spans = {".data": [(0, 8, "Picture")]}
        own = 'u8 s_Picture[] = {\n#include "game/s_Picture.inc"\n};\n'
        copy = own.replace("s_Picture[]", "g_Copy[2]")
        macro = copy.replace('"game/s_Picture.inc"', "ASSET(s_Picture)")
        with TemporaryDirectory() as tmp:
            source = Path(tmp) / "a.c"
            for text, wrong in ((own, ""), (own + copy, "g_Copy"), (own + macro, "g_Copy"), (own + own[own.index("#") :], "not alone")):
                source.write_text('#include "game.h"\n' + text)
                inputs = [str(source), "assets/USA/game/s_Picture.inc"]
                if wrong:
                    with self.assertRaisesRegex(ValueError, wrong):
                        check_asset_names(source, inputs, spans)
                else:
                    check_asset_names(source, inputs, spans)

    def test_asset_outside_the_module(self):
        with TemporaryDirectory() as tmp:
            for address in (self.BASE - 4, self.BASE + 8):
                with self.assertRaisesRegex(ValueError, "g_A: outside"):
                    write_assets([("game", hex(address), "u8", "4", "g_A")], bytes(8), self.BASE, Path(tmp))


class DataNamesTest(unittest.TestCase):
    ORIGIN = 0x801B0000

    def model(self):
        """Three vertices, one triangle and three empty lists."""
        face = struct.pack("<3h10x", 0, 8, 16)
        return struct.pack("<I24x", 24) + struct.pack("<2h", 1, 0) + face + bytes(12)

    def test_is_model(self):
        model = self.model()
        self.assertTrue(is_model(model, 0))
        self.assertFalse(is_model(model, 4))  # its vertices
        self.assertFalse(is_model(model, len(model)))  # behind the module
        self.assertFalse(is_model(model[:-8], 0))
        broken = bytearray(model)
        broken[32] = 24  # a corner behind the last vertex
        self.assertFalse(is_model(broken, 0))
        ice = struct.pack("<I24x", 24) + struct.pack("<2h", 1, 0) + struct.pack("<3h14x", 0, 8, 16) + bytes(4)
        self.assertTrue(is_model(ice, 0))

    def plan(self, symbols, code):
        pointers = {name: hex(address) for name, address in symbols.items()}
        addresses = {name: hex(address) for name, address in code.items()}
        return {
            "units": {},
            "effects": {"magic_test": {"unit": {"addresses": addresses}}},
            "data": {"src/retail/magic_test/test_data.c": [{"symbols": pointers}]},
        }

    def test_wrong_models(self):
        images = {"magic_test": (self.model(), self.ORIGIN)}
        plan = self.plan({"g_TestBallModel": self.ORIGIN, "g_BattleShadowModel": 0x800EA294}, {})
        self.assertEqual(list(wrong_models(plan, images)), [])
        plan = self.plan({"g_TestBallModel2": self.ORIGIN + 4, "g_TestTexture": self.ORIGIN + 4}, {})
        self.assertEqual(
            list(wrong_models(plan, images)), [("magic_test", "g_TestBallModel2", hex(self.ORIGIN + 4))]
        )

    def test_shared_addresses(self):
        plan = self.plan({"g_TestTexture": self.ORIGIN}, {"g_MagicTexture": self.ORIGIN})
        self.assertEqual(list(shared_addresses(plan)), [])
        for names in (("g_TestBall", "g_TestRing"), ("g_MagicBall", "g_MagicRing")):
            plan = self.plan({names[0]: self.ORIGIN}, {names[1]: self.ORIGIN})
            self.assertEqual(list(shared_addresses(plan)), [("magic_test", hex(self.ORIGIN), list(names))])


class DeclarationsTest(unittest.TestCase):
    TYPES = """
        typedef long s32;
        typedef unsigned long u_long;
        typedef struct { short vx, vy, vz, pad; } SVECTOR;
        typedef struct { SVECTOR pos; s32* model; } Part;
        typedef struct { SVECTOR place; s32* shape; } Piece;
        typedef struct { s32 mark, count; struct { short x; Part quads[1]; } frames[1]; } SpriteAnim;
        enum { FIRST = 3, SECOND };
        """

    def compare(self, *sources):
        """What differs between the declarations of g_Test in some sources."""
        rows = [row for source in sources for row in declarations(self.TYPES + source)]
        self.assertEqual({row[0] for row in rows}, {"g_Test"})
        return differences([row[1:] for row in rows])

    def signatures(self, *sources):
        return [row[1:] for s in sources for row in declarations(self.TYPES + s, functions=True)]

    def test_task_slot_views(self):
        source = self.TYPES + """
            typedef struct { short start, frame; Part part; long extra[4]; } Effect;
            extern Effect g_BattleEffectSlots[];
            s32 g_BattleEffectSlots[100][8];
            extern s32 g_BattleDetachedSlots[60][8];
        """
        views = declarations(source)
        self.assertEqual(differences([row[1:] for row in views[:2]]), [])
        for bad, reason in (("s32 g_BattleEffectSlots[100][7];", "28-byte stride"),
                            ("s32 g_BattleDetachedSlots[100][8];", "expected 60"),
                            ("s32 *g_BattleDetachedSlots;", "must be an array")):
            with self.subTest(bad=bad), self.assertRaisesRegex(ValueError, reason):
                declarations(self.TYPES + bad)

    def test_external_functions(self):
        rows = self.signatures("static void Local(int a); static void Local(int a) {}",
                               "s32 Shared(s32 a);", "long Shared(long b) { return b; }")
        self.assertEqual(len(rows), 2)
        self.assertEqual(rows[0][0], "function")
        self.assertEqual(differences(rows), [])
        for other in ("long Shared(u_long);", "short Shared(s32);", "long Shared(s32, ...);",
                      "long Shared(void);", "long Shared(long, long);"):
            with self.subTest(other=other):
                self.assertEqual(differences(rows + self.signatures(other)), ["type"])

    def test_argument_adjustment(self):
        a = "void Apply(s32 points[10], int draw(s32));"
        b = "void Apply(s32* points, int (*draw)(long));"
        self.assertEqual(differences(self.signatures(a, b)), [])
        self.assertEqual(differences(self.signatures(a, b.replace("long", "short"))), ["type"])

    def test_unspecified_arguments(self):
        self.assertEqual(differences(self.signatures("int Read();", "int Read(short);")), [])
        self.assertEqual(differences(self.signatures("int Read();", "short Read(short);")), ["type"])
        self.assertEqual(differences(self.signatures("int Read();", "int Read(short);", "int Read(int);")), ["type"])

    def test_reviewed_signatures(self):
        rows = self.signatures("void SysMenuAddItem(int);", "void SysMenuAddItem(unsigned short);")
        self.assertTrue(reviewed_signatures("SysMenuAddItem", rows, "bginmenu"))
        self.assertFalse(reviewed_signatures("Other", rows, "bginmenu"))
        rows += self.signatures("void SysMenuAddItem(short);")
        self.assertFalse(reviewed_signatures("SysMenuAddItem", rows, "bginmenu"))

    def test_effect_work_areas(self):
        decl = "typedef struct { SVECTOR* points[20]; } MagicTrail; void MagicTrailPush(MagicTrail*, SVECTOR*);"
        rows = self.signatures(decl, decl.replace("20", "8"))
        self.assertTrue(reviewed_signatures("MagicTrailPush", rows, "magic_lgirl"))
        self.assertFalse(reviewed_signatures("MagicTrailPush", rows, "magic_tifa"))
        rows = self.signatures(decl, decl.replace("20", "8").replace("SVECTOR* points", "int a; SVECTOR* points"))
        self.assertFalse(reviewed_signatures("MagicTrailPush", rows, "magic_lgirl"))

    def test_types(self):
        self.assertEqual(self.compare("extern s32 g_Test[];", "long g_Test[] = {1, 2};"), [])
        self.assertEqual(self.compare("extern s32 g_Test[];", "u_long g_Test[] = {0};"), ["type"])
        self.assertEqual(self.compare("extern s32 g_Test;", "s32 g_Test[] = {0};"), ["type"])
        self.assertEqual(self.compare("extern s32* g_Test[2];", "extern u_long* g_Test[2];"), ["type"])
        self.assertEqual(self.compare("extern Part g_Test;", "extern Piece g_Test;"), ["name of the type"])
        self.assertEqual(self.compare("extern Part* g_Test;", "extern struct Part* g_Test;"), ["name of the type"])

    def test_numbers_of_elements(self):
        self.assertEqual(self.compare("extern s32 g_Test[SECOND];", "s32 g_Test[] = {1, 2, 3, 4};"), [])
        wrong = ["number of elements"]
        self.assertEqual(self.compare("extern s32 g_Test[FIRST];", "s32 g_Test[] = {1, 2, 3, 4};"), wrong)
        self.assertEqual(self.compare("extern s32 g_Test[sizeof(Part) / 4];", "extern s32 g_Test[4];"), wrong)
        self.assertEqual(self.compare("extern SVECTOR g_Test[2];", "SVECTOR g_Test[] = {1, 2, 3, 4};"), [])
        self.assertEqual(self.compare("extern SVECTOR g_Test[2];", "SVECTOR g_Test[] = {{1}, {2}, {3}};"), wrong)

    def test_animations(self):
        """The data has more frames than the type that the code reads."""
        frames = "struct { s32 mark, count; struct { short x; Part quads[4]; } first; struct { short x; } last; }"
        self.assertEqual(self.compare("extern SpriteAnim g_Test;", frames + " g_Test = {0};"), [])
        self.assertEqual(self.compare("extern SpriteAnim g_Test;", "extern s32 g_Test[];"), ["type"])

    def test_places_on_the_disc_are_unknown(self):
        """Their header is empty for the check. The size of such an array agrees with every number."""
        source = "enum { FILE = LBA_TEST + 2, NEXT }; extern s32 g_Test[LBA_TEST];"
        self.assertEqual(self.compare(source, "s32 g_Test[] = {1, 2};"), [])
        self.assertEqual(self.compare(source, "SVECTOR g_Test[] = {{1}};"), ["type"])

    def test_old_names_of_members(self):
        source = "Part g_Test = {pos: {1, 2}, model: 0};"
        self.assertEqual(self.compare(source, "extern Part g_Test;"), [])

    def test_unknown_parts(self):
        """A ? agrees with what it stands for, and only there."""
        known = "struct{short;struct{long;char[4]}*;long(int)*}"
        self.assertTrue(agree(known, "struct{short;struct Inner?*;long(int)*}"))
        self.assertTrue(agree("struct{short;struct Inner?*;long(int)*}", known))
        self.assertTrue(agree(known, "struct{short;struct{long;char[?]}*;long(?)*}"))
        self.assertTrue(agree("struct Outer?*", known + "*"))
        self.assertTrue(agree("struct{struct Outer?*}", "struct{<0>*}"))
        self.assertFalse(agree(known, "struct{long;struct{long;char[?]}*;long(?)*}"))
        self.assertFalse(agree("long(?)*", "short(int)*"))
        self.assertFalse(agree("char[?]", "char"))
        self.assertFalse(agree("struct Outer?*", "long*"))

    def test_unknown_parts_do_not_hide_the_rest(self):
        source = "extern struct { s32 (*call)(); s32 size; } g_Test;"
        self.assertEqual(self.compare(source, "struct { s32 (*call)(s32); short size; } g_Test;"), ["type"])
        self.assertEqual(self.compare("extern s32 (*g_Test)();", "s32 (*g_Test)(s32 a) = 0;"), [])

    def test_names_of_groups(self):
        groups = {"battle": [1], "magic_flare": [2]}
        self.assertEqual(chosen(groups, []), groups)
        self.assertEqual(chosen(groups, ["flare"]), {"magic_flare": [2]})
        self.assertEqual(chosen(groups, ["magic_flare", "battle"]), {"magic_flare": [2], "battle": [1]})
        with self.assertRaises(SystemExit):
            chosen(groups, ["flair"])

    def test_bodies_and_assembly_are_skipped(self):
        source = """
            static s32 s_Own;
            __asm__(".word 0");
            __inline__ s32 Add(s32 a) { if (a) { __asm__ volatile("nop" : : : "$8"); } return a + '}'; }
            extern s32 g_Test[2] __attribute__((aligned(8)));
            """
        self.assertEqual(self.compare(source, "s32 g_Test[] = {1, 2};"), [])


class MergeMapsTest(unittest.TestCase):
    def test_files_that_are_gone(self):
        gone = "src/retail/test/gone.c"
        effects = {"magic_x": {"gone_unit": {}}}
        plan = {"units": {gone: {}, "other": {}}, "data": {gone: []}, "effects": effects}
        with patch("builtins.print"):
            drop_missing(plan, "USA")
        self.assertEqual(plan, {"units": {"other": {}}, "data": {}, "effects": {"magic_x": {}}})

    def test_conflicting_map_is_not_staged(self):
        """A map with a contradiction stays unmerged in git, so that nobody commits one side of it."""
        script = Path(__file__).resolve().with_name("merge_retail_maps.py")
        with TemporaryDirectory() as folder:
            maps = Path(folder) / "configs/retail"
            maps.mkdir(parents=True)

            def git(*args, check=True):
                command = ["git", "-c", "user.name=t", "-c", "user.email=t@example.com", *args]
                return subprocess.run(
                    command, cwd=folder, check=check, capture_output=True, text=True
                ).stdout

            def commit(usa, jp):
                for name, units in (("USA", usa), ("JP", jp)):
                    text = json.dumps({"exe": "x", "units": units}, indent=2)
                    (maps / f"{name}.json").write_text(text + "\n")
                git("add", ".")
                git("commit", "-qm", "maps")

            git("init", "-qb", "ours")
            commit({"a": 1}, {"a": 1})
            git("checkout", "-qb", "theirs")
            commit({"a": 1, "b": 2}, {"a": 2})
            git("checkout", "-q", "ours")
            commit({"a": 1, "c": 3}, {"a": 3})
            git("merge", "theirs", check=False)
            merged = subprocess.run(
                [sys.executable, script], cwd=folder, capture_output=True, text=True
            )
            self.assertNotEqual(merged.returncode, 0)
            self.assertIn("JP/units/a", merged.stderr)
            usa = json.loads((maps / "USA.json").read_text())
            self.assertEqual(usa["units"], {"a": 1, "b": 2, "c": 3})
            unmerged = git("diff", "--name-only", "--diff-filter=U").split()
            self.assertEqual(unmerged, ["configs/retail/JP.json"])


class ReleaseTest(unittest.TestCase):
    """Settings that differ in some releases."""

    def test_shared_field_record(self):
        from check_declarations import preprocess

        shared = Path("src/common/field/field_battle.c")
        self.assertNotIn("arrows[24]", preprocess(shared, "PREVIEWS"))
        self.assertNotIn("arrows[24]", preprocess(shared, "JP"))
        self.assertIn("arrows[24]", preprocess(shared, "USA"))

    def test_international_omits_field_debugger(self):
        from check_declarations import preprocess

        debug = Path("src/common/field/field_debug.c")
        definition = "void InitFieldDebugPages(void) {"
        self.assertIn(definition, preprocess(debug, "JP"))
        self.assertNotIn(definition, preprocess(debug, "JP_INT"))

    def test_places_in_a_list(self):
        with TemporaryDirectory() as tmp:
            Path(tmp, "data.txt").write_text(
                "# comment\na.c\nb.c 0x801B0010\nc.c 0x801B0020 JP=0x801B0004\nd.c PAL_ES,JP=0x801B0008\n"
            )
            with patch("retail_data.CONFIG", Path(tmp)):
                for version, places in (
                    ("", (0, 0x10, 0x20, 0)),
                    ("JP", (0, 0x10, 4, 8)),
                    ("JP_INT", (0, 0x10, 0x20, 0)),
                    ("PAL_ES_REV1", (0, 0x10, 0x20, 8)),
                ):
                    wanted = [at and 0x801B0000 + at for at in places]
                    self.assertEqual(list(listed("data.txt", version).values()), wanted, version)

    def test_compiler_options(self):
        root = Path(__file__).resolve().parents[2]
        if not (root / "tools/old-gcc/cc1").exists():
            self.skipTest("no compiler")
        with TemporaryDirectory() as tmp:
            source = Path(tmp, "a.c")

            def code(options, release="", demo="PREVIEWS"):
                source.write_text(options + "int half(int a) { return a / 2; }\n")
                flags = f"-DRETAIL_{release}" if release else ""
                env = dict(os.environ, FF7D_VERSION=demo, FF7D_CPP_FLAGS=flags, FF7D_OBJ_CACHE="")
                command = [root / "tools/scripts/cc.sh", source, Path(tmp, "a.o")]
                subprocess.run(command, env=env, check=True, capture_output=True)
                return object_code(Path(tmp, "a.o"))[0]

            plain, unoptimized = code("//! PSYQ=4.0\n"), code("//! PSYQ=4.0 O=0\n")
            self.assertNotEqual(plain, unoptimized)
            both = "//! PSYQ=4.0\n//! JP,PAL_ES: PSYQ=4.0 O=0\n"
            for release in ("", "USA", "PAL", "JP_INT"):
                self.assertEqual(code(both, release), plain, release)
            for release in ("JP", "PAL_ES", "PAL_ES_REV1"):
                self.assertEqual(code(both, release), unoptimized, release)
            demo = "//! PSYQ=4.0\n//! SAMPLER: PSYQ=4.0 O=0\n"
            self.assertEqual(code(demo, demo="SAMPLER"), unoptimized)
            self.assertEqual(code(demo), plain)
            self.assertEqual(code(demo, "USA", demo="SAMPLER"), plain)

    def test_names_of_releases(self):
        """A release that does not exist would be ignored without a word."""
        root = Path(__file__).resolve().parents[2]
        named = set()
        for source in (root / "src/retail").rglob("*.c"):
            for line in source.read_text().splitlines()[:10]:
                if line.startswith("//!") and line.split()[1].endswith(":"):
                    named.update(line.split()[1][:-1].split(","))
        for line in (root / "configs/retail/data.txt").read_text().splitlines():
            for place in line.split()[1:] if line[:1] != "#" else ():
                named.update(place.rpartition("=")[0].split(",") if "=" in place else ())
        self.assertLessEqual(named, {*BOOT, "SAMPLER", "PREVIEWS"})


class DirectCacheTest(unittest.TestCase):
    def test_hit_and_changed_or_shadowing_header(self):
        """A stored object is used only while its inputs, and the files that could hide them, stay."""
        import retail_match as rm

        root = Path(__file__).resolve().parents[2]
        with TemporaryDirectory(dir=root / "build") as name:
            folder = Path(os.path.relpath(name, root))
            header, obj = folder / "a.h", folder / "a.o"
            header.write_text("one")
            obj.write_bytes(b"object of a.c")
            Path(f"{obj}.d").write_text(f"{obj}: {header}\n\n{header}:\n")
            env = {"FF7D_TOOLS_KEY": "t", "FF7D_VERSION": "v", "FF7D_CPP_FLAGS": ""}
            direct = rm.DirectCache(folder / "cache", "a.c", "USA", env)
            self.assertIsNone(direct.find())
            direct.add(obj, 0)
            self.assertIsNone(direct.find(), "an input newer than the compilation was stored")
            direct.add(obj, header.stat().st_mtime_ns + 1)
            self.assertEqual(direct.find(), b"object of a.c")
            self.assertEqual(direct.inputs, [str(header)])
            rm.headers_by_name("USA")["a.h"] = ["include/a.h"]
            self.assertIsNone(direct.find(), "a shadowing header was missed")
            del rm.headers_by_name("USA")["a.h"]
            header.write_text("other")
            self.assertIsNone(direct.find(), "a changed header was missed")
            obj.write_bytes(b"object of b.c")
            direct.add(obj, header.stat().st_mtime_ns + 1)
            self.assertIsNone(direct.find(), "the object of another source was used")

    def test_corrupt_cache_recompiled_and_replaced(self):
        """A mismatching cached object is recompiled once; if fresh differs, both cache layers are replaced."""
        import io
        import shutil
        from contextlib import redirect_stdout
        from unittest import mock
        import retail_match as rm

        root = Path(__file__).resolve().parents[2]
        if not (root / "tools/old-gcc/cc1").exists():
            self.skipTest("no compiler")
        version = "TESTCACHE"
        try:
          with TemporaryDirectory(dir=root / "build") as name:
            folder = Path(os.path.relpath(name, root))
            cache_dir = folder / "objcache"
            src = folder / "src/retail/submar/t_cache.c"
            src.parent.mkdir(parents=True, exist_ok=True)
            out_dir = folder / "work"
            origin = 0x80010000
            good_c = "//! PSYQ=4.0\nint t_cache_fn(int a) { return a + 1; }\n"
            bad_c = "//! PSYQ=4.0\nint t_cache_fn(int a) { return a + 99; }\n"

            # Build the planted bad object first with cache off, keeping the same source filename.
            src.write_text(bad_c)
            with mock.patch.dict(os.environ, {"FF7D_OBJ_CACHE": ""}):
                bad_obj = rm.compile_unit(src, version, out_dir / "bad", {"origin": origin}, b"")
                bad_bytes = bad_obj.read_bytes()

            # Build the real object with cache on so both cache layers (direct + cc.sh) are populated.
            src.write_text(good_c)
            with mock.patch.dict(os.environ, {"FF7D_OBJ_CACHE": str(cache_dir)}):
                good_obj = rm.compile_unit(src, version, out_dir / "good", {"origin": origin}, b"")
                good_bytes = good_obj.read_bytes()
            self.assertNotEqual(good_bytes, bad_bytes)

            good_text, _, _ = object_code(good_obj)
            entry = {"size": len(good_text), "addresses": {".text": hex(origin)}}
            linked_good = link(good_obj, entry)
            img = folder / "main.bin"
            img.write_bytes(linked_good)
            sha = hashlib.sha1(linked_good).hexdigest()
            manifest = {
                "boot": "TEST",
                "sha1": sha,
                "gp": origin,
                "modules": {"submar": {"path": str(img), "origin": origin, "size": len(linked_good), "sha1": sha}},
            }
            plan_path = folder / "plan.json"
            plan_path.write_text(
                json.dumps({"exe": sha, "modules": {"submar": sha}, "units": {str(src): entry}})
            )

            # Locate both cache layers and plant the bad object in both.
            direct_objs = list((cache_dir / "direct").rglob("*.o"))
            cc_objs = [p for p in cache_dir.rglob("*.o") if "direct" not in p.parts]
            self.assertEqual(len(direct_objs), 1)
            self.assertEqual(len(cc_objs), 1)
            for cached in direct_objs + cc_objs:
                cached.write_bytes(bad_bytes)

            # Verify mode should detect mismatch, recompile once, replace both cache layers, warn, and pass.
            buf = io.StringIO()
            with (
                mock.patch.dict(os.environ, {"FF7D_OBJ_CACHE": str(cache_dir)}),
                mock.patch.object(rm, "address_map", return_value=plan_path),
                mock.patch.object(rm, "listed", return_value=[]),
                mock.patch.object(rm, "compile_ahead"),
                mock.patch.object(rm, "match_effects"),
                mock.patch.object(rm, "match_extra", return_value={"assembly": []}),
                redirect_stdout(buf),
            ):
                rm.run(version, manifest, "verify")
            self.assertIn("WARNING:", buf.getvalue())
            self.assertIn(str(src), buf.getvalue())
            self.assertEqual(direct_objs[0].read_bytes(), good_bytes)
            self.assertEqual(cc_objs[0].read_bytes(), good_bytes)

            # Genuine mismatch (disc bytes differ from fresh compile): must fail without cache warning.
            wrong = bytes([linked_good[0] ^ 1]) + linked_good[1:]
            img.write_bytes(wrong)
            wrong_sha = hashlib.sha1(wrong).hexdigest()
            manifest["sha1"] = wrong_sha
            manifest["modules"]["submar"]["sha1"] = wrong_sha
            plan_path.write_text(
                json.dumps({"exe": wrong_sha, "modules": {"submar": wrong_sha}, "units": {str(src): entry}})
            )
            buf2 = io.StringIO()
            with (
                mock.patch.dict(os.environ, {"FF7D_OBJ_CACHE": str(cache_dir)}),
                mock.patch.object(rm, "address_map", return_value=plan_path),
                mock.patch.object(rm, "listed", return_value=[]),
                mock.patch.object(rm, "compile_ahead"),
                mock.patch.object(rm, "match_effects"),
                mock.patch.object(rm, "match_extra", return_value={"assembly": []}),
                redirect_stdout(buf2),
            ):
                with self.assertRaises(ValueError):
                    rm.run(version, manifest, "verify")
            self.assertNotIn("WARNING:", buf2.getvalue())
        finally:
            shutil.rmtree(root / "build" / version, ignore_errors=True)



class MaspsxGpTest(unittest.TestCase):
    def test_load_li_waw_hazard_depends_on_aspsx_version(self):
        asm_in = "\t.text\n\t.ent f\nf:\n\tlw\t$2,0($2)\n\t#nop\n\tli\t$2,0x60000000\n\tsw\t$2,0($3)\n\t.end f\n"
        script = str(Path(__file__).resolve().parent / "maspsx_gp.py")
        p221 = subprocess.run(
            [sys.executable, script, "--aspsx-version=2.21"],
            input=asm_in, text=True, capture_output=True, check=True,
        )
        p234 = subprocess.run(
            [sys.executable, script, "--aspsx-version=2.34"],
            input=asm_in, text=True, capture_output=True, check=True,
        )
        lines221 = [l.split("#")[0].strip() for l in p221.stdout.splitlines() if l.split("#")[0].strip()]
        lines234 = [l.split("#")[0].strip() for l in p234.stdout.splitlines() if l.split("#")[0].strip()]
        self.assertIn("nop", lines221)
        self.assertNotIn("nop", lines234)


class ReferenceNamesTest(unittest.TestCase):
    def test_placeholder_is_no_name(self):
        names = reference_names("D_80034CF0 = 0x80034CF0;\nfunc_80034D18 = 0x80034D18;\nCdInit = 0x80034D20;\n")
        self.assertEqual(dict(names), {0x80034D20: {"CdInit"}})


class DebtCheckTest(unittest.TestCase):
    def test_no_unexplained_debt(self):
        import check_debt

        _, errors = check_debt.check()
        self.assertEqual(errors, [], "\n".join(errors[:20]))


class NonmatchingCompileTest(unittest.TestCase):
    def test_nonmatching_files_compile(self):
        from concurrent.futures import ThreadPoolExecutor

        root = Path(__file__).resolve().parents[2]
        if not (root / "tools/old-gcc/cc1").exists() or not (root / "tools/old-gcc-2.6.3/cc1").exists():
            self.skipTest("no compiler")

        sources = sorted((root / "nonmatching").rglob("*.c"))
        self.assertGreater(len(sources), 0)

        with TemporaryDirectory() as tmp:
            def compile_one(src):
                rel = src.relative_to(root)
                ver = rel.parts[1]
                env_ver = "PREVIEWS" if ver == "retail" else ver
                extra = []
                if ver == "retail" and len(rel.parts) > 2 and rel.parts[2] == "submar":
                    extra = ["-Isrc/retail/submar", "-Inonmatching/retail/submar"]
                out = Path(tmp) / ("_".join(rel.parts) + ".o")
                env = dict(os.environ, FF7D_VERSION=env_ver, FF7D_OBJ_CACHE="")
                p = subprocess.run(
                    [str(root / "tools/scripts/cc.sh"), str(src), str(out)] + extra,
                    cwd=root,
                    env=env,
                    capture_output=True,
                )
                if p.returncode != 0:
                    err = (p.stderr or p.stdout).decode("utf-8", "replace").strip().splitlines()
                    return f"{rel}: {' | '.join(err[:3])}"
                return None

            with ThreadPoolExecutor(max_workers=2) as pool:
                failures = [err for err in pool.map(compile_one, sources) if err]
        self.assertEqual(failures, [], "\n".join(failures))


class NonmatchingEquivalenceTest(unittest.TestCase):
    def test_texture_page_in_both_renderers(self):
        import verify_nonmatching_equiv as vne

        if not (vne.ROOT / "tools/old-gcc/cc1").exists() or not shutil.which("mipsel-linux-gnu-as"):
            self.skipTest("no compiler or cross binutils")
        name = "BattleModelAddTexturePage"
        for version, base in (("PREVIEWS", 0x800D2E4C), ("SAMPLER", 0x800B4230)):
            with self.subTest(version=version), TemporaryDirectory() as tmp:
                renderer = vne.ROOT / vne.overlay_sources(version, "battle") / "battle_draw.s"
                source = vne.ROOT / "nonmatching" / version / "battle" / (name + ".c")
                original, labels = vne.assemble_and_link(renderer, tmp, base_addr=base)
                compiled, symbols = vne.compile_and_link(source, tmp, version=version)
                # Nine instructions through the return delay slot. The next
                # bytes of the assembly file belong to the renderer's counters.
                offset = labels[name] - base
                start = symbols[name] - 0x80020000
                self.assertEqual(compiled[start:start + 36], original[offset:offset + 36])

    def test_gte_psx_spx_ops(self):
        import verify_nonmatching_equiv as vne

        g = vne.GTE()
        # NCLIP: (0,0), (10,0), (0,10) -> 10*10 = 100
        g.write_dr(12, 0)
        g.write_dr(13, 10)
        g.write_dr(14, 10 << 16)
        g.exec_cmd(0x4B400006)
        self.assertEqual(vne.s32(g.read_dr(24)), 100)

        # OP (sf=0): (D1,D2,D3)=(2,3,4) x (IR1,IR2,IR3)=(5,6,7) -> (-3, 6, -3)
        g.write_cr(0, 2)
        g.write_cr(2, 3)
        g.write_cr(4, 4)
        g.write_dr(9, 5)
        g.write_dr(10, 6)
        g.write_dr(11, 7)
        g.exec_cmd(0x4B70000C)
        self.assertEqual((vne.s32(g.read_dr(25)), vne.s32(g.read_dr(26)), vne.s32(g.read_dr(27))), (-3, 6, -3))

        # AVSZ3: ZSF3=0x555 (1/3), SZ1=SZ2=SZ3=300 -> OTZ ~= 300
        g.write_cr(29, 0x0555)
        g.write_dr(17, 300)
        g.write_dr(18, 300)
        g.write_dr(19, 300)
        g.exec_cmd(0x4B58002D)
        self.assertEqual(g.read_dr(7), (0x0555 * 900) >> 12)

    def test_nonmatching_equiv_smoke(self):
        import verify_nonmatching_equiv as vne

        root = Path(__file__).resolve().parents[2]
        if not (root / "tools/old-gcc/cc1").exists() or not shutil.which("mipsel-linux-gnu-as"):
            self.skipTest("no compiler or cross binutils")
        vne.verify_lzss(5, 20261225, "PREVIEWS")
        vne.verify_lzss(5, 20261226, "SAMPLER")
        vne.verify_highway(5, 20261227)
        vne.verify_jet(5, 20261228)
        vne.verify_world(5, 20261229)
        vne.verify_main_misc(5, 20261230)
        vne.verify_battle_flips(5, 20261231, "PREVIEWS")
        vne.verify_battle_flips(5, 20261232, "SAMPLER")
        vne.verify_battle_sprites(5, 20261233, "PREVIEWS")
        vne.verify_battle_sprites(5, 20261234, "SAMPLER")
        vne.verify_battle_models(5, 20261235, "PREVIEWS")
        vne.verify_battle_models(5, 20261236, "SAMPLER")
        vne.verify_field(5, 20261237, "PREVIEWS")
        vne.verify_field(5, 20261238, "SAMPLER")


if __name__ == "__main__":
    unittest.main()
