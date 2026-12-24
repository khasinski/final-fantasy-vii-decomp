"""Relink the assembly modules and the initialized data next to the matched C code.

Both are reported on their own and never added to the bytes of C code. Variables whose content the build
extracts from the disc are reported as assets, apart from the data that is written in the sources.

A variable is placed by the address which the verified code uses for it, or next to its neighbour in the
file. Without either it needs a unique position and at least 32 bytes. GNU ld resolves the pointers, which
have to agree with the addresses of the code.
"""

import hashlib
import io
import re
import struct
import subprocess
from bisect import bisect_right
from functools import lru_cache
from pathlib import Path

from elftools.elf.elffile import ELFFile
from extract_assets import in_version, layout_of

from retail import cross, named_addresses

CONFIG = Path("configs/retail")
SECTIONS = (".rodata", ".data", ".sdata")
MIN_UNIQUE = 32  # bytes of a variable that decide between several places
MIN_VALUES = 8  # bytes of a variable besides zeros that a search needs


def listed(name, version=""):
    """Sources of a list with their address in a release, or 0. JP=0x... replaces the common one there."""
    found = {}
    for line in (CONFIG / name).read_text().splitlines():
        if not line.strip() or line[0] == "#":
            continue
        source, *places = line.split()
        address = "0"
        for place in places:
            versions, _, value = place.rpartition("=")
            if not versions or in_version(versions, version):
                address = value
        found[Path(source)] = int(address, 16)
    return found


def code_references(text, relocs, symbols, section):
    """Yield where the code uses a data section, and the offset. Jump tables have no symbol."""
    high = 0
    for at, kind, index in relocs:
        symbol = symbols[index]
        if symbol["st_shndx"] != section:
            continue
        word = struct.unpack_from("<I", text, at)[0]
        if kind == 5:
            high = word << 16
        elif kind in (6, 7):  # R_MIPS_GPREL16 has no high half
            low = ((word + 0x8000) & 0xFFFF) - 0x8000
            upper = high if kind == 6 else 0
            named = symbol["st_info"]["bind"] != "STB_LOCAL"
            offset = ((upper + low) & 0xFFFFFFFF) + symbol["st_value"]
            yield at, symbol["st_value"] if named else offset


@lru_cache(maxsize=8)
def read_object(content):
    """The data sections of an object file, see data_objects, and where the code uses them."""
    elf = ELFFile(io.BytesIO(content))
    symbols = list(elf.get_section_by_name(".symtab").iter_symbols())

    def relocations(name):
        rel = elf.get_section_by_name(".rel" + name)
        return [(r["r_offset"], r["r_info_type"], r["r_info_sym"]) for r in rel.iter_relocations()] if rel else []

    text = elf.get_section_by_name(".text").data()
    code = relocations(".text")
    sections = []
    references = {}
    for name in SECTIONS:
        section = elf.get_section_by_name(name)
        if not section or not section["sh_size"]:
            continue
        index = elf.get_section_index(name)
        names = {
            s.name: s["st_value"]
            for s in symbols
            if s["st_shndx"] == index and s.name and s["st_info"]["type"] != "STT_SECTION"
        }
        references[name] = list(code_references(text, code, symbols, index))
        starts = {0, *names.values()}
        starts |= {offset for _, offset in references[name] if offset < section["sh_size"] and not offset % 4}
        relocs = []
        for at, kind, number in relocations(name):
            if kind != 2:
                raise ValueError(f"unsupported data relocation {kind}")
            symbol = symbols[number]
            # Anything with a name may have moved on its own
            if symbol["st_info"]["bind"] == "STB_LOCAL":
                relocs.append((at, elf.get_section(symbol["st_shndx"]).name, symbol["st_value"]))
            else:
                relocs.append((at, symbol.name, 0))
        sections.append((name, section.data(), relocs, names, sorted(starts)))
    return sections, references


def local_names(obj):
    """The static variables of a file: another file may have its own ones with the same names."""
    symbols = ELFFile(io.BytesIO(obj.read_bytes())).get_section_by_name(".symtab").iter_symbols()
    return {s.name for s in symbols if s.name and s["st_info"]["bind"] == "STB_LOCAL"}


def data_objects(obj):
    """Every data section with its relocations and the offsets of its variables."""
    return read_object(obj.read_bytes())[0]


