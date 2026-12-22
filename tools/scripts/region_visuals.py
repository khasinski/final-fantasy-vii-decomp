"""Reproduce the Disc 1 field comparisons in docs/regions.html from local BINs."""

import hashlib
from pathlib import Path
from tempfile import TemporaryDirectory

from demo_atlas import dialogs, field, lzs
from demo_visuals import DEST, png, raster, tiles
from retail import pick, read_directory, read_extent, write

REGIONS = ("USA", "JP", "JP_INT", "PAL", "PAL_FR", "PAL_DE", "PAL_ES", "PAL_ES_REV1")
JP_MAPS = ("NCOREL", "STARTMAP", "JUNONE6", "JAIL4")
MAPS = ("TUNNEL_6", "COSIN1", "COSIN2", "COSIN3", "COSMIN3", "FRCYO")


def collect(base, version):
    root = base / version
    sums = {}
    with pick(version).open("rb") as f:
        _, entries = read_directory(f)
        for path, extent in entries.items():
            name = Path(path)
            if name.parent != Path("FIELD") or name.suffix not in (".DAT", ".MIM", ".BSX"):
                continue
            data = read_extent(f, *extent)
            sums[path] = hashlib.sha1(data).digest()
            if name.stem in MAPS + JP_MAPS or name.stem == "FRCYO2":
                write(root / path, data)
    return sums


def compare(base, catalog):
    usa = catalog["USA"]
    for version, files in catalog.items():
        common = set(usa) & set(files)
        identical = {p for p in common if files[p] == usa[p]}
        print(version, "extra", sorted(set(files) - set(usa)), "missing", sorted(set(usa) - set(files)))
        for ext in (".MIM", ".BSX", ".DAT"):
            paths = {p for p in common if p.endswith(ext)}
            print(ext, len(paths & identical), "identical to USA out of", len(paths))
        print("Changed MIM:", sorted(p for p in common - identical if p.endswith(".MIM")))
        debug = {p for p in common if p.startswith(("FIELD/BLACKBG", "FIELD/STARTMAP")) and p.endswith(".DAT")}
        print("Debug DAT", len(debug), "identical", len(identical & debug))
        if "FIELD/FRCYO2.DAT" in files:
            first, second = [field(base / version, n)[0] for n in ("FRCYO", "FRCYO2")]
            a, b = dialogs(first), dialogs(second)
            assert len(a) == len(b)
            print("FRCYO vs FRCYO2:", sum(i != j for i, j in zip(a, b)), "of", len(a), "dialog entries differ")
            for ext in ("MIM", "BSX"):
                assert files[f"FIELD/FRCYO.{ext}"] == files[f"FIELD/FRCYO2.{ext}"]
    first, second = [(base / v / "FIELD/TUNNEL_6.MIM") for v in ("USA", "PAL")]
    a, b = first.read_bytes(), second.read_bytes()
    assert a[:0x10000] == b[:0x10000] and a[0x13000:] == b[0x13000:]
    assert a[0x10000:0x13000] == bytes(6 * 2048) and any(b[0x10000:0x13000])
    print("Tunnel bytes after LZS:", len(lzs(first)), len(lzs(second)))


def render(base, name):
    variants = [(v, name) for v in REGIONS if (base / v / "FIELD" / (name + ".DAT")).exists()]
    if name == "FRCYO":
        variants.extend((v, "FRCYO2") for v in REGIONS if v.startswith("PAL"))
    layers = [tiles(base / v, n) for v, n in variants]
    x, y = zip(*[(t[0], t[1]) for layer in layers for t in layer if not (t[7] & 63)])
    w, h = max(x) - min(x) + 16, max(y) - min(y) + 16
    bounds = (min(x), min(y), w, h)
    images = {(v, n): raster(base / v, n, rows, bounds) for (v, n), rows in zip(variants, layers)}
    original = "JP" if name in JP_MAPS else "USA"
    a, b = images[original, name], images["PAL", name]
    # Share a single illustration only for editions with exactly the same raster.
    assert all(data == b for (v, _), data in images.items() if v.startswith("PAL"))
    if name in JP_MAPS:
        assert images["USA", name] == images["JP_INT", name] == b
    else:
        assert images["JP", name] == images["JP_INT", name] == (b if name == "TUNNEL_6" else a)
    if name == "FRCYO":
        assert a == b
    different = sum(a[i:i + 3] != b[i:i + 3] for i in range(0, len(a), 3))
    print(name, w, h, "changed pixels", different)
    for version, data in ((original, a), ("PAL", b)):
        if name == "FRCYO" and version == "USA":
            continue
        write(DEST / f"region-{name}-{version}.png", png(w, h, data))


if __name__ == "__main__":
    with TemporaryDirectory() as folder:
        root = Path(folder)
        compare(root, {v: collect(root, v) for v in REGIONS})
        for scene in JP_MAPS + MAPS:
            render(root, scene)
