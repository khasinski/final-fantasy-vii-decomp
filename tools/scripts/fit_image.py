#!/usr/bin/env python3
"""fit_image.py <image> <original> [<padding>]: make an overlay image the file that is on the disc.

The packer dropped zero bytes at the end of a file, even the nop after a final `jr $ra`.

The assembler of the time did not clear the bytes it skipped to align the next string. Where they are
not zero, <padding> lists them, one `offset: bytes` per line. They are nobody's data.
"""
import sys
from pathlib import Path

image, original = map(Path, sys.argv[1:3])
data, size = bytearray(image.read_bytes()), original.stat().st_size
if any(data[size:]):
    sys.exit(f"{image}: {len(data) - size} bytes too long")
data = data[:size].ljust(size, b"\0")

padding = Path(sys.argv[3]) if len(sys.argv) > 3 else None
if padding and padding.exists():
    for line in padding.read_text().splitlines():
        line = line.split("#")[0].strip()
        if line:
            offset, values = line.split(":")
            offset, values = int(offset, 16), bytes.fromhex(values)
            if any(data[offset:offset + len(values)]):
                sys.exit(f"{padding}: 0x{offset:X} is not padding")
            data[offset:offset + len(values)] = values
image.write_bytes(data)