def garbage(end):
    """Bytes that Sony's assembler may have left undefined in front of an offset, to align what follows."""
    return (3, 0, 1, 0)[end % 4]


def infer_object(data, relocs, start, end, target, position):
    """Compare one variable and return its size without padding and its pointers.

    A file on the disc ends before the zeros of its last variable. Only the bytes in the file are counted.
    """
    actual = bytearray(target[position : position + end - start]) if position >= 0 else b""
    wanted = data[start:end]
    cut = len(actual)
    if not cut or any(wanted[cut:]) or any(start + cut < off + 4 <= end for off, *_ in relocs):
        raise ValueError("outside the module")
    wanted = wanted[:cut]
    addresses = {}
    for off, name, value in relocs:
        if start <= off < end:
            here = off - start
            addend = struct.unpack_from("<I", wanted, here)[0]
            found = struct.unpack_from("<I", actual, here)[0]
            address = (found - addend - value) & 0xFFFFFFFF
            if not 0x80000000 <= address < 0x80200000:
                raise ValueError("pointer outside RAM")
            if addresses.setdefault(name, address) != address:
                raise ValueError(f"inconsistent addresses for {name}")
            actual[here : here + 4] = wanted[here : here + 4]
    # Sony's assembler left garbage in the alignment after a variable. It is not counted.
    for padding in range(garbage(start + cut) + 1):
        size = len(wanted) - padding
        if any(wanted[size:]) or (padding and not any(wanted[:size])):
            break
        if size > 0 and actual[:size] == wanted[:size]:
            return size, addresses
    raise ValueError("different contents")


def unique_position(data, relocs, start, end, target, sections):
    """Offset of the only place with these contents. Pointers into placed sections count as contents."""
    pieces = []  # known bytes, or None for a pointer that can lead anywhere
    last = start
    for off, name, value in sorted(relocs):
        if start <= off < end:
            pointer = None
            if name in sections:
                addend = struct.unpack_from("<I", data, off)[0]
                pointer = struct.pack("<I", (sections[name] + addend + value) & 0xFFFFFFFF)
            pieces += [data[last:off], pointer]
            last = off + 4
    pieces.append(data[last:end])
    known = b"".join(piece for piece in pieces if piece is not None)
    # Zeros fit any unused place
    if len(known) < MIN_UNIQUE or len(known) - known.count(0) < MIN_VALUES:
        return None
    pattern = b"".join(b"...." if piece is None else re.escape(piece) for piece in pieces)
    found = [
        m.start()
        for m in re.finditer(b"(?=" + pattern + b")", target, re.DOTALL)
        if m.start() % 4 == start % 4
    ]
    return found[0] if len(found) == 1 else None


def known_places(obj, unit, common):
    """Addresses of the objects in a file, from the matched functions that use them.

    A variable has several if its functions belong to different releases of the file.
    """
    places = {}
    sections, references = read_object(obj.read_bytes())
    local = local_names(obj)
    for section, _, _, names, starts in sections:
        found = {
            offset: set(common[name])
            for name, offset in names.items()
            if name in common and name not in local
        }
        for group in unit.get("groups", [unit]) if unit else []:
            if section not in group["addresses"]:
                continue
            base = int(group["addresses"][section], 16)
            spans = group.get("functions") or {"": (0, group["size"])}
            for at, offset in references[section]:
                if not any(a <= at < a + n for a, n in spans.values()):
                    continue
                start = max((x for x in starts if x <= offset), default=0)
                found.setdefault(start, set()).add(base + start)
        places[section] = found
    return places


def candidates(found, start):
    """Bases of a section for one object: its own place, or else those of the nearest neighbours."""
    if start in found:
        return {place - start for place in found[start]}
    before = [x for x in found if x < start]
    after = [x for x in found if x > start]
    near = [f(xs) for f, xs in ((max, before), (min, after)) if xs]
    return {place - x for x in near for place in found[x]}


def check_definitions(names, start, address, own):
    """The variables of a file have to lie where the code of the module, own, uses them."""
    for name, offset in names.items():
        if offset == start and own.get(name, address) != address:
            raise ValueError(f"the code uses {name} at {own[name]:#x}, not at {address:#x}")


