"""Decode the US PSX field backgrounds and movie stills for the local edition of the archive."""

import argparse
import json
import struct
import subprocess
import tempfile
import zlib
from pathlib import Path

from demo_atlas import FIELDS, ROOT, P, R, S, field, listing, lzs, u16, walkmesh

DEST = ROOT / "docs/local"


def vram(path):
    data = lzs(path)
    mem = bytearray(1024 * 512 * 2)
    pos = 0
    while pos + 12 <= len(data):
        size, x, y, w, h = struct.unpack_from("<I4H", data, pos)
        assert size == 12 + w * h * 2 and x + w <= 1024 and y + h <= 512
        for row in range(h):
            p = 2 * ((y + row) * 1024 + x)
            q = pos + 12 + row * w * 2
            # A short row (USA Disc 1, TUNNEL_6) must not shift later VRAM
            # addresses, including the palette. Leave missing bytes at zero.
            pixels = data[q : q + w * 2]
            mem[p : p + len(pixels)] = pixels
        pos += size
    return mem


def tiles(root, n):
    early = root == S
    m = lzs(root / f"NARITA/{n}.MAP") if early else field(root, n)[2]
    a, t, f = struct.unpack_from("<3I", m)
    i = 12 if early else 16
    batch = []
    bg = []
    fg = []
    while u16(m, i) != 32767:
        y, first, count = struct.unpack_from("<hHH", m, i)
        if y == 32766:
            page = u16(m, t)
            t += 2
            bg.extend((*item, page, 4095, 0, 0) for item in batch)
            batch = []
        else:
            assert first == len(bg) + len(batch)
            for _ in range(count):
                batch.append(struct.unpack_from("<hhBBH", m, a))
                a += 8
        i += 6
    assert not batch
    i += 2
    while u16(m, i) != 32767:
        for _ in range(u16(m, i + 4)):
            fg.append(struct.unpack_from("<hhBBHHHBB", m, f))
            f += 14
        i += 6
    # PSX addPrim prepends to each bucket, including ties in layer 2.
    fg.reverse()
    return list(reversed(bg)) + sorted(fg, key=lambda d: -d[6])


