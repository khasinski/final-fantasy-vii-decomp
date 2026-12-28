"""Static analysis of the three locally extracted US PSX discs. Standard library only."""

import argparse
import functools
import hashlib
import itertools
import json
import re
import struct
import zlib
from pathlib import Path
from typing import NamedTuple

from ff7_lzss import lzs_bytes
from overlay_io import overlay_sources

ROOT = Path(__file__).resolve().parents[2]
S, P, R = [ROOT / "disc/extracted" / v for v in ("SAMPLER", "PREVIEWS", "RETAIL")]
FIELDS = [
    "STARTMAP",
    "BLACKBG1",
    "BLACKBG9",
    "MD1STIN",
    "MD1_1",
    "MD1_2",
    "NRTHMK",
    "NMKIN_1",
    "ELEVTR1",
    "NMKIN_2",
    "NMKIN_3",
    "NMKIN_4",
    "NMKIN_5",
]


def u16(b, i=0):
    return struct.unpack_from("<H", b, i)[0]


def lzs(path):
    return lzs_bytes(path.read_bytes())


def kernel(path):
    data = path.read_bytes()
    i = 0
    blocks = []
    while i + 6 <= len(data):
        size, raw, kind = struct.unpack_from("<HHH", data, i)
        if kind == 65535:
            break
        block = zlib.decompress(data[i + 6 : i + 6 + size], 31)
        assert len(block) == raw
        blocks.append(block)
        i += 6 + size
    return blocks


def scenes(root):
    data = (root / "BATTLE/SCENE.BIN").read_bytes()
    blocks = []
    for i in range(0, len(data), 8192):
        for offset in struct.unpack_from("<16I", data, i):
            if offset == 0xFFFFFFFF:
                break
            blocks.append(zlib.decompress(data[i + offset * 4 : i + 8192], 31))
    return blocks


def field(root, name):
    if root == S:
        return [lzs(root / f"NARITA/{name}.ATE")]
    data = lzs(root / f"FIELD/{name}.DAT")
    offsets = struct.unpack_from("<7I", data)
    starts = [x - offsets[0] + 28 for x in offsets] + [len(data)]
    return [data[a:b] for a, b in itertools.pairwise(starts)]


