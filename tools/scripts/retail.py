"""Partial retail PSX targets. Identify Disc 1 by SYSTEM.CNF and, for Spain, KERNEL.BIN."""

import argparse
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
import zlib
from pathlib import Path

from extract_iso import read_extent, read_sector, walk
from overlay_io import read_manifest
from snow_poses import compare_poses

ROOT = Path(__file__).resolve().parents[2]
BOOT = {
    "USA": "SCUS_941.63",
    "JP": "SLPS_007.00",
    "JP_INT": "SLPS_010.57",
    "PAL": "SCES_008.67",
    "PAL_FR": "SCES_008.68",
    "PAL_DE": "SCES_008.69",
    "PAL_ES": "SCES_009.00",
    "PAL_ES_REV1": "SCES_009.00",
}
ES_KERNEL = {
    "PAL_ES": "fa320020aefb9f1d34526d86dd24dd83bf74558e",
    "PAL_ES_REV1": "cb80a70d74aa332017187d6c62ebd7ad37939d1a",
}
USA_SHA1 = "a95e8b16b97071203b953bb81a33980509262f30"


def address_map(version):
    # Both Spanish releases have identical executable and module files.
    key = "PAL_ES" if version == "PAL_ES_REV1" else version
    return ROOT / "configs" / "retail" / (key + ".json")


def cross():
    """Prefix of the names of the binutils."""
    return os.environ.get("FF7D_CROSS", "mipsel-linux-gnu-")


def named_addresses(unit):
    """Yield the names that a unit of a map refers to, with their addresses. Its own sections have none."""
    for group in unit.get("groups", [unit]):
        for name, value in group["addresses"].items():
            if name[0] != ".":
                yield name, value


def disc_number(f, files):
    """Some discs share a boot serial. Use the in-game marker when present."""
    for path in ("MINT/DISKNUM.CNF", "MINT/DISKINFO.CNF"):
        if path in files:
            marker = read_extent(f, *files[path])[:8]
            break
    else:
        return None
    if marker not in (b"DISK0001", b"DISK0002", b"DISK0003"):
        raise ValueError(f"unknown disc marker {marker!r}")
    return int(marker[-1:])


def identify(f, boot, entries):
    if boot == BOOT["PAL_ES"]:
        if "INIT/KERNEL.BIN" not in entries:
            raise ValueError("Spanish disc missing INIT/KERNEL.BIN")
        sha = hashlib.sha1(read_extent(f, *entries["INIT/KERNEL.BIN"])).hexdigest()
        for version, known in ES_KERNEL.items():
            if known == sha:
                return version
        raise ValueError(f"unrecognised Spanish KERNEL.BIN {sha}")
    return next((v for v, name in BOOT.items() if boot == name), None)


def read_directory(f):
    pvd = read_sector(f, 16)
    if pvd[:7] != b"\x01CD001\x01":
        raise ValueError("expected a MODE2/2352 PSX BIN with an ISO9660 filesystem")
    listing = []
    walk(
        f,
        struct.unpack_from("<I", pvd, 158)[0],
        struct.unpack_from("<I", pvd, 166)[0],
        "",
        None,
        listing,
    )
    entries = {e["path"].upper(): (e["lba"], e["size"]) for e in listing}
    if len(entries) != len(listing) or "SYSTEM.CNF" not in entries:
        raise ValueError("missing SYSTEM.CNF or duplicate ISO path")
    boot = read_extent(f, *entries["SYSTEM.CNF"])
    match = re.search(rb"(?im)^\s*BOOT\s*=\s*cdrom:[\\/]*([^;\s]+)", boot)
    if not match:
        raise ValueError("no PSX BOOT entry")
    name = match[1].decode("ascii").replace("\\", "/").upper()
    if name not in entries:
        raise ValueError(f"missing boot executable {name}")
    return name, entries


def scan():
    paths = {}
    disc_root = ROOT / "disc"
    candidates = []
    if disc_root.is_dir():
        for dirpath, _, filenames in os.walk(disc_root, followlinks=True):
            for name in filenames:
                candidates.append(Path(dirpath) / name)
    for path in sorted(candidates):
        if (
            path.suffix.lower() != ".bin"
            or "extracted" in path.parts
            or not path.is_file()
            or path.stat().st_size < 2352 * 17
        ):
            continue
        try:
            with path.open("rb") as f:
                boot, entries = read_directory(f)
                if disc_number(f, entries) not in (None, 1):
                    continue
                version = identify(f, boot, entries)
            if version:
                paths.setdefault(version, []).append(path)
        except (ValueError, OSError, struct.error):
            continue
    return paths