def loose_pointers(obj, groups):
    """Yield (section, address, offset) of the pointers into data of the same file that is not matched there.

    Their bytes are equal, but nothing shows that they lead to the same contents."""
    placed = {}
    for group in groups:
        for start, size in group["objects"]:
            placed.setdefault((group["section"], group["address"]), []).append((start, start + size))
    for ranges in placed.values():
        ranges.sort()

    def covers(place, offset):
        """A pointer may also lead to the end of a variable."""
        ranges = placed.get(place, [])
        number = bisect_right(ranges, (offset, 1 << 32))
        return number and offset <= ranges[number - 1][1]

    for section, data, relocs, _, _ in data_objects(obj):
        for group in groups:
            if group["section"] != section:
                continue
            place = section, group["address"]
            for off, name, value in relocs:
                if name in SECTIONS and covers(place, off) and covers(place, off + 4):
                    target = struct.unpack_from("<I", data, off)[0] + value
                    address = group["address"] if name == section else group["symbols"].get(name)
                    if not covers((name, address), target):
                        yield *place, off


def drop_loose(obj, groups):
    """Leave out the variables with a pointer to something that is not matched, until none is left."""
    while loose := set(loose_pointers(obj, groups)):
        for group in groups:
            for item in list(group["objects"]):
                start, size = item
                place = group["section"], group["address"]
                if any(place == (s, a) and start <= off < start + size for s, a, off in loose):
                    group["objects"].remove(item)
        groups = [group for group in groups if group["objects"]]
    return groups


def find_data(obj, target, origin, unit, common, own, free, places, hint):
    """Group the variables of an object by the placement of their section.

    common has the addresses of the names that the code uses, own only those of the same module."""
    groups = []
    pointers = {}  # addresses of the names in a variable, by section, address and offset
    unit_groups = unit.get("groups", [unit]) if unit else []
    text = {int(g["addresses"][".text"], 16) for g in unit_groups}
    sure = known_places(obj, unit, {name: {int(value, 16)} for name, value in common.items()})
    for section, data, relocs, names, offsets in data_objects(obj):
        found = places[section]
        # Sections of this file that have a single place so far
        settled = {}
        for group in groups:
            settled.setdefault(group["section"], set()).add(int(group["address"], 16))
        sections = {k: min(v) for k, v in settled.items() if len(v) == 1}
        placed = []
        for start, end in zip(offsets, [*offsets[1:], len(data)]):
            small = section == ".sdata"
            bases = {hint} if hint and not small else candidates(found, start)
            # A few bytes fit in many places, so several known ones prove nothing. The other sections
            # may have some for functions of different releases, but only one may fit.
            if small and len(bases) > 1:
                continue
            if not bases:
                position = unique_position(data, relocs, start, end, target, sections)
                bases = set() if position is None else {origin + position - start}
            fits = []
            for base in sorted(bases):
                position = base + start - origin
                try:
                    if base % 4:
                        raise ValueError("unaligned section")
                    check_definitions(names, start, base + start, own)
                    size, addresses = infer_object(data, relocs, start, end, target, position)
                    for name, address in addresses.items():
                        if name == section and address != base:
                            raise ValueError("pointer into another copy of the section")
                        if name == ".text" and address not in text:
                            raise ValueError("pointer into unmatched code")
                        if name in common and int(common[name], 16) != address:
                            raise ValueError(f"{name}: data disagrees with code")
                    if not free.free(position, position + size):
                        raise ValueError("overlapping data")
                except ValueError:
                    continue
                fits.append((base, size, addresses))
            if not fits or (len(fits) > 1 and end - start < MIN_UNIQUE):
                continue
            base, size, addresses = fits[0]
            # One link has one address per name, but the functions may have moved apart
            for at, known, objects in placed:
                if at == base and all(known.get(k, v) == v for k, v in addresses.items()):
                    break
            else:
                known, objects = {}, []
                placed.append((base, known, objects))
            known.update(addresses)
            objects.append([start, size])
            pointers[section, hex(base), start] = addresses
            free.claim(base + start - origin, base + start - origin + size, obj)
        for base, known, objects in placed:
            # Zeros fit in many places. They need the code or other contents next to them.
            if any(
                any(data[start : start + size])
                or pointers[section, hex(base), start]
                or base + start in sure[section].get(start, ())
                for start, size in objects
            ):
                symbols = {k: hex(v) for k, v in sorted(known.items()) if k != section}
                groups.append({"section": section, "address": hex(base), "objects": objects, "symbols": symbols})
    groups = drop_loose(obj, groups)
    for group in groups:
        used = {k for start, _ in group["objects"] for k in pointers[group["section"], group["address"], start]}
        group["symbols"] = {k: v for k, v in group["symbols"].items() if k in used}
    return groups


