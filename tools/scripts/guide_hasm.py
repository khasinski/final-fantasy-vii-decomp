"""The handwritten Sony procedures of the Perfect Guide: exact ranges with evidence, apart from the matching C.

`hasm` in configs/GUIDE/main.json has one entry for each procedure. It holds no code of Sony. Two things are read from the
disc and must agree with the entry: who the procedure is and which of its instructions a compiler does not write.
docs/hasm.md explains both.
"""

import re
from collections import Counter

from hasm import COP2, count_signs
from retail import ROOT

VECTORS = {0xA0: "A0", 0xB0: "B0", 0xC0: "C0"}
LUI, ADDIU, ORI = 15, 9, 13
RETURN = 0x03E00008
JR_T2 = 0x01400008


def words_at(image, base, start, end):
    data = image[start - base : end - base]
    return [int.from_bytes(data[i : i + 4], "little") for i in range(0, len(data), 4)]


def is_gte(word):
    return word >> 26 in (COP2, 50, 58)


def bios_call(words):
    """The function of the BIOS that a stub calls, like A0:3f."""
    if len(words) >= 3 and words[0] >> 16 == 0x240A and words[1] == JR_T2 and words[2] >> 16 == 0x2409:
        vector = VECTORS.get(words[0] & 0xFFFF)
        return vector and f"{vector}:{words[2] & 0xFFFF:02x}"
    return None


def signs(words, start):
    """Sign of hasm.py -> how often, and what else the compiler has only with inline assembly.

    gte: number of GTE instructions, syscall: number of system calls, bios: the function that a stub calls
    """
    found = Counter({key: int(n) for key, n in count_signs(words, {}, start & 0xFFFFFFF).items()})
    found["gte"] = sum(map(is_gte, words))
    found["syscall"] = sum(word & 0xFC00003F == 12 for word in words)
    result = {key: n for key, n in found.items() if n}
    if call := bios_call(words):
        result["bios"] = call
    return result


def without_addresses(words):
    """The instructions without the targets of calls and the two halves of addresses, which differ in every program."""
    upper = set()  # registers that hold the upper half of an address
    result = []
    for word in words:
        op, rs, rt = word >> 26, word >> 21 & 31, word >> 16 & 31
        if op in (2, 3):
            word = op << 26
        elif op == LUI:
            upper.add(rt)
            word &= 0xFFFF0000
        elif rs in upper and (op in (ADDIU, ORI) or op >= 32):
            word &= 0xFFFF0000
        result.append(word)
    return result


def demo_procedure(version, name, size):
    """The words of a named procedure in the executable of a demo. None if the demo is not here."""
    path = ROOT / "assets" / version / "main.exe"
    if not path.exists():
        return None
    listed = (ROOT / "configs" / version / "sym.main.txt").read_text()
    match = re.search(rf"^{name} = (0x\w+);", listed, re.M)
    if not match:
        raise ValueError(f"{version} has no procedure {name}")
    data = path.read_bytes()
    base = int.from_bytes(data[0x18:0x1C], "little")
    start = int(match[1], 16)
    return words_at(data[0x800:], base, start, start + size)


def check_identity(name, entry, words, start, end, image, base, symbols, starts):
    """Return False if the demo that has the same procedure is not here."""
    kind, _, value = entry["identity"].partition(" ")
    if kind == "demo":
        version, _, other = value.partition(":")
        expected = demo_procedure(version, other or name, end - start)
        if expected is None:
            return False
        if without_addresses(expected) != without_addresses(words):
            raise ValueError(f"{name} differs from {value}")
    elif kind == "slot":  # an entry of the table of polygon routines that the program calls through
        if words_at(image, base, int(value, 16), int(value, 16) + 4) != [start]:
            raise ValueError(f"{value} does not point to {name}")
    elif kind == "call":  # matched C calls the procedure by this name
        if symbols.get(name) != start:
            raise ValueError(f"no matched C refers to {name} at {start:#x}")
    elif kind == "into":  # a second entry that runs into another procedure
        if starts.get(value) != end:
            raise ValueError(f"{name} does not run into {value}")
    else:
        raise ValueError(f"{name}: unknown identity {entry['identity']!r}")
    return True


def verify_hasm(entries, image, base, symbols, ranges):
    """Check every entry against the disc. ranges: the C and data that already match. Returns name -> size."""
    names = {}
    for name, address in symbols.items():
        names.setdefault(address, set()).add(name)
    starts = {name: int(entry["start"], 16) for name, entry in entries.items()}
    taken = sorted(ranges)
    sizes, compared = {}, 0
    for name, entry in entries.items():
        start = starts[name]
        end = start + entry["size"]
        if not base <= start < end <= base + len(image) or start % 4 or end % 4:
            raise ValueError(f"{name} outside the image")
        if any(start < b and end > a for a, b in taken):
            raise ValueError(f"{name} overlaps another checked range")
        taken.append((start, end))
        if start in names and name not in names[start]:
            raise ValueError(f"{name} is called {', '.join(sorted(names[start]))} in the matched C")
        words = words_at(image, base, start, end)
        if words[-2] not in (RETURN, JR_T2) and end not in starts.values():
            raise ValueError(f"{name} does not end with a return")
        found = signs(words, start)
        if not found or found != entry["signs"]:
            raise ValueError(f"{name}: the disc shows {found}, the map {entry['signs']}")
        compared += check_identity(name, entry, words, start, end, image, base, symbols, starts)
        sizes[name] = end - start
    return sizes, compared


def checked_ranges(linked):
    return [(start, start + len(data)) for start, data in linked.items()]