def pick(version):
    if os.getenv("DISC_BIN"):
        return Path(os.environ["DISC_BIN"]).expanduser()
    paths = scan().get(version, [])
    if len(paths) != 1:
        raise ValueError(
            f"{version}: found {len(paths)} images for {BOOT[version]} under disc/. Set DISC_BIN to the raw Disc 1 .bin path."
        )
    return paths[0]


def effect_units():
    """Names of the shared translation units to look for in each MAGIC overlay."""
    result = {}
    for line in (ROOT / "configs/retail/effects.txt").read_text().splitlines():
        fields = line.partition("#")[0].split()
        if not fields:
            continue
        name, *units = fields
        module = "magic_" + name
        if (
            module in result
            or not units
            or len(set(units)) != len(units)
            or not all(re.fullmatch(r"[a-z0-9_]+", field) for field in fields)
        ):
            raise ValueError(f"invalid effect entry: {line}")
        result[module] = units
    return result


def layout(version):
    # Conventional addresses are provisional until checked for each region.
    modules = {
        m["name"]: (m["path"], m["vram"])
        for m in read_manifest(ROOT / "configs/PREVIEWS/overlays.txt")
    }
    modules["world"] = ("WORLD/WORLD.BIN", 0x800A0000)
    for module in effect_units():
        name = module.removeprefix("magic_").upper()
        modules[module] = (f"MAGIC/{name}.BIN", 0x801B0000)
    directory = "FIELD" if version == "JP" else "MINI"
    for name in ("CHOCOBO", "CONDOR", "HIGHWAY", "JET", "SNOBO", "SNOBO2", "SUBMAR"):
        modules[name.lower()] = (f"{directory}/{name}.BIN", 0x800A0000)
    return modules


def unpack(raw):
    if raw[:2] == b"\x1f\x8b":
        return zlib.decompress(raw, 31)
    if raw[8:10] == b"\x1f\x8b":
        data = zlib.decompress(raw[8:], 31)
        if len(data) != struct.unpack_from("<I", raw)[0]:
            raise ValueError("wrong decompressed module size")
        return data
    return raw


def header(exe):
    if exe[:8] != b"PS-X EXE" or len(exe) < 0x800:
        raise ValueError("invalid PS-X EXE")
    entry, gp, base, size = struct.unpack_from("<4I", exe, 16)
    if len(exe) < 0x800 + size or not base <= entry < base + size:
        raise ValueError("invalid EXE load range")
    off = 0x800 + entry - base
    # SN startup usually sets gp itself with lui gp / addiu gp,gp.
    for i in range(off, min(off + 512, len(exe) - 7), 4):
        hi, lo = struct.unpack_from("<II", exe, i)
        if hi >> 16 == 0x3C1C and lo >> 16 == 0x279C:
            gp = ((hi & 65535) << 16) + struct.unpack_from("<h", exe, i + 4)[0]
            break
    return base, entry, gp


def write(path, data):
    if path.exists() and path.read_bytes() == data:
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)


def file_header(entries):
    """LBA_* and SIZE_* of every file, for the file tables. Like include/PREVIEWS/disc_files.h."""
    lines = [
        "// Written by tools/scripts/retail.py from the directory of the disc.",
        "#define DISC_FILE_SECTORS(name) LBA_##name, (SIZE_##name + 2047) / 2048 * 2048",
    ]
    for path, (lba, size) in sorted(entries.items(), key=lambda e: e[1]):
        name = re.sub(r"\W", "_", path)
        lines += [f"#define LBA_{name} {lba}", f"#define SIZE_{name} {size}"]
    return "\n".join(lines) + "\n"


def extract(version):
    path = pick(version)
    out = ROOT / "build" / version
    with path.open("rb") as f:
        name, entries = read_directory(f)
        if name != BOOT[version]:
            raise ValueError(f"expected {BOOT[version]}, found {name} in {path}")
        if disc_number(f, entries) not in (None, 1):
            raise ValueError(f"expected Disc 1, found a later disc in {path}")
        actual = identify(f, name, entries)
        if actual != version:
            raise ValueError(f"expected {version}, found {actual} in {path}")
        exe = read_extent(f, *entries[name])
        base, entry, gp = header(exe)
        sha = hashlib.sha1(exe).hexdigest()
        if version == "USA" and sha != USA_SHA1:
            raise ValueError(f"unrecognised USA EXE {sha}")
        modules = {"main": (base - 0x800, exe)}
        for key, (source, vram) in layout(version).items():
            if source in entries:
                modules[key] = (vram, unpack(read_extent(f, *entries[source])))
    if len(modules) == 1:
        raise ValueError("no known FFVII modules found")
    manifest = {
        "version": version,
        "boot": name,
        "sha1": sha,
        "entry": entry,
        "gp": gp,
        "modules": {},
    }
    for key, (origin, data) in modules.items():
        dest = (
            Path("assets") / version / "main.exe"
            if key == "main"
            else Path("original") / version / "overlays" / (key + ".bin")
        )
        write(ROOT / dest, data)
        manifest["modules"][key] = {
            "path": str(dest),
            "origin": origin,
            "sha1": hashlib.sha1(data).hexdigest(),
            "size": len(data),
        }
    write(ROOT / "assets" / version / "retail_files.h", file_header(entries).encode())
    write(out / "disc.json", json.dumps(manifest, indent=2).encode() + b"\n")
    print(
        f"{version}: {name} {sha}, {len(modules) - 1} modules, entry {entry:#x}, gp {gp:#x}"
    )
    return manifest