def check_variables(src, obj, group, origin, target, own):
    """The source may have changed since the map was made. Its variables have to be compared as a whole."""
    section = group["section"]
    base = int(group["address"], 16)
    found = {name: rest for name, *rest in data_objects(obj)}
    if section not in found:
        raise ValueError(f"{src}: has no {section}, but the map places variables in it. Run discover.")
    data, relocs, names, starts = found[section]
    ends = dict(zip(starts, [*starts[1:], len(data)]))
    for start, size in group["objects"]:
        end = ends.get(start, 0)
        stop = start + size
        cut = base + stop - origin >= len(target)  # the file ends before the zeros of its last variable
        if (
            stop > end
            or (end - stop > garbage(end) and not cut)
            or any(data[stop:end])
            or any(stop < off + 4 <= end for off, *_ in relocs)
        ):
            place = f"{size} bytes at {start:#x} of {section}"
            raise ValueError(f"{src}: the map has {place}, which are no variable there. Run discover.")
        try:
            check_definitions(names, start, base + start, own)
        except ValueError as exc:
            raise ValueError(f"{src}: {exc}") from exc


def link_data(obj, group, output):
    """Link one section alone. ld leaves pointers without a known address wrong, or zero like a null
    pointer, so none may be in the variables that are compared."""
    section = group["section"]
    symbols = group["symbols"]
    (relocs,) = (r for name, _, r, *_ in data_objects(obj) if name == section)
    for off, name, _ in relocs:
        used = any(start <= off < start + size for start, size in group["objects"])
        if used and name != section and name not in symbols:
            raise ValueError(f"{obj}: no address for {name}")
    lines = ["SECTIONS {"]
    lines += [f"  {n} = {value};" for n, value in symbols.items() if n[0] != "."]
    for name in {".text", ".rodata", ".data", ".sdata", ".sbss", ".bss"} - {section}:
        value = symbols.get(name, "0x80000000")
        lines.append(f"  {name} {value} (NOLOAD) : SUBALIGN(4) {{ *({name}) }}")
    lines.append(f"  {section} {group['address']} : SUBALIGN(4) {{ *({section}) }}")
    lines.append("  /DISCARD/ : { *(*) }\n}")
    output.parent.mkdir(parents=True, exist_ok=True)
    script = output.with_suffix(".ld")
    script.write_text("\n".join(lines) + "\n")
    subprocess.run(
        [
            *[cross() + "ld", "-EL", "-T", script, "--no-check-sections"],
            *["--unresolved-symbols=ignore-all", "-o", output, obj],
        ],
        check=True,
    )
    with output.open("rb") as f:
        linked = ELFFile(f).get_section_by_name(section)
        if linked is None or linked["sh_addr"] != int(group["address"], 16):
            raise ValueError(f"{obj}: {section} is not at the address of the map")
        return linked.data()


def assemble(src, version, folder):
    if not src.is_file():
        raise RuntimeError(f"{src} does not exist. If the map of {version} still names it, run discover.")
    output = folder / "assembly" / src.parent.name / (src.name + ".o")
    output.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(
        [
            *[cross() + "as", "-EL", "-march=r3000", "-mtune=r3000", "-O1", "-G0"],
            *["-no-pad-sections", "-Iinclude", "--defsym", f"RETAIL_{version}=1"],
            *["-o", output, src],
        ],
        check=True,
    )
    return output


class Ranges:
    """Free places of a module. A range may be claimed once."""

    def __init__(self, taken, size):
        self.taken = list(taken)
        self.size = size

    def free(self, start, end):
        return 0 <= start < end <= self.size and not any(
            start < b and end > a for a, b in self.taken
        )

    def claim(self, start, end, what):
        if not self.free(start, end):
            raise ValueError(f"{what}: overlapping or invalid range at {start:#x}")
        self.taken.append((start, end))


