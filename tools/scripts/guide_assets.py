"""Decode the two archive layouts of the Perfect Guide. All assets stay local."""

import struct


def expand(data, out):
    """LZSS tokens with a fresh flag byte and a shared 4 KiB history."""
    pos = 0
    while pos < len(data):
        flags = data[pos]
        pos += 1
        for bit in range(8):
            if pos == len(data):
                break
            if flags & (1 << bit):
                out.append(data[pos])
                pos += 1
            else:
                if pos + 2 > len(data):
                    raise ValueError("truncated Guide back-reference")
                lo, hi = data[pos:pos + 2]
                pos += 2
                slot = lo | ((hi & 0xF0) << 4)
                distance = 1 + ((len(out) - 19 - slot) & 4095)
                for _ in range((hi & 15) + 3):
                    out.append(out[-distance] if distance <= len(out) else 0)


def chunks(data, start=0):
    """Read one countdown from a sector-aligned stream. Return its content and next sector."""
    count = struct.unpack_from("<I", data, start)[0]
    if not count or start + count * 1024 > len(data):
        raise ValueError("invalid Guide stream extent")
    out = bytearray()
    expected = 0
    for remaining in range(count, 0, -1):
        left, end, size = struct.unpack_from("<IHH", data, start)
        if left != remaining or not 8 <= end <= 1024:
            raise ValueError(f"invalid Guide chunk at {start:#x}")
        expected += size
        expand(data[start + 8:start + end], out)
        start += 1024
    # The final halfwords account for the whole stream, not individual chunks.
    if len(out) != expected:
        raise ValueError("wrong Guide stream length")
    return bytes(out), (start + 2047) & ~2047


def members(data, start=0):
    """Read a contiguous directory of byte offset and packed size pairs."""
    table = struct.unpack_from("<I", data, start)[0]
    if not table or table % 8 or start + table > len(data):
        raise ValueError("invalid Guide directory")
    cursor = table
    for pos in range(start, start + table, 8):
        offset, size = struct.unpack_from("<II", data, pos)
        if offset != cursor or start + offset + size > len(data):
            raise ValueError(f"invalid Guide member at {pos:#x}")
        cursor += size
        yield data[start + offset:start + cursor]


def monster_tables(mlist):
    records, start = chunks(mlist)
    if len(records) != 296 * 724 or start != 0xA800:
        raise ValueError("unexpected monster record layout")
    areas, start = chunks(mlist, 0xB000)
    if len(areas) != 75 * 32:
        raise ValueError("unexpected area directory")
    orders = {}
    for key in ("AP", "EXP", "Gil", "HP", "Level", "MP"):
        indices, start = chunks(mlist, start)
        ids = struct.unpack("<296I", indices)
        if max(ids) >= 296:
            raise ValueError("invalid monster index")
        orders[key] = ids
    return records, areas, orders


def monster_image(exe, archive, index):
    """The reader at 0x8002A81C selects a group of ten, then a group-relative byte offset."""
    if not 0 <= index < 296:
        raise ValueError("invalid monster index")
    origin = struct.unpack_from("<I", exe, 0x18)[0] - 0x800
    group, length = struct.unpack_from("<II", exe, 0x8009F6FC - origin + 8 * (index // 10))
    offset, packed = struct.unpack_from("<II", exe, 0x8009E19C - origin + 8 * index)
    start = group + offset
    if offset + packed > length or group + length > len(archive):
        raise ValueError("monster image outside its group")
    tim, _ = chunks(archive, start)
    if len(tim) != 123424 or struct.unpack_from("<III", tim) != (16, 9, 524):
        raise ValueError(f"unknown monster texture {index}")
    return start, tim
