"""Handwritten SDK procedures of the Perfect Guide, verified separately from matching C.

Each entry in configs/GUIDE/main.json records an identity and instruction patterns, as explained in docs/hasm.md.
Only procedures with both checks completed contribute to the reported assembly total.
"""

import re
from collections import Counter
from functools import lru_cache

from hasm import COP2, count_signs
from retail import ROOT

VECTORS = {0xA0: "A0", 0xB0: "B0", 0xC0: "C0"}
LUI, ADDIU, ORI = 15, 9, 13
RETURN = 0x03E00008
JR_T2 = 0x01400008
POLYGON_TABLE = 0x800BA190
SN_ENTRY = "__SN_ENTRY_POINT"
BREAK = 13
# Number of the SN debugger call -> the procedure of the Guide and how many arguments it moves up by one register
HOST_CALLS = {
    0x101: ("GuideInitHost", 0),  # PCinit
    0x103: ("GuideHostOpen", 2),  # PCopen
    0x104: ("GuideHostClose", 1),  # PCclose
    0x105: ("GuideHostRead", 0),  # the request inside PCread, whose C passes the arguments in place
    0x107: ("GuideHostSeek", 3),  # PClseek
}


def polygon_name(slot):
    """The table contains eight handlers per shape. Only four are GsTMDfast handlers."""
    group, offset = divmod(slot - POLYGON_TABLE, 32)
    if not 0 <= group < 8 or offset not in (0, 4, 8, 24):
        return None
    texture = "T" if group & 2 else ""
    shape = ("G" if group & 1 else "F") + ("4" if group & 4 else "3")
    variant = {0: shape + "L", 4: shape + "LFG", 8: shape + "NL", 24: "N" + shape}
    return "GsTMDfast" + texture + variant[offset]


def direct_calls(image, base, symbols, functions):
    """Read only the code intervals already compared with linked C."""
    targets = set()
    for name, size in functions.items():
        start = symbols[name]
        for word in words_at(image, base, start, start + size):
            if word >> 26 == 3:  # jal
                targets.add((start & 0xF0000000) | ((word & 0x03FFFFFF) << 2))
    return targets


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


def is_move(word, target, source):
    return word in (source << 21 | target << 11 | 0x21, source << 21 | target << 11 | 0x25)  # addu or or with $zero


def host_call(words):
    """Recognize the argument setup, debugger request and result handling of an SN wrapper."""
    breaks = [(i, word >> 6) for i, word in enumerate(words) if word & 0xFC00003F == BREAK]
    if len(breaks) != 1:
        return None
    index, number = breaks[0]
    if number not in HOST_CALLS:
        return None
    count = HOST_CALLS[number][1]
    moves = words[:index]
    # From the last argument to the first: $a0 to $a1 comes last.
    if len(moves) != count or not all(is_move(word, 4 + count - i, 3 + count - i) for i, word in enumerate(moves)):
        return None
    tail = words[index + 1:]
    if number in (0x103, 0x105, 0x107):
        # On success the branch skips the error assignment. Its delay slot copies v1 to v0.
        if len(tail) != 5 or tail[0] != 0x10400002 or not is_move(tail[1], 2, 3) or tail[2] != 0x2402FFFF:
            return None
        tail = tail[3:]
    return number if len(tail) == 2 and tail[0] == RETURN and tail[1] == 0 else None


def slot_address(upper, access):
    """Address formed by lui and a load or store with a signed displacement."""
    return ((upper & 0xFFFF) << 16) + (access & 0x7FFF) - (access & 0x8000)


def check_pad_patch(entries, sizes, image, base):
    """Bind the two indirect jumps to the stores in the same PsyQ libapi/patch object."""
    # Jump name, distance before _patch_pad, indices of lui and sw, target offset in the BIOS routine.
    jumps = {
        "GuideEnablePadIrq": (40, 8, 10, 0x884),
        "GuideDisablePadIrq": (20, 11, 14, 0x894),
    }
    marked = {name for name, entry in entries.items() if "pad_slot" in entry["signs"]}
    if not marked:
        return
    patch = "GuidePatchPadDriver"
    expected = {**dict.fromkeys(jumps, 20), patch: 104}
    if marked != set(jumps) or any(sizes.get(k) != n or entries[k]["identity"] != "call" for k, n in expected.items()):
        raise ValueError("pad jumps require all three verified libapi/patch procedures and their callers")
    start = int(entries[patch]["start"], 16)
    words = words_at(image, base, start, start + sizes[patch])
    if entries[patch]["signs"] != {"trap": 2, "ra": 2}:
        raise ValueError("the pad patch must have its own assembly evidence")
    # The patch computes both targets from the same BIOS routine and saves them through $at.
    for name, (distance, high, store, offset) in jumps.items():
        if int(entries[name]["start"], 16) != start - distance:
            raise ValueError(f"{name} outside its position in libapi/patch")
        if words[high] >> 16 != 0x3C01 or words[high + 1] != (0x20430000 | offset) or words[store] >> 16 != 0xAC23:
            raise ValueError(f"{name} target missing from the pad patch")
        if slot_address(words[high], words[store]) != int(entries[name]["signs"]["pad_slot"], 16):
            raise ValueError(f"{name} jumps through a different slot from the pad patch")