def known_addresses(plan, results, modules, origins, module_for):
    """Addresses of names which the verified code of these modules agrees on."""
    values = {}
    for source, unit in plan["units"].items():
        if module_for(Path(source)) not in modules:
            continue
        for name, value in named_addresses(unit):
            values.setdefault(name, set()).add(value)
        for group in unit.get("groups", [unit]):
            base = int(group["addresses"][".text"], 16)
            for name, (offset, _) in group.get("functions", {}).items():
                values.setdefault(name, set()).add(hex(base + offset))
    for row in results:
        if row["module"] in modules:
            start = origins[row["module"]] + int(row["offset"], 16)
            for name, (offset, _) in row.get("symbols", {}).items():
                values.setdefault(name, set()).add(hex(start + offset))
    return {name: next(iter(v)) for name, v in values.items() if len(v) == 1}


def contradictions(plan, results, modules, module_for):
    """Describe the names which the matched code uses for another address than that of their function,
    or for several in one module. The bytes are equal, but a call has the wrong name."""
    defined = {}
    for row in results:
        start = modules[row["module"]]["origin"] + int(row["offset"], 16)
        functions = {row["function"]: (0, 0)} if "function" in row else row.get("symbols", {})
        for name, (offset, _) in functions.items():
            places = defined.setdefault(name, {}).setdefault(row["module"], {})
            places[hex(start + offset)] = row["source"]
    used = {}
    units = [(module_for(Path(src)), src, unit) for src, unit in plan["units"].items()]
    for module, effects in plan.get("effects", {}).items():
        units += [(module, src, unit) for src, unit in effects.items()]
    for module, src, unit in units:
        for name, value in named_addresses(unit):
            if name != "_gp":
                used.setdefault((module, name), {}).setdefault(value, src)
    lines = []
    for (module, name), places in sorted(used.items()):
        homes = defined.get(name, {})
        near = [m for m in homes if not share_memory(modules[m], modules[module])]
        # The own module comes first, as in names_for
        known = {
            at: src
            for m in ([module] if module in homes else near)
            for at, src in homes[m].items()
        }
        wrong = known and any(at not in known for at in places)
        if wrong or len(places) > 1:
            text = ", ".join(f"{at} in {src}" for at, src in sorted(places.items()))
            if known:
                text += "; defined at " + ", ".join(f"{at} in {src}" for at, src in sorted(known.items()))
            lines.append(f"{module} {name}: {text}")
    return lines


def match_assembly(version, manifest, plan, discover, folder, ranges):
    """Relink handwritten modules. Functions already matched as C are not counted."""
    from retail_match import check_jump_tables, infer_whole, jump_tables, link, object_code

    saved = plan.setdefault("assembly", {})
    rows = []
    for src in listed("assembly.txt") if discover else map(Path, saved):
        module = src.parent.name
        if module not in ranges:
            continue
        info = manifest["modules"][module]
        target = Path(info["path"]).read_bytes()
        obj = assemble(src, version, folder)
        text, relocs, functions = object_code(obj)
        tables = jump_tables(obj), [(0, len(text))]
        if discover:
            try:
                entry = infer_whole(
                    text, relocs, target, info["origin"], manifest["gp"]
                )
                check_jump_tables(*tables, entry["addresses"], target, info["origin"])
            except ValueError as exc:
                print(f"{src}: {exc}")
                continue
            saved[str(src)] = entry
        entry = saved[str(src)]
        start = int(entry["addresses"][".text"], 16) - info["origin"]
        if (
            entry["size"] != len(text)
            or link(obj, entry) != target[start : start + len(text)]
        ):
            raise ValueError(f"{src}: linked assembly differs at {start:#x}")
        check_jump_tables(*tables, entry["addresses"], target, info["origin"])
        for name, (offset, size) in sorted(functions.items(), key=lambda f: f[1]):
            if ranges[module].free(start + offset, start + offset + size):
                ranges[module].claim(start + offset, start + offset + size, name)
                rows.append(
                    {
                        "source": str(src),
                        "module": module,
                        "offset": hex(start + offset),
                        "bytes": size,
                        "function": name,
                    }
                )
    return rows


def share_memory(a, b):
    """Whether two modules overlap, so that they are never loaded together."""
    return (
        a["origin"] < b["origin"] + b["size"] and b["origin"] < a["origin"] + a["size"]
    )


def names_for(module, modules, find):
    """Addresses of the names that the code of a module and of its neighbours in memory uses.

    find gives them for a set of modules. The own names come first: another overlay may have
    a function of the same name.
    """
    others = {m for m in modules if not share_memory(modules[m], modules[module])}
    return {**find(others), **find({module})}