def raster(root, n, rows, bounds):
    mem = vram(root / ("NARITA" if root == S else "FIELD") / (n + ".MIM"))
    x0, y0, w, h = bounds
    output = bytearray(w * h * 3)
    for x, y, u, v, clut, page, depth, param, state in rows:
        if param & (31 if root == S else 63):
            continue
        fmt = (page >> 7) & 3
        assert fmt in (0, 1)
        pal = 2 * ((clut >> 6) * 1024 + (clut & 63) * 16)
        source = (page & 15) * 128 + ((page & 16) * 16 + v) * 2048
        for dy in range(16):
            dest = 3 * ((y - y0 + dy) * w + x - x0)
            for dx in range(16):
                p = u + dx
                idx = (
                    mem[source + p]
                    if fmt
                    else (mem[source + p // 2] >> (4 * (p % 2))) & 15
                )
                color = u16(mem, pal + 2 * idx)
                if color:
                    for k in range(3):
                        level = (color >> (k * 5)) & 31
                        if param & 128 and color & 32768:
                            mode = (page >> 5) & 3
                            assert mode in (1, 3)
                            level = min(
                                31,
                                (output[dest + k] >> 3)
                                + (level if mode == 1 else level >> 2),
                            )
                        output[dest + k] = (level << 3) | (level >> 2)
                dest += 3
            source += 2048
    return output


def png(w, h, data):
    def chunk(tag, raw):
        return (
            struct.pack(">I", len(raw))
            + tag
            + raw
            + struct.pack(">I", zlib.crc32(tag + raw))
        )

    raw = b"".join(b"\0" + data[i : i + w * 3] for i in range(0, len(data), w * 3))
    return (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">2I5B", w, h, 8, 2, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress(raw))
        + chunk(b"IEND", b"")
    )


def backgrounds():
    for n in FIELDS[3:]:
        layers = [tiles(root, n) for root in (S, P, R)]
        # Compute one field-space rectangle across all editions, dropping empty margins.
        coords = [(t[0], t[1]) for layer in layers for t in layer if not (t[7] & 63)]
        x, y = zip(*coords)
        w, h = max(x) - min(x) + 16, max(y) - min(y) + 16
        imgs = [
            raster(root, n, rows, (min(x), min(y), w, h))
            for root, rows in zip((S, P, R), layers)
        ]
        assert imgs[1] == imgs[2]
        occupied = [
            i // 3
            for i in range(0, len(imgs[0]), 3)
            if any(imgs[0][i : i + 3]) or any(imgs[1][i : i + 3])
        ]
        left = min(i % w for i in occupied)
        right = max(i % w for i in occupied) + 1
        top = occupied[0] // w
        bottom = occupied[-1] // w + 1
        first, final = [
            b"".join(
                img[3 * (row * w + left) : 3 * (row * w + right)]
                for row in range(top, bottom)
            )
            for img in imgs[:2]
        ]
        w, h = right - left, bottom - top
        diff = bytearray(len(first))
        count = 0
        for i in range(0, len(first), 3):
            if first[i : i + 3] != final[i : i + 3]:
                count += 1
                diff[i : i + 3] = b"\xff\x79\x3f"
            else:
                diff[i : i + 3] = bytes(10 + c // 3 for c in final[i : i + 3])
        print(n, w, h, count, flush=True)
        yield (
            n,
            {
                "w": w,
                "h": h,
                "count": count,
                "early": png(w, h, first) if count else None,
                "late": png(w, h, final),
                "diff": png(w, h, diff) if count else None,
            },
        )


def read_frames(image, lba, size, wanted):
    # STR headers are followed by 2016-byte fragments. FFVII prefixes
    # each assembled MDEC packet with 40 bytes of camera data.
    image.seek(2352 * lba)
    packets = {}
    for _ in range((size + 2047) // 2048):
        blk = image.read(2352)
        if blk[24:28] != b"\x60\x01\x01\x80":
            continue
        j, count, i, length, w, h = struct.unpack_from("<HHIIHH", blk, 28)
        if i not in wanted:
            continue
        if not j:
            buf = bytearray()
        assert len(buf) == 2016 * j
        buf.extend(blk[56:2072])
        if j == count - 1:
            assert length <= len(buf) and buf[42:44] == b"\x00\x38"
            packets[i] = (w, h, buf[40:length])
            if len(packets) == len(wanted):
                break
    assert set(packets) == set(wanted), (lba, packets.keys(), wanted)
    return packets


def decode(packet):
    w, h, mdec = packet
    with tempfile.TemporaryDirectory() as tmp:
        file = Path(tmp) / "frame.mdec"
        file.write_bytes(mdec)
        return subprocess.run(
            [
                "ffmpeg",
                "-v",
                "error",
                "-xerror",
                "-f",
                "image2",
                "-c:v",
                "mdec",
                "-video_size",
                f"{w}x{h}",
                "-i",
                str(file),
                "-frames:v",
                "1",
                "-c:v",
                "png",
                "-f",
                "image2pipe",
                "-",
            ],
            capture_output=True,
            check=True,
        ).stdout


def films():
    bonus = {}
    for root, key in zip((S, P, R), ("Sampler", "Previews", "Disc 1")):
        files = listing(root)
        (image,) = (ROOT / "disc").glob(f"*{key}*/*.bin")
        group = "MORIYA/" if root == S else "MOVIE/"
        samples = {
            "OPENINGE.MOV" if root == R else "OPENING.MOV": [
                220,
                400,
                860,
                1020,
                1310,
                1789,
            ],
            "DEMO_END.MOV" if root == S else "NORTHMK.MOV": [115, 180],
            "MD1_ANIM.STR" if root == S else "MKUP.STR": [50],
        }
        if root == P:
            samples["USSAMPLE.STR"] = [100]
            names = {v[0]: Path(n).name for n, v in files.items()}
            for lba, *_, count, _ in list(
                struct.iter_unpack("<II6H", (P / "MINT/MOVIE_ID.BIN").read_bytes())
            )[2:19]:
                bonus[names[lba]] = [count // 2]
        if root != S:
            samples.update(bonus)
        with image.open("rb") as f:
            for name, ids in samples.items():
                lba, size, _ = files[group + name]
                for num, packet in read_frames(f, lba, size, ids).items():
                    yield root.name, name, num, decode(packet)


def projections(n):
    # A schematic oblique view. Save only rounded, projected coordinates.
    meshes = []
    for root in (S, R):
        d = walkmesh(root, n)
        tri = struct.iter_unpack("<hhh2x", d[4 : 4 + 24 * u16(d)])
        meshes.append([(x - 0.54 * y, -0.38 * y - 0.22 * x - z) for x, y, z in tri])
    assert walkmesh(P, n) == walkmesh(R, n)

    def project(mesh):
        # MD1_1 changed both world origin and scale.
        xs, ys = zip(*(mesh if n == "MD1_1" else meshes[0] + meshes[1]))
        scale = min(460 / (max(xs) - min(xs)), 450 / (max(ys) - min(ys)))
        points = [
            f"{round(250 + (x - (max(xs) + min(xs)) / 2) * scale)} {round(250 + (y - (max(ys) + min(ys)) / 2) * scale)}"
            for x, y in mesh
        ]
        return "".join(
            "M" + "L".join(points[i : i + 3]) + "Z" for i in range(0, len(points), 3)
        )

    first, last = map(project, meshes)
    return [first, last if first != last else None]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--write",
        action="store_true",
        help="refresh the embedded index and projected diagrams",
    )
    args = parser.parse_args()
    if not __debug__:
        parser.error("Run without -O to verify the images.")
    DEST.mkdir(exist_ok=True)
    data = {"maps": {}, "films": {}}
    images = {}

    def save(name, img):
        if img not in images:
            images[img] = name + ".png"
            (DEST / images[img]).write_bytes(img)
        return images[img]

    for n, fields in backgrounds():
        for k in ("early", "late", "diff"):
            if fields[k]:
                fields[k] = save(f"{n}-{k}", fields[k])
        fields["mesh"] = projections(n)
        data["maps"][n] = fields
    for version, name, num, img in films():
        key = f"{name}-{num}"
        record = data["films"].setdefault(key, {})
        record[version] = save(version + "-" + key, img)
        if version == "RETAIL" and "PREVIEWS" in record:
            assert record["RETAIL"] == record["PREVIEWS"]
    assert len(data["films"]) == 36
    page = ROOT / "docs/index.html"
    marker = '<script id="plates" type="application/json">'
    before, rest = page.read_text().split(marker)
    current, after = rest.split("</script>", 1)
    payload = json.dumps(data, separators=(",", ":"))
    if args.write:
        page.write_text(before + marker + payload + "</script>" + after)
    elif current != payload:
        raise SystemExit(
            "Data differs. Inspect the sources and run with --write to refresh."
        )
    print("Verified", len(images), "distinct PNGs")


if __name__ == "__main__":
    main()