def signs(words, start):
    """Sign of hasm.py -> how often, and what else the compiler has only with inline assembly.

    gte: number of GTE instructions, syscall: number of system calls, bios: the function that a stub calls,
    host: the number of the SN debugger call of a wrapper, pad_slot: the address of an indirect pad jump
    """
    found = Counter({key: int(n) for key, n in count_signs(words, {}, start & 0xFFFFFFF).items()})
    found["gte"] = sum(map(is_gte, words))
    found["syscall"] = sum(word & 0xFC00003F == 12 for word in words)
    result = {key: n for key, n in found.items() if n}
    if call := bios_call(words):
        result["bios"] = call
    if number := host_call(words):
        result["host"] = f"{number:#x}"
    # Load a function pointer through t1 and jump to it. Only accepted by check_pad_patch.
    if (len(words) == 5 and words[0] >> 16 == 0x3C09 and words[1] >> 16 == 0x8D29
            and tuple(words[2:]) == (0, 0x01200008, 0)):
        result["pad_slot"] = hex(slot_address(words[0], words[1]))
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
            upper.discard(rt)
            if 0x8000 <= (word & 0xFFFF) <= 0x8020:  # cached main RAM
                upper.add(rt)
                word &= 0xFFFF0000
        elif rs in upper and (op in (ADDIU, ORI) or op >= 32):
            word &= 0xFFFF0000
        if op == 0:
            # Indexed tables use lui, addu with an index, then the low half in the load.
            rd = word >> 11 & 31
            if (word & 63) == 33 and (rs in upper or rt in upper):
                upper.add(rd)
            else:
                upper.discard(rd)
        elif 8 <= op <= 14 or 32 <= op <= 39:
            if op in (ADDIU, ORI) and rs in upper:
                upper.add(rt)
            else:
                upper.discard(rt)
        result.append(word)
    return result


@lru_cache(maxsize=2)
def demo_files(version):
    if version not in ("SAMPLER", "PREVIEWS"):
        raise ValueError(f"unknown demo {version}")
    path = ROOT / "assets" / version / "main.exe"
    listed = (ROOT / "configs" / version / "sym.main.txt").read_text()
    return listed, path.read_bytes() if path.exists() else None


def demo_procedure(version, name, size):
    """Read the named procedure when the demo has been extracted."""
    listed, data = demo_files(version)
    match = re.search(rf"^{re.escape(name)} = (0x\w+);", listed, re.M)
    if not match:
        raise ValueError(f"{version} has no procedure {name}")
    if data is None:
        return None
    base = int.from_bytes(data[0x18:0x1C], "little")
    start = int(match[1], 16)
    return words_at(data[0x800:], base, start, start + size)


def check_identity(name, entry, words, start, end, image, base, symbols, starts, calls):
    """Return False if the demo that has the same procedure is not here."""
    kind, _, value = entry["identity"].partition(" ")
    if "angle_fallthrough" in entry["signs"] and (kind != "demo" or entry["signs"]["angle_fallthrough"] < 2):
        raise ValueError(f"{name}: redundant angle branches need repetition and a demo comparison")
    if "no_v1" in entry["signs"] and (kind != "demo" or value.partition(":")[2] not in ("", name)):
        raise ValueError(f"{name}: register allocation needs a same-name demo comparison")
    if number := entry["signs"].get("host"):
        if kind != "call" or HOST_CALLS[int(number, 16)][0] != name:
            raise ValueError(f"{name}: break {number} needs its own procedure and a call from matched C")
    if kind == "demo":
        version, _, other = value.partition(":")
        expected = demo_procedure(version, other or name, end - start)
        if expected is None:
            return False
        # When register allocation is the only sign, require every word, including addresses.
        if set(entry["signs"]) == {"no_v1"}:
            if list(expected) != list(words):
                raise ValueError(f"{name} requires an exact match to {value}")
        elif without_addresses(expected) != without_addresses(words):
            raise ValueError(f"{name} differs from {value}")
    elif kind == "slot":  # an entry of the table of polygon routines that the program calls through
        slot = int(value, 16)
        if polygon_name(slot) != name or words_at(image, base, slot, slot + 4) != [start]:
            raise ValueError(f"{value} does not point to {name}")
    elif kind == "call":  # matched C calls the procedure by this name
        if symbols.get(name) != start or start not in calls:
            raise ValueError(f"no matched C refers to {name} at {start:#x}")
    elif kind == "into":  # a second entry that runs into another procedure
        if value != name + "A" or starts.get(value) != end or end not in calls:
            raise ValueError(f"{name} does not run into {value}")
    else:
        raise ValueError(f"{name}: unknown identity {entry['identity']!r}")
    return True