def dialogs(b):
    d = b[u16(b, 4) :]
    return [d[u16(d, 2 + 2 * i) :].split(b"\xff")[0] for i in range(u16(d, 2) // 2 - 1)]


@functools.lru_cache(None)
def opcodes(root):
    folder = ROOT / overlay_sources(root.name, "field")
    src = (folder / "field_event.c").read_text()
    ops = re.findall(
        r"OpcodeFunc(\w+)", src.split("g_FieldOpcodes[256]")[1].split("};")[0]
    )
    assert len(ops) == 256
    code = (folder / "field_opcodes.c").read_text()
    # PREVIEWS groups its handlers in source order inside the same translation unit.
    code = re.sub(r'^#include "(field_\w+\.inc)"', lambda m: (folder / m[1]).read_text(), code, flags=re.M)
    sizes = {}
    for name, body in re.findall(
        r"OpcodeFunc(\w+)\(void\) \{(.*?)\n\}", code, re.DOTALL
    ):
        lengths = set(map(int, re.findall(r"PC_INC\((\d+)\);", body)))
        if len(lengths) == 1:
            sizes[name] = lengths.pop()
    return ops, sizes


class ScriptDirectory(NamedTuple):
    author: str
    event: str
    actors: list[tuple[str, tuple[int, ...]]]
    code_start: int


def script_directory(root, b):
    """Keep the original entity IDs, including empty and repeated eight-byte names."""
    header, slots = (24, 16) if root == S else (32, 32)
    names_end = header + 8 * b[2]
    start = names_end + 4 * u16(b, 6)
    end = start + 2 * slots * b[2]
    if end > u16(b, 4) or end > len(b):
        raise ValueError("script table extends past the code")
    names = [
        b[pos:pos + 8].split(b"\0", 1)[0].decode("cp932")
        for pos in range(header - 16, names_end, 8)
    ]
    scripts = list(struct.iter_unpack(f"<{slots}H", b[start:end]))
    return ScriptDirectory(names[0], names[1], list(zip(names[2:], scripts, strict=True)), end)


def instructions(root, b, directory=None):
    # PC_INC covers fixed handlers. Shared helpers, branches and variable-length
    # instructions are decoded separately from field_opcodes.c.
    early = root == S
    ops, fixed = opcodes(S if early else P)
    sizes = fixed.copy()
    sizes.update(
        Ret=1, Skip=2, Lskip=3, Back=2, Lback=3, Music=2, Musvt=2, Musvm=2, Gmovr=1
    )
    if not early:
        sizes.update(
            Req=3,
            Reqsw=3,
            Reqew=3,
            Preq=3,
            Prqsw=3,
            Prqew=3,
            Retto=2,
            Pmova=2,
            Wsizw=10,
            KeyEx=4,
            Keyon=4,
            Keyof=4,
            Pdira=2,
            Ptura=4,
            Mova=2,
            Tura=4,
            Dira=2,
        )
    if directory is None:
        directory = script_directory(root, b)
    pc = directory.code_start
    entries = {offset for _, slots in directory.actors for offset in slots}
    end = u16(b, 4)
    while pc < end:
        entries.discard(pc)
        op = ops[b[pc]]
        if op == "Kawai":
            size = b[pc + 1]
        elif op == "Spcal":
            size = [3, 6, 4, 4, 2, 2, 3, 3, 4, 2, 2][b[pc + 1] - 245]
        else:
            size = sizes.get(op)
        assert size and pc + size <= end, (hex(pc), op, b[pc - 12 : pc + 16].hex())
        yield pc, op, b[pc : pc + size]
        pc += size
    assert not entries - {end}, sorted(entries)[:10]


def check_branches(code):
    positions = {i for i, _, _ in code}
    branches = 0
    for pc, op, d in code:
        if op in ("Back", "Lback"):
            dst = pc - int.from_bytes(d[1:], "little")
        elif op in (
            "Skip",
            "If",
            "If2",
            "If2u",
            "Key",
            "Keyon",
            "Keyof",
            "KeyEx",
            "Prtyq",
            "Membq",
        ):
            dst = pc + len(d) - 1 + d[-1]
        elif op in ("Lskip", "Lif", "Lif2", "Lif2u"):
            dst = pc + len(d) - 2 + u16(d, len(d) - 2)
        else:
            continue
        assert dst in positions, (pc, op, dst)
        branches += 1
    return branches


def walkmesh(root, name):
    data = lzs(S / f"NARITA/{name}.ID") if root == S else field(root, name)[1]
    # FieldWalkmesh = 4-byte header, 3 SVECTORs and 3 s16 neighbours per triangle.
    # DAT alignment can add two unrelated bytes after the last neighbour.
    end = 4 + 30 * u16(data)
    assert len(data) - end in (0, 2)
    return data[:end]


def analyze_field(root, name):
    parts = field(root, name)
    b = parts[0]
    directory = script_directory(root, b)
    code = list(instructions(root, b, directory))
    jumps = check_branches(code)
    messages, battles, exits, movies, parties = [], [], [], [], []
    for pc, op, d in code:
        if op in ("Mes", "Ask", "Mpnam"):
            messages.append(d[{"Mes": 2, "Ask": 3, "Mpnam": 1}[op]])
        if op == "Batle" and not d[1] & 15:
            battles.append(u16(d, 2))
        if op == "Mjump":
            exits.append(u16(d, 1))
        if op == "Pmvie":
            movies.append(d[1])
        if op == "Prtye":
            parties.append(d[1:].hex(" ").upper())
    gates, random = set(), set()
    if root != S:
        gates = {u16(parts[4], 74 + i * 24) for i in range(12)} - {32767}
        for t in (parts[5][:24], parts[5][24:48]):
            if t[0] & 1:
                random.update(
                    x & 1023 for x in struct.unpack_from("<10H", t, 2) if x >> 10
                )
    return {
        "author": directory.author,
        "event": directory.event,
        "actors": [[label, slots[0]] for label, slots in directory.actors],
        "entities": b[2],
        "models": b[3],
        "ops": len(code),
        "jumps": jumps,
        "refs": sorted(set(messages)),
        "fights": sorted(set(battles)),
        "random": sorted(random),
        "gates": sorted(gates),
        "exits": sorted(set(exits)),
        "movies": movies,
        "parties": parties,
        "rate": parts[5][1] if root != S else None,
        "mesh": u16(parts[1]) if root != S else u16(walkmesh(S, name)),
    }


def listing(root):
    lines = (ROOT / f"disc/{root.name}.listing.txt").read_text().splitlines()
    result = {}
    for line in lines:
        lba, size, name = line.split(maxsplit=2)
        p = root / name
        assert p.stat().st_size == int(size), name
        result[name] = [int(lba), int(size), hashlib.sha256(p.read_bytes()).hexdigest()]
    assert len(result) == len(lines) == sum(p.is_file() for p in root.rglob("*"))
    return result


def raw_scan(root, files):
    # MODE2 Form 2 movie payload extends beyond the extractor's first 2048 bytes.
    key = {S: "Sampler", P: "Previews", R: "Disc 1"}[root]
    (image,) = (ROOT / "disc").glob(f"*USA*{key}*/*.bin")
    gaps, movies = [], {}
    with image.open("rb") as f:
        last = 0
        for name, (lba, size, _) in sorted(files.items(), key=lambda e: e[1][0]):
            if last and lba - last >= 500:
                f.seek(last * 2352)
                nonzero = []
                for i in range(last, lba):
                    block = f.read(2352)[24:2072]
                    if block.strip(b"\0"):
                        nonzero.append(i)
                gaps.append([last, lba - 1, nonzero])
            last = lba + (size + 2047) // 2048
            if name.endswith((".MOV", ".STR")):
                f.seek(lba * 2352)
                digest = hashlib.sha256()
                for _ in range(lba, last):
                    block = f.read(2352)
                    assert len(block) == 2352 and block[15] == 2
                    digest.update(block[24 : 2348 if block[18] & 32 else 2072])
                movies[name] = digest.hexdigest()
        f.seek(0)
        digest = hashlib.sha256()
        for block in iter(lambda: f.read(1024 * 1024), b""):
            digest.update(block)
    return {"gaps": gaps, "movies": movies, "image": digest.hexdigest()}


def akao(root, name):
    b = field(root, name)[0]
    extra = (24 if root == S else 32) + 8 * b[2]
    offsets = list(struct.unpack_from(f"<{u16(b, 6)}I", b, extra)) + [len(b)]
    blocks = [b[i:j] for i, j in itertools.pairwise(offsets)]
    assert all(x.startswith(b"AKAO") for x in blocks)
    return blocks


def bank_scan(root, maps):
    # Compare one copy of the complete shared opening bank, including duplicate slots.
    bank = dialogs(field(root, "MD1STIN")[0])
    shared = []
    for name in maps:
        b = field(root, name)[0]
        if (
            u16(b, 4) + 4 <= len(b)
            and u16(b, u16(b, 4)) == len(bank)
            and dialogs(b) == bank
        ):
            shared.append(name)
    refs = [sorted(n for n in shared if i in maps[n]["refs"]) for i in range(len(bank))]
    return {
        "names": shared,
        "refs": refs,
        "unique": len(set(bank)),
        "duplicates": [
            [j for j, t in enumerate(bank) if t == x and j != i]
            for i, x in enumerate(bank)
        ],
        "blank": [i for i, x in enumerate(bank) if not x],
    }


def scene_rows(root):
    chunks = scenes(root)
    w = 16 if root == P else 32
    assert len(chunks) == 256 and all(len(b) == 6688 + 35 * w for b in chunks)
    rows = []
    for b in chunks:
        units = {}
        for j, mid in enumerate(struct.unpack_from("<3H", b)):
            if mid == 65535:
                continue
            off = 664 + j * (152 + w)
            hp, xp, gil = struct.unpack_from("<III", b, off + w + 132)
            units[mid] = (hp, xp, gil)
        for k in range(4):
            enemies = [u16(b, 280 + k * 96 + 16 * j) for j in range(6)]
            ids = [x for x in enemies if x != 65535]
            stage = u16(b, 8 + 20 * k)
            assert bool(ids) == (stage != 65535)
            rows.append(
                [stage, ids, {x: units[x] for x in sorted(set(ids))}] if ids else None
            )
    return rows


def sampler_rows(k):
    rows = []
    for i in range(16):
        data = k[3][92 * i : 92 * (i + 1)]
        enemies = [u16(data, 20 + j * 12) for j in range(6)]
        ids = [x for x in enemies if x != 65535]
        rows.append(
            [
                u16(data),
                ids,
                {
                    x: struct.unpack_from("<III", k[6], 84 * x + 72)
                    for x in sorted(set(ids))
                },
            ]
        )
    return rows


def party(root, k):
    early = root == S
    save = kernel(S / "BATTLE/SAVEDATA.BIN")[0] if early else k[3]
    stride = 64 if early else 132
    result = []
    for i in range(3):
        data = save[stride * i : stride * (i + 1)]
        hp, _, mp, _ = struct.unpack_from("<4H", data, 52 if early else 44)
        slots = k[7][36 * i : 36 * i + 16] if early else data[64:128:4]
        result.append([data[1], hp, mp, [x for x in slots if x != 255]])
    return result


def model_parts(file):
    b = lzs(file)
    offsets = list(struct.unpack_from(f"<{u16(b)}I", b, 4)) + [len(b)]
    return [b[i:j] for i, j in itertools.pairwise(offsets)]


def model_scan():
    # Match the entire unpacked archive, then look for matches of its first part.
    retail = {
        int(p.stem[5:]): model_parts(p) for p in sorted(R.glob("ENEMY*/ENEMY*.LZS"))
    }
    assert len(retail) == 370
    rows = []
    for i in range(60):
        p = P / f"ENEMY1/ENEMY{i:03}.LZS"
        data = model_parts(p)
        if data == retail[i]:
            continue
        same = [j for j, x in retail.items() if x == data]
        first = [j for j, x in retail.items() if x[0] == data[0]]
        rows.append([i, same, first, len(data), len(data[0])])
    return rows


def text_changes(a, b):
    # Count raw, terminated strings. Identical pointer offsets are not required.
    def strings(data):
        return [data[u16(data, i) :].split(b"\xff")[0] for i in range(0, u16(data), 2)]

    result = []
    for i, (x, y) in enumerate(zip(a, b)):
        changes = []
        if i >= 9:
            left, right = strings(x), strings(y)
            assert len(left) == len(right)
            changes = [j for j, (s, t) in enumerate(zip(left, right)) if s != t]
        result.append([len(x), len(y), x == y, changes])
    return result


def debug_references(root, address):
    """Check aligned direct MIPS jumps, calls and absolute words, without inferring reachability."""
    from overlay_io import load_overlay, read_manifest

    paths = {
        e["path"] for e in read_manifest(ROOT / "configs" / root.name / "overlays.txt")
    }
    paths.update("MAGIC/" + f.name for f in (root / "MAGIC").glob("*.BIN"))
    paths.add("FF7/PSX.EXE" if root == S else "FF7.EXE")
    target = (address >> 2) & 0x03FFFFFF
    words = {address, 0x08000000 | target, 0x0C000000 | target}
    hits = []
    for path in sorted(paths):
        data = load_overlay(root / path)
        for i, (word,) in enumerate(
            struct.iter_unpack("<I", data[: len(data) // 4 * 4])
        ):
            if word in words:
                hits.append([path, i * 4, hex(word)])
    return hits


def verify_sampler(k):
    # The sampler uses an earlier table for in-game letters.
    messages = k[8]
    for i, name in [(10, "Yamada"), (11, "Piccard")]:
        offset = 256 + u16(messages, 2 * i)
        encoded = bytes(ord(c) + (0x73 if c.isupper() else 0x33) for c in name)
        assert messages[offset:].split(b"\xff")[0] == encoded
    for addr in [0x800C85A8, 0x800A0184, 0x80013538]:
        assert not debug_references(S, addr)
    assert [x[0] for x in debug_references(S, 0x80013FC4)] == ["BATTLE/BATTLE.BIN"]
    assert [x[0] for x in debug_references(P, 0x80022658)] == ["BATTLE/BROM.X"]
    assert not (S / "MORIYA/NULL.DAT").read_bytes().strip(b"\0")
    assert (S / "SOUND/OA.SND").read_bytes() in field(S, "MD1STIN")[0]
    assert all(
        (S / "SOUND/LOOPTEST.SND").read_bytes() not in field(S, n)[0]
        for n in FIELDS[3:]
    )


def verify_save_point():
    """Follow named entry points, since the instruction bank also contains unreachable code."""
    for root in (P, R):
        data = field(root, "NMKIN_4")[0]
        directory = script_directory(root, data)
        code = {pc: (name, raw) for pc, name, raw in instructions(root, data, directory)}
        (save,) = [slots for name, slots in directory.actors if name == "save"]
        lines = [slots for name, slots in directory.actors if name == "savel0"]
        assert code[save[0]] == ("Char", b"\xa1\x01")
        if root == P:
            assert code[save[0] + 6] == ("Visi", b"\xa4\x00")
            assert not lines
        else:
            assert code[save[0] + 2][0] == "Xyzi"
            (line,) = lines
            assert code[line[0]][0] == "Line"
            # Slot 5 is SCRIPT_TOUCH_ON. The IF can skip this message.
            assert code[line[5] + 25] == ("Mes", b"\x40\x00\x1a")


def verify_minigames(files):
    source = (ROOT / "src/PREVIEWS/main/main.c").read_text()
    targets = re.findall(r"Yamada yama_mini_(\w+) = {(\d+), (\d+)}", source)
    assert len(targets) == 7
    for name, sector, length in targets:
        movie = "US_FFT" if name in {"highway", "chocobo"} else "US_BUSI"
        start, size, _ = files[f"MOVIE/{movie}.MOV"]
        offset = (int(sector) - start) * 2048
        assert 0 <= offset and offset + int(length) <= size


def audit():
    roots = S, P, R
    files = [listing(r) for r in roots]
    raw = [raw_scan(r, f) for r, f in zip(roots, files)]
    names = [
        FIELDS[3:],
        FIELDS,
        sorted(p.stem for p in (R / "FIELD").glob("*.DAT") if p.stat().st_size != 2048),
    ]
    maps = [{n: analyze_field(r, n) for n in ns} for r, ns in zip(roots, names)]
    assert [m["MD1_1"]["event"] for m in maps] == ["md1_1e", "md1_1", "md1_1"]
    assert all(m["MD1_1"]["author"] == "kita" for m in maps)
    assert [opcodes(root)[0][0xA4] for root in (S, P)] == ["Show", "Visi"]
    banks = [bank_scan(r, m) for r, m in zip(roots, maps)]
    rows = [sampler_rows(kernel(S / "BATTLE/KERNEL.BIN")), scene_rows(P), scene_rows(R)]
    links = []
    for m in maps:
        lookup = {}
        for n, stats in m.items():
            for i in sorted(set(stats["fights"] + stats["random"])):
                lookup.setdefault(i, []).append(n)
        links.append(lookup)
    music = {}
    for n in FIELDS[3:]:
        assert akao(P, n) == akao(R, n)
        music[n] = [[u16(x, 4) for x in akao(r, n)] for r in (S, P)]
    movies = []
    for r, f in zip(roots, files):
        sectors = {v[0]: name for name, v in f.items()}
        if r == S:
            # Six MovieInfo records in the Sampler EXE, before the separate MOVIE_ID.BIN format.
            exe = (S / "FF7/PSX.EXE").read_bytes()
            symbols = (ROOT / "configs/SAMPLER/sym.main.txt").read_text()
            address = int(re.search(r"^g_MovieInfo = (0x[0-9A-Fa-f]+);", symbols, re.M)[1], 16)
            start = 0x800 + address - struct.unpack_from("<I", exe, 0x18)[0]
            table = [struct.unpack_from("<II", exe, start + i * 20) for i in range(6)]
            assert all(sector in sectors for sector, _ in table)
        else:
            table = [
                (x[0], x[-2])
                for x in struct.iter_unpack(
                    "<II6H", (r / "MINT/MOVIE_ID.BIN").read_bytes()
                )
            ]
        movies.append([[sectors.get(s), frames] for s, frames in table])
    ks = [
        kernel(S / "BATTLE/KERNEL.BIN"),
        kernel(P / "INIT/KERNEL.BIN"),
        kernel(R / "INIT/KERNEL.BIN"),
    ]
    verify_sampler(ks[0])
    verify_save_point()
    verify_minigames(files[1])
    assert all(walkmesh(P, n) == walkmesh(R, n) for n in FIELDS[3:])
    assert [n for n in FIELDS[3:] if walkmesh(S, n) != walkmesh(R, n)] == [
        "MD1_1",
        "MD1_2",
        "NMKIN_2",
        "NMKIN_3",
        "NMKIN_4",
    ]
    assert all(last == [end] for disk in raw[:2] for _, end, last in disk["gaps"])
    assert sum(len(row[3]) for row in text_changes(ks[1], ks[2])) == 399
    assert all(formation[i] for formation, ids in zip(rows, links) for i in ids)
    assert sum(a[1] == b[1] for a, b in zip(rows[1], rows[2]) if a and b) == 980
    assert [
        i for i, (a, b) in enumerate(zip(rows[1], rows[2])) if bool(a) != bool(b)
    ] == [16, 17, 18, 19]
    # Guard the edition-specific conclusions in the accompanying article.
    assert list(map(len, files)) == [120, 693, 3377]
    assert list(map(len, maps)) == [10, 13, 703]
    assert list(map(len, links)) == [12, 26, 544]
    assert [sum(bool(x) for x in b["refs"]) for b in banks] == [49, 71, 83]
    assert [sum(bool(y) for y in x) for x in rows] == [16, 1000, 996]
    assert set(links[0]) == set(range(4, 16)) and set(links[1]) == set(
        range(300, 325)
    ) | {999}
    assert all(rows[1][i] and not rows[2][i] for i in range(16, 20))
    assert rows[1][324][2][22][0] == 1800 and rows[2][324][2][22][0] == 800
    assert (
        maps[1]["NRTHMK"]["exits"] == [2] and movies[1][23][0] == "MOVIE/USSAMPLE.STR"
    )
    assert not {0, 1}.intersection(
        {i for n in FIELDS[3:] for i in maps[1][n]["gates"] + maps[1][n]["exits"]}
    )
    assert all(
        files[1][f"FIELD/{n}.{ext}"][2] == files[2][f"FIELD/{n}.{ext}"][2]
        for n in FIELDS
        for ext in ("MIM", "BSX")
    )
    changes = [
        i for i, (a, b) in enumerate(zip(scenes(P), scenes(R))) if a[:664] != b[:664]
    ]
    return {
        "files": files,
        "raw": raw,
        "maps": [{n: v for n, v in m.items() if n in FIELDS} for m in maps],
        "banks": banks,
        "rows": rows,
        "links": links,
        "music": music,
        "movies": movies,
        "models": model_scan(),
        "changes": changes,
        "party": [party(r, k) for r, k in zip(roots, ks)],
        "kernel": text_changes(*ks[1:]),
        "counts": [
            [
                len(m),
                sum(a["ops"] for a in m.values()),
                sum(a["jumps"] for a in m.values()),
            ]
            for m in maps
        ],
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--write",
        action="store_true",
        help="refresh the embedded data in docs/index.html",
    )
    args = parser.parse_args()
    if not __debug__:
        parser.error("Verification requires assertions. Run Python without -O.")
    data = audit()
    page = ROOT / "docs/index.html"
    start = '<script id="audit" type="application/json">'
    html = page.read_text()
    before, rest = html.split(start)
    current, after = rest.split("</script>", 1)
    payload = json.dumps(data, ensure_ascii=True, separators=(",", ":")).replace(
        "<", "\\u003c"
    )
    if args.write:
        page.write_text(before + start + payload + "</script>" + after)
    elif current != payload:
        raise SystemExit(
            "Data differs. Inspect the sources and run with --write to refresh."
        )
    print("Verified", data["counts"], "(maps, instructions, branches)")


if __name__ == "__main__":
    main()