def agrees(places, module, address, modules):
    """Note the address of a name in a module, unless it contradicts one that is known already.

    Two overlays in the same memory may both use a name.
    """
    for other, known in places.items():
        if known != address and (
            other == module or not share_memory(modules[other], modules[module])
        ):
            return False
    places.setdefault(module, address)
    return True


def plain(name):
    """The lists of the demos leave out the prefix of a variable."""
    return name[2:] if name[:2] in ("g_", "s_") else name


def split_assets(start, size, spans):
    """Yield the parts of a variable as (is it an asset, start, size).

    spans are the extracted ranges. The zeros that fill one up to the next word belong to it.
    """
    end = start + size
    for a, b in sorted(spans):
        b = (b + 3) & ~3
        if a >= end or b <= start:
            continue
        if a > start:
            yield False, start, a - start
        start = max(start, a)
        yield True, start, min(end, b) - start
        start = min(end, b)
    if start < end:
        yield False, start, end - start


def asset_spans(obj, sizes):
    """Extracted ranges in the data sections of an object. sizes has the bytes of every asset by plain name."""
    return {
        section: [
            (offset, offset + sizes[plain(name)], plain(name))
            for name, offset in names.items()
            if plain(name) in sizes
        ]
        for section, _, _, names, _ in data_objects(obj)
    }


# Either the file or a macro that makes its path from the name of the variable
INCLUDED = re.compile(r'^[ \t]*#[ \t]*include[ \t]+(?:"\w+/(\w+)\.inc"|\w+\((\w+)\))', re.MULTILINE)
DEFINED = re.compile(r"(\w+)\s*(?:\[[^\]]*\]\s*)*=")


def check_asset_names(src, inputs, spans):
    """Extracted content in another variable than the one of its name would be counted as written data."""
    known = {name for found in spans.values() for *_, name in found}
    paths = [Path(path) for path in inputs]
    assets = [p for p in paths if p.parts[0] == "assets" and p.suffix == ".inc"]
    for path in assets:
        if plain(path.stem) not in known:
            raise ValueError(f"{src}: {path} belongs to no variable of its name, so it cannot be counted apart")
    extracted = {path.stem for path in assets}
    for path in paths if assets else ():
        if path.parts[0] == "assets":
            continue
        text = path.read_text()
        end = 0
        for match in INCLUDED.finditer(text):
            name = match[1] or match[2]
            if name in extracted:
                owner = DEFINED.findall(text, end, match.start())
                if owner and plain(owner[-1]) != plain(name):
                    raise ValueError(f"{path}: the content of {name} is in the variable {owner[-1]}, not in the one of its name")
                if not owner:
                    raise ValueError(f"{path}: the content of {name} is not alone in the variable of its name")
            end = match.end()


def module_assets(version, module, info, target, plan):
    """Bytes of the assets of a module, and the addresses of those in the retail list."""
    from retail_match import map_symbols, retail_assets

    sizes = {}
    places = {}
    for line in Path("configs/PREVIEWS/assets.txt").read_text().splitlines():
        if line.startswith(module + " "):
            _, _, type_, count, name = line.split()
            sizes[plain(name)] = int(count) * struct.calcsize(layout_of(type_))
    symbols = map_symbols(plan, module)
    for _, address, type_, count, name in retail_assets(version, module, info, target, plan)[0]:
        # Extracted bytes match wherever they come from, so only the code can show a wrong row
        if symbols.get(name, int(address, 16)) != int(address, 16):
            raise ValueError(f"{module}: the code uses {name} at another place than {address}")
        sizes[plain(name)] = int(count) * struct.calcsize(layout_of(type_))
        places[plain(name)] = int(address, 16)
    return sizes, places


