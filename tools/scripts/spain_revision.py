"""Compare Spanish Disc 1 files and expand KERNEL text using Previews' F9 rules."""

import struct
from pathlib import Path
from tempfile import TemporaryDirectory

from demo_atlas import kernel, u16
from retail import identify, pick, read_directory, read_extent


def descriptions(data):
    # SysDecompKernStringWithF9 in src/PREVIEWS/main/kernel.c reads references
    # from the original packed buffer, including bytes preceding this entry.
    result = []
    for pos in struct.unpack_from(f"<{u16(data) // 2}H", data):
        out = bytearray()
        while len(out) < 256:
            value = data[pos]
            pos += 1
            if value == 0xF9:
                ref = data[pos]
                start = pos - 2 - (ref & 63)
                length = 4 + 2 * (ref >> 6)
                if start < 0 or start + length > len(data):
                    raise ValueError("Invalid F9 reference")
                out.extend(data[start:start + length])
                pos += 1
            else:
                out.append(value)
            if out[-1] == 255:
                break
        if out[-1] != 255:
            raise ValueError("Unterminated KERNEL text")
        result.append(bytes(out).split(b"\xff", 1)[0])
    return result


def compare():
    with pick("PAL_ES").open("rb") as a, pick("PAL_ES_REV1").open("rb") as b:
        name, left = read_directory(a)
        name2, right = read_directory(b)
        assert identify(a, name, left) == "PAL_ES"
        assert identify(b, name2, right) == "PAL_ES_REV1"
        assert left.keys() == right.keys()
        changed = [p for p in left if read_extent(a, *left[p]) != read_extent(b, *right[p])]
        print(len(left), "files, differences:", changed)
        assert changed == ["INIT/KERNEL.BIN"]
        with TemporaryDirectory() as d:
            blocks = []
            for stream, entries in ((a, left), (b, right)):
                path = Path(d) / "KERNEL.BIN"
                path.write_bytes(read_extent(stream, *entries[changed[0]]))
                blocks.append(kernel(path))
    assert len(blocks[0]) == len(blocks[1]) == 27
    for i, (x, y) in enumerate(zip(*blocks), 1):
        if x == y:
            continue
        assert 12 <= i <= 15
        old, new = descriptions(x), descriptions(y)
        assert len(old) == len(new)
        ids = [j for j in range(len(old)) if old[j] != new[j]]
        print(i, "bytes", len(x), len(y), "different descriptions", len(ids), "/", len(old), ids)
        if i == 12:
            for j in (16, 17):
                print(j, *("".join(chr(c + 32) for c in txt[j]) for txt in (old, new)), sep=" | ")


if __name__ == "__main__":
    compare()
