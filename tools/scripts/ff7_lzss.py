"""Decode FFVII LZSS tokens. An optional trace receives output, input, copy source and length."""


def expand(data, out, trace=None):
    """LZSS tokens with a fresh flag byte and a shared 4 KiB history."""
    pos = 0
    while pos < len(data):
        flags = data[pos]
        pos += 1
        for bit in range(8):
            if pos == len(data):
                break
            if flags & (1 << bit):
                if trace is not None:
                    trace(len(out), pos, None, 1)
                out.append(data[pos])
                pos += 1
            else:
                if pos + 2 > len(data):
                    raise ValueError("truncated LZSS back-reference")
                lo, hi = data[pos:pos + 2]
                pos += 2
                slot = lo | ((hi & 0xF0) << 4)
                distance = 1 + ((len(out) - 19 - slot) & 4095)
                length = (hi & 15) + 3
                if trace is not None:
                    trace(len(out), pos - 2, len(out) - distance, length)
                for _ in range(length):
                    out.append(out[-distance] if distance <= len(out) else 0)


def lzs_bytes(data, trace=None):
    """Ordinary LZS files prefix the compressed length, unlike Guide chunks."""
    if len(data) < 4 or len(data) != 4 + int.from_bytes(data[:4], "little"):
        raise ValueError("wrong LZS payload length")
    out = bytearray()
    expand(data[4:], out, trace)
    return bytes(out)