def match_data(version, manifest, plan, discover, folder, ranges, common):
    from retail_match import compile_unit, map_symbols, missing_assets, module_for, object_inputs

    saved = plan.setdefault("data", {})
    modules = manifest["modules"]
    symbols = {}
    rows = []
    sources = listed("data.txt", version) if discover else dict.fromkeys(map(Path, saved), 0)
    sources = {src: at for src, at in sources.items() if module_for(src) in ranges}
    objects = {}
    for src in sources:
        info = manifest["modules"][module_for(src)]
        target = Path(info["path"]).read_bytes()
        try:
            objects[src] = compile_unit(src, version, folder / "units", info, target, plan)
        except RuntimeError as exc:
            if not discover or not missing_assets(version, module_for(src)):
                raise
            print(f"Skipped: {exc}")
    assets = {}
    for module in {module_for(src) for src in objects}:
        info = modules[module]
        target = Path(info["path"]).read_bytes()
        assets[module] = module_assets(version, module, info, target, plan)
    own_names = {module: map_symbols(plan, module) for module in assets}
    if discover:
        # A table that differs still tells its place to the source which has the right one
        known = {
            m: {name: {int(value, 16)} for name, value in common[m].items()}
            for m in {module_for(src) for src in objects}
        }
        names = {m: {k: set(v) for k, v in known[m].items()} for m in known}
        for src, obj in objects.items():
            own = module_for(src)
            near = [
                m
                for m in known
                if m == own or not share_memory(modules[m], modules[own])
            ]
            places = known_places(obj, plan["units"].get(str(src)), known[own])
            local = local_names(obj)
            for section, _, _, symbols_in, _ in data_objects(obj):
                for name, offset in symbols_in.items():
                    if name in known[own] or name in local:
                        continue
                    if plain(name) in assets[own][1]:  # the list tells where it was extracted
                        names[own].setdefault(name, set()).add(assets[own][1][plain(name)])
                        continue
                    found = {b + offset for b in candidates(places[section], offset)}
                    for m in near:
                        names[m].setdefault(name, set()).update(found)
    for src, obj in objects.items():
        module = module_for(src)
        info = manifest["modules"][module]
        origin = info["origin"]
        target = Path(info["path"]).read_bytes()
        free = ranges[module]
        sizes, places = assets[module]
        spans = asset_spans(obj, sizes)
        check_asset_names(src, object_inputs(obj), spans)
        if discover:
            unit = plan["units"].get(str(src))
            groups = find_data(
                obj,
                target,
                origin,
                unit,
                common[module],
                own_names[module],
                Ranges(free.taken, free.size),
                known_places(obj, unit, names[module]),
                sources[src],
            )
            if not groups:
                continue
            saved[str(src)] = groups
        for section, _, offset in loose_pointers(obj, saved[str(src)]):
            raise ValueError(f"{src}: the pointer at {offset:#x} of {section} leads to data that is not matched")
        for number, group in enumerate(saved[str(src)]):
            check_variables(src, obj, group, origin, target, own_names[module])
            output = folder / "data" / module / f"{obj.stem}.{number}.elf"
            linked = link_data(obj, group, output)
            for name, value in group["symbols"].items():
                if name[0] == ".":
                    continue
                address = int(value, 16)
                if places.get(plain(name), address) != address:
                    raise ValueError(f"{src}: {name} was extracted from another place")
                known = symbols.setdefault(name, {})
                if int(common[module].get(name, value), 16) != address or not agrees(known, module, address, modules):
                    others = [common[module].get(name), *(f"{at:#x} in {m}" for m, at in known.items())]
                    others = ", ".join(at for at in others if at and at != value)
                    raise ValueError(f"{src}: {name} is at {value}, in other files at {others}")
            base = int(group["address"], 16) - origin
            extracted = spans.get(group["section"], [])
            for offset, size in group["objects"]:
                start = base + offset
                if linked[offset : offset + size] != target[start : start + size]:
                    raise ValueError(f"{src}: linked data differs at {start:#x}")
                free.claim(start, start + size, src)
                for first, _, name in extracted:
                    if first == offset and places.get(name, origin + start) != origin + start:
                        raise ValueError(f"{src}: {name} was extracted from another place")
                ranges_in = [(a, b) for a, b, _ in extracted]
                starts_with_asset = any(a == offset for a, _ in ranges_in)
                for asset, at, length in split_assets(offset, size, ranges_in):
                    kind = "assets" if asset else "data"
                    # The code loads other files over some pictures, so the array is longer than its content
                    if not asset and starts_with_asset and not any(linked[at : at + length]):
                        kind = "buffers"
                    rows.append(
                        {
                            "source": str(src),
                            "module": module,
                            "offset": hex(base + at),
                            "bytes": length,
                            "section": group["section"],
                            "kind": kind,
                        }
                    )
    kinds = {"data": [], "assets": [], "buffers": []}
    for row in rows:
        kinds[row.pop("kind")].append(row)
    return kinds


