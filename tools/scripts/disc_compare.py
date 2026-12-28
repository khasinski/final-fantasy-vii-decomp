"""Compare the later retail PS1 discs with Disc 1, including the unpacked overlays."""

import argparse
import hashlib
import json

from extract_iso import read_extent
from retail import BOOT, ROOT, identify, layout, read_directory, unpack


def release(f, boot, files):
    if "/" in boot:  # demo launcher
        return None
    for path in ("MINT/DISKNUM.CNF", "MINT/DISKINFO.CNF"):
        if path in files:
            marker = read_extent(f, *files[path])[:8]
            break
    else:
        return None
    if marker not in (b"DISK0001", b"DISK0002", b"DISK0003"):
        raise ValueError(f"unknown disc marker {marker!r}")
    number = int(marker[-1:])
    for version, first in BOOT.items():
        # PAL changes the hundreds digit. Some pressings keep the first boot name.
        prefix, serial = first.split("_")
        step = 10000 if prefix == "SCES" else 1
        code = str(int(serial.replace(".", "")) + (number - 1) * step).zfill(5)
        if boot in (first, f"{prefix}_{code[:3]}.{code[3:]}"):
            return identify(f, first, files), number
    raise ValueError(f"unknown retail executable {boot}")


def images(root):
    discs = {}
    for path in sorted(root.rglob("*")):
        if path.suffix.lower() != ".bin" or "extracted" in path.parts or path.stat().st_size < 2352 * 17:
            continue
        with path.open("rb") as f:
            if f.read(12) != b"\0" + b"\xff" * 10 + b"\0":
                continue
            boot, files = read_directory(f)
            key = release(f, boot, files)
            if key:
                if key in discs:
                    raise ValueError(f"duplicate {key}: {path} and {discs[key]}")
                discs[key] = path
            elif boot == "SLPS_010.60":
                if ("GUIDE", 4) in discs:
                    raise ValueError("duplicate Perfect Guide")
                discs["GUIDE", 4] = path
    return discs


def snapshot(path, version):
    """The ISO reader returns Form 1 bytes. Only inventory MOVIE, which also uses XA Form 2."""
    with path.open("rb") as f:
        boot, entries = read_directory(f)
        entries["@boot"] = entries.pop(boot)
        data = {}
        modules = {}
        names = {source: name for name, (source, _) in layout(version).items()}
        names["@boot"] = "main"
        for name, (lba, size) in sorted(entries.items(), key=lambda item: item[1]):
            if name.startswith("MOVIE/"):
                continue
            raw = read_extent(f, lba, size)
            data[name] = hashlib.sha256(raw).hexdigest()
            if name in names:
                modules[names[name]] = hashlib.sha256(unpack(raw)).hexdigest()
    expected = 312 if version == "JP" else 318
    if len(modules) != expected:
        raise ValueError(f"{path}: found {len(modules)} of {expected} expected modules")
    return dict(boot=boot, entries=entries, files=data, modules=modules)


def compare(first, other):
    a, b = first["files"], other["files"]
    old, new = first["modules"], other["modules"]
    changed = sorted(k for k in a.keys() & b.keys() if a[k] != b[k])
    movies = [set(d["entries"]) - set(d["files"]) for d in (first, other)]
    return dict(
        boot=other["boot"],
        modules=len(old),
        different_modules=sorted(k for k in old.keys() | new.keys() if old.get(k) != new.get(k)),
        identical=len(a.keys() & b.keys()) - len(changed),
        changed=changed,
        removed=sorted(a.keys() - b.keys()),
        added={k: other["entries"][k] for k in sorted(b.keys() - a.keys())},
        movie_count=len(movies[1]),
        movie_added=sorted(movies[1] - movies[0]),
        movie_removed=sorted(movies[0] - movies[1]),
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("versions", nargs="*", help="e.g. JP_INT PAL")
    args = parser.parse_args()
    paths = images(ROOT / "disc")
    report = {}
    for version in args.versions or BOOT:
        later = [n for n in (2, 3) if (version, n) in paths]
        if not later:
            if args.versions:
                parser.error(f"{version}: need Disc 2 or 3")
            continue
        if (version, 1) not in paths:
            parser.error(f"{version}: missing Disc 1")
        base = snapshot(paths[version, 1], version)
        row = report[version] = dict(boot=base["boot"], main_sha256=base["modules"]["main"])
        for n in later:
            diff = row[n] = compare(base, snapshot(paths[version, n], version))
            same = diff["modules"] - len(diff["different_modules"])
            print(f"{version} Disc {n}: {same}/{diff['modules']} unchanged modules, "
                  f"{diff['identical']} unchanged files outside MOVIE, "
                  f"{len(diff['added'])} added, {len(diff['removed'])} removed, changed {diff['changed']}")
    if not report:
        parser.error("no later retail discs found")
    dest = ROOT / "build/disc-comparison.json"
    dest.parent.mkdir(exist_ok=True)
    dest.write_text(json.dumps(report, indent=2) + "\n")
    print(dest)


if __name__ == "__main__":
    main()
