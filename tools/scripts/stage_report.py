"""Trace the single changed bit in Japanese STAGE32 into both affected TIM indices."""

import base64
import json
import struct
from pathlib import Path

from disc_compare import images
from extract_iso import read_extent
from ff7_lzss import lzs_bytes
from retail import ROOT, read_directory


def stage(path):
    with path.open("rb") as f:
        _, files = read_directory(f)
        return read_extent(f, *files["STAGE1/STAGE32.LZS"])


def differences(a, b):
    if len(a) != len(b):
        raise ValueError("stage length changed")
    return [(i, left, right) for i, (left, right) in enumerate(zip(a, b)) if left != right]


def compare(first, second, third):
    if first != second or differences(first, third) != [(0x280C6, 254, 255)]:
        raise ValueError("unexpected Japanese STAGE32 difference")
    targets = (0x2C94F, 0x2C9E0)
    sources = []

    def trace(output, token, source, length):
        for target in targets:
            if output <= target < output + length:
                sources.append((token + 4, None if source is None else source + target - output))

    a = lzs_bytes(first, trace)
    b = lzs_bytes(third)
    if sources != [(0x280C6, None), (0x2815D, targets[0])]:
        raise ValueError("unexpected LZSS token chain")
    if differences(a, b) != [(offset, 254, 255) for offset in targets]:
        raise ValueError("unexpected unpacked STAGE32 difference")

    tim = 0x6A08
    if struct.unpack_from("<IIIHHHH", a, tim) != (16, 9, 4108, 320, 504, 256, 8):
        raise ValueError("expected an 8-bit TIM with eight CLUTs")
    image = tim + 8 + 4108
    if struct.unpack_from("<IHHHH", a, image) != (196620, 384, 0, 384, 256):
        raise ValueError("unexpected TIM image block")
    points = [divmod(offset - image - 12, 768) for offset in targets]
    palettes = [struct.unpack_from("<256H", a, tim + 20 + i * 512) for i in range(8)]
    return dict(points=points, palettes=palettes,
                pixels=base64.b64encode(a[image + 12:image + 196620]).decode("ascii"))


def main():
    paths = images(ROOT / "disc")
    data = compare(*(stage(paths["JP", n]) for n in (1, 2, 3)))
    page = Path(__file__).with_suffix(".html").read_text()
    dest = ROOT / "docs/local/stage32.html"
    dest.parent.mkdir(exist_ok=True, parents=True)
    dest.write_text(page.replace("/*DATA*/", json.dumps(data)))
    print(f"{dest} · verified both changed pixels and the LZSS copy")


if __name__ == "__main__":
    main()