def alignment(ranges, variables, target):
    """Yield the gaps between matched ranges that only align what follows.

    They are at most three bytes from the end of a variable to the next word, with zeros or
    garbage of Sony's assembler, or one zero word in front of the next file. Any other gap is
    unknown content.
    """
    taken = sorted(ranges.taken)
    end = taken[0][1] if taken else 0
    for start, stop in [*taken[1:], (ranges.size, ranges.size)]:
        size = start - end
        tail = 0 < size < 4 and start % 4 == 0 and end in variables
        word = size == 4 and end % 4 == 0 and start < ranges.size
        if tail or (word and not any(target[end:start])):
            yield end, size
        end = max(end, stop)


def empty_tail(ranges, target):
    """Count the unmatched zeros at the end of a file, where variables without a value lie."""
    start = len(target.rstrip(b"\0"))
    used = sum(max(0, min(b, ranges.size) - max(a, start)) for a, b in ranges.taken)
    return ranges.size - start - used


def extra_modules(plan, manifest, discover):
    """Modules with assembly or data to compare. In verify all those of the map, whatever the lists say."""
    from retail_match import module_for

    found = manifest["modules"]
    modules = {module_for(src) for name in ("assembly.txt", "data.txt") for src in listed(name)}
    modules &= found.keys()  # not every release has every module
    if not discover:
        for part in ("assembly", "data"):
            modules |= {module_for(Path(src)) for src in plan.get(part, {})}
    for module in sorted(modules):
        if module not in found:
            raise ValueError(f"{module}: module absent from disc")
        sha = hashlib.sha1(Path(found[module]["path"]).read_bytes()).hexdigest()
        if sha != found[module]["sha1"] or plan["modules"].get(module, sha) != sha:
            raise ValueError(f"{module}: module SHA-1 mismatch")
    return modules


def match_extra(version, manifest, plan, discover, folder, occupied, results):
    from retail_match import map_symbols, module_for

    modules = extra_modules(plan, manifest, discover)
    ranges = {
        m: Ranges(occupied.get(m, []), manifest["modules"][m]["size"]) for m in modules
    }
    origins = {m: info["origin"] for m, info in manifest["modules"].items()}
    listed_modules = {m: manifest["modules"][m] for m in {*modules, "main"}}

    def find(names):
        return known_addresses(plan, results, names, origins, module_for)

    common = {m: names_for(m, listed_modules, find) for m in listed_modules}
    for module in common.keys() & plan.get("effects", {}).keys():  # their code is apart from the units
        common[module].update((name, hex(at)) for name, at in map_symbols(plan, module).items())
    report = {
        "assembly": match_assembly(version, manifest, plan, discover, folder, ranges)
    }
    report |= match_data(version, manifest, plan, discover, folder, ranges, common)
    for name, rows in report.items():
        size = sum(row["bytes"] for row in rows)
        what = {
            "assets": "assets extracted from the disc",
            "buffers": "zeros behind an asset in the same variable",
        }.get(name, name)
        print(f"{version}: {size} bytes of {what}, not in the total of C code.")
    if discover:  # modules without matched C have no hash yet
        for source in [*plan["assembly"], *plan["data"]]:
            module = module_for(Path(source))
            plan["modules"][module] = manifest["modules"][module]["sha1"]
    report["alignment"] = []
    for module, free in sorted(ranges.items()):
        rows = [*report["data"], *report["assets"], *report["buffers"]]
        rows = [row for row in rows if row["module"] == module]
        variables = {int(row["offset"], 16) + row["bytes"] for row in rows}
        target = Path(manifest["modules"][module]["path"]).read_bytes()
        gaps = list(alignment(free, variables, target))
        report["alignment"] += [
            {"module": module, "offset": hex(at), "bytes": size} for at, size in gaps
        ]
        for at, size in gaps:
            free.claim(at, at + size, "alignment")
        # The source may have too short a variable instead, or a zero where the disc has a value
        if odd := [f"{at:#x}" for at, size in gaps if any(target[at : at + size])]:
            print(f"{version}: {module} has garbage behind variables, check that they end there: {', '.join(odd)}")
        covered = sum(min(b, free.size) - a for a, b in free.taken)
        print(
            f"{version}: {module} has {sum(size for _, size in gaps)} bytes of alignment"
            f" and {free.size - covered} unmatched bytes, {empty_tail(free, target)} of them zeros at its end."
        )
    return report