def check_startup(entries, image, base, entry, symbols):
    """Verify the relocated references in SN's 2mbyte startup against the Guide executable."""
    if not {SN_ENTRY, "GuideRuntimeInit", "InitHeap"} <= entries.keys() or entry is None:
        raise ValueError("SN startup needs the entry point, runtime stub and heap initializer")
    if not base + 8 <= entry <= base + len(image) - 188:
        raise ValueError("SN startup outside the image")
    startup = entries[SN_ENTRY]
    stub = entries["GuideRuntimeInit"]
    if (int(startup["start"], 16) != entry or startup["size"] != 172 or startup["identity"] != "demo SAMPLER"
            or int(stub["start"], 16) != entry - 8 or stub["size"] != 8 or stub["identity"] != "demo SAMPLER:__main"):
        raise ValueError("SN startup layout disagrees with the entry point")
    words = words_at(image, base, entry, entry + startup["size"])
    for i, target in ((35, int(entries["InitHeap"]["start"], 16)), (40, symbols["GuideMain"])):
        if words[i] != (0x0C000000 | (target >> 2 & 0x3FFFFFF)):
            raise ValueError("SN startup must call InitHeap and GuideMain")
    # BSS bounds, stack table, heap base, stack reservation, saved ra, gp and restored ra.
    addresses = {0: 0x800BB930, 2: 0x801F68F0, 14: entry + 172, 20: 0x801F68F0, 24: 0x800A8F40,
                 30: 0x800BB930, 32: symbols["_gp"], 37: 0x800BB930}
    for i, address in addresses.items():
        if slot_address(words[i], words[i + 1]) != address:
            raise ValueError(f"SN startup reference at {entry + i * 4:#x} differs from {address:#x}")


def verify_hasm(entries, image, base, symbols, ranges, functions, *, entry_point=None):
    """Check every entry against the disc. ranges: the C and data that already match. Returns name -> size."""
    names = {}
    for name, address in symbols.items():
        names.setdefault(address, set()).add(name)
    starts = {name: int(entry["start"], 16) for name, entry in entries.items()}
    taken = sorted(ranges)
    sizes = {}
    calls = direct_calls(image, base, symbols, functions)
    if SN_ENTRY in entries or "GuideRuntimeInit" in entries:
        check_startup(entries, image, base, entry_point, symbols)
    for name, entry in entries.items():
        start = starts[name]
        end = start + entry["size"]
        if not base <= start < end <= base + len(image) or start % 4 or end % 4 or end - start < 8:
            raise ValueError(f"{name} outside the image")
        if any(start < b and end > a for a, b in taken):
            raise ValueError(f"{name} overlaps another checked range")
        taken.append((start, end))
        if start in names and name not in names[start]:
            raise ValueError(f"{name} is called {', '.join(sorted(names[start]))} in the matched C")
        words = words_at(image, base, start, end)
        if name == SN_ENTRY:
            if words[-1] != 0x4D:  # break 1 if main returns
                raise ValueError("SN startup must end with break 1")
        elif words[-2] not in (RETURN, JR_T2) and end not in starts.values():
            raise ValueError(f"{name} does not end with a return")
        found = signs(words, start)
        if name == "GuideRuntimeInit" and words == [RETURN, 0] and symbols.get(name) == start and start in calls:
            found["sn_stub"] = 1
        if not found or found != entry["signs"]:
            raise ValueError(f"{name}: the disc shows {found}, the map {entry['signs']}")
        if check_identity(name, entry, words, start, end, image, base, symbols, starts, calls):
            sizes[name] = end - start
    check_pad_patch(entries, sizes, image, base)
    return sizes


def checked_ranges(linked):
    return [(start, start + len(data)) for start, data in linked.items()]
