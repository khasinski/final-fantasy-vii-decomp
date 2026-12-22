#!/usr/bin/env python3
"""Extract files from a raw MODE2/2352 PSX disc track (ISO9660)."""

import os
import struct
import sys

SECTOR = 2352
HDR = 24  # sync(12) + header(4) + subheader(8) for Mode 2 Form 1


def read_sector(f, lba):
    f.seek(lba * SECTOR + HDR)
    sector = f.read(2048)
    if len(sector) != 2048:
        raise ValueError(f"short sector at LBA {lba}")
    return sector


def read_extent(f, lba, size):
    out = bytearray()
    n = (size + 2047) // 2048
    for i in range(n):
        out += read_sector(f, lba + i)
    return bytes(out[:size])


def walk(f, lba, size, path, out_dir, listing, ancestors=()):
    if lba in ancestors or len(ancestors) >= 16 or size > 16 * 1024 * 1024:
        raise ValueError("invalid ISO directory tree")
    data = read_extent(f, lba, size)
    off = 0
    while off < len(data):
        ln = data[off]
        if ln == 0:
            off = (off // 2048 + 1) * 2048
            continue
        rec = data[off : off + ln]
        if len(rec) < 34 or 33 + rec[32] > len(rec):
            raise ValueError("invalid ISO record")
        elba = struct.unpack_from("<I", rec, 2)[0]
        esize = struct.unpack_from("<I", rec, 10)[0]
        flags = rec[25]
        nlen = rec[32]
        name = rec[33 : 33 + nlen]
        off += ln
        if name in (b"\x00", b"\x01"):
            continue
        name = name.decode("ascii").split(";")[0]
        if name in ("", ".", "..") or "/" in name or "\\" in name:
            raise ValueError("invalid ISO name")
        p = os.path.join(path, name)
        if flags & 2:
            if out_dir is not None:
                os.makedirs(os.path.join(out_dir, p), exist_ok=True)
            walk(f, elba, esize, p, out_dir, listing, ancestors + (lba,))
        else:
            if out_dir is not None:
                with open(os.path.join(out_dir, p), "wb") as o:
                    o.write(read_extent(f, elba, esize))
            listing.append({"path": p, "lba": elba, "size": esize})


def main():
    img, out_dir = sys.argv[1], sys.argv[2]
    os.makedirs(out_dir, exist_ok=True)
    with open(img, "rb") as f:
        pvd = read_sector(f, 16)
        assert pvd[1:6] == b"CD001", "no ISO9660 PVD"
        root = pvd[156 : 156 + 34]
        lba = struct.unpack_from("<I", root, 2)[0]
        size = struct.unpack_from("<I", root, 10)[0]
        listing = []
        walk(f, lba, size, "", out_dir, listing)
    for e in listing:
        print(f"{e['lba']:8d} {e['size']:10d} {e['path']}")


if __name__ == "__main__":
    main()