def split(version, manifest):
    for key, info in manifest["modules"].items():
        target = ROOT / "asm" / version / (key + ".dis")
        target.parent.mkdir(parents=True, exist_ok=True)
        args = [
            cross() + "objdump",
            "-D",
            "-EL",
            "-b",
            "binary",
            "-m",
            "mips:3000",
            f"--adjust-vma={info['origin']}",
        ]
        if key == "main":
            args.append(f"--start-address={info['origin'] + 0x800}")
        with target.open("wb") as out:
            subprocess.run([*args, info["path"]], stdout=out, check=True)
    print(f"Raw disassembly in asm/{version}/ (includes data)")


def update_report():
    # Keep reports from other checkouts if only a subset of discs is present.
    page = ROOT / "docs/regions.html"
    start = '<script type="application/json" id="results">'
    before, tail = page.read_text().split(start)
    current, after = tail.split("</script>", 1)
    results = json.loads(current)
    profiles = {}
    for version, boot in BOOT.items():
        folder = ROOT / "build" / version
        checked = folder / "matched.json"
        config = address_map(version)
        if not checked.exists() or not config.exists():
            continue
        report = json.loads(checked.read_text())
        plan = json.loads(config.read_text())
        disc = json.loads((folder / "disc.json").read_text())
        if (
            report["version"] != version
            or disc["version"] != version
            or report["boot"] != boot
            or report["exe"] != disc["sha1"]
            or plan["exe"] != report["exe"]
        ):
            raise ValueError(f"{version}: unexpected report identity")
        if report["map_sha256"] != hashlib.sha256(config.read_bytes()).hexdigest():
            raise ValueError(f"{version}: re-run verify after editing the address map")
        for name, sha in plan["modules"].items():
            if disc["modules"][name]["sha1"] != sha:
                raise ValueError(f"{version}: stale report for {name}")
        report["sizes"] = {n: info["size"] for n, info in disc["modules"].items()}
        results[version] = report
        profiles[version] = disc, plan, report
    if profiles.keys() == BOOT.keys():
        from effect_progress import effect_progress

        for name, values in (
            ("effect-stats", effect_progress(profiles, ROOT)),
            ("poses", compare_poses(profiles)),
        ):
            marker = f'<script type="application/json" id="{name}">'
            head, rest = before.split(marker)
            data = json.dumps(values, separators=(",", ":"))
            before = head + marker + data + "</script>" + rest.split("</script>", 1)[1]
    payload = json.dumps(results, separators=(",", ":")).replace("<", "\\u003c")
    write(page, (before + start + payload + "</script>" + after).encode())
    print("Updated docs/regions.html for", ", ".join(results))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "action",
        choices=("status", "report", "extract", "split", "discover", "check", "verify"),
    )
    parser.add_argument("version", choices=BOOT, nargs="?")
    args = parser.parse_args()
    if args.action == "report":
        return update_report()
    if args.action == "status":
        images = scan()
        for v, name in BOOT.items():
            print(
                v,
                name,
                ", ".join(str(f.relative_to(ROOT)) for f in images.get(v, []))
                or "missing",
            )
        return
    v = args.version
    if not v:
        parser.error("version required")
    if args.action in ("extract", "split"):
        info = extract(v)
        if args.action == "split":
            split(v, info)
    else:
        from retail_match import run

        run(v, json.loads((ROOT / "build" / v / "disc.json").read_text()), args.action)


if __name__ == "__main__":
    os.chdir(ROOT)
    try:
        main()
    except (
        RuntimeError,
        OSError,
        ValueError,
        zlib.error,
        struct.error,
        subprocess.CalledProcessError,
    ) as exc:
        sys.exit(f"retail: {exc}")
