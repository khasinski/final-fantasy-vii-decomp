"""Fixed-address builds of the Perfect Guide and Super Nova from the later discs."""

import argparse
import hashlib
import json
import os
import struct
import subprocess
from pathlib import Path

from elftools.elf.elffile import ELFFile

from disc_compare import images
from guide_hasm import JR_T2, RETURN, checked_ranges, verify_hasm
from retail import ROOT, header, read_directory, read_extent
from retail_match import check_group, function_addresses, link, object_code

DATA_SECTIONS = (".rodata", ".data", ".sdata")


def verify_units(folder, source, version, units, image, base, linked):
    symbols = {}
    ranges = []
    functions = {}
    total = 0
    sdk_bytes = 0
    sdk_functions = 0

    def record(name, address):
        if symbols.setdefault(name, address) != address:
            raise ValueError(f"{name} has conflicting addresses")

    def check(name, start, data):
        end = start + len(data)
        if not (data and base <= start < end <= base + len(image)):
            raise ValueError(f"{name} outside the image")
        if any(start < b and end > a for a, b in ranges):
            raise ValueError(f"{name} overlaps another checked range")
        ranges.append((start, end))
        expected = image[start - base:end - base]
        if data != expected:
            i = next(i for i, pair in enumerate(zip(data, expected)) if pair[0] != pair[1])
            raise ValueError(f"{name} differs at {start + i:#x}")

        if linked is not None:
            linked[start] = data

    for unit, entry in units.items():
        sdk = entry.get("sdk")
        src = Path("src/retail/main/psxsdk") / sdk if sdk else source / f"{unit}.c"
        obj = folder / f"{unit}.o"
        flags = "" if version == "GUIDE" and not sdk else f"-DRETAIL_{version}"
        partial = "groups" in entry
        env = dict(os.environ, FF7D_VERSION="PREVIEWS", FF7D_CPP_FLAGS=flags,
                   FF7D_FUNCTION_SYMBOLS="1" if partial else "0")
        subprocess.run(["tools/scripts/cc.sh", src, obj], env=env, check=True)
        if partial:
            # Sony modules can differ between releases. Use the same function boundaries,
            # relocations and jump-table checks as retail. Only matched bodies enter the image.
            if not sdk or not entry["groups"]:
                raise ValueError(f"{unit}: expected nonempty SDK groups")
            code = object_code(obj, named_calls=True)
            info = {"origin": base, "size": len(image)}
            for group in entry["groups"]:
                for name, value in group["addresses"].items():
                    if not name.startswith("."):
                        record(name, int(value, 16))
                for name, address in function_addresses(group, code[2], info, version).items():
                    record(name, address)
                rows = check_group(obj, code, group, version, image, info, [], on_match=check)
                for name, offset, size in rows:
                    functions[name] = size
                    total += size
                    sdk_bytes += size
                    sdk_functions += 1
            continue
        addresses = {k: int(v, 16) for k, v in entry["addresses"].items()}
        for name, value in addresses.items():
            if not name.startswith("."):
                record(name, value)
        text = link(obj, entry, load_sections=DATA_SECTIONS)
        if len(text) != entry["size"]:
            raise ValueError(f"{src} changed size")
        start = addresses[".text"]
        check(unit, start, text)
        total += len(text)
        names = object_code(obj)[2]
        if sdk:
            sdk_bytes += len(text)
            sdk_functions += len(names)
        # Both jump tables and filenames have pointers that only resolve at link time.
        with obj.with_suffix(".elf").open("rb") as f:
            elf = ELFFile(f)
            # The interrupt and DMA units each have their own static memclr.
            local = {sym.name for sym in elf.get_section_by_name(".symtab").iter_symbols()
                     if sym["st_info"]["bind"] == "STB_LOCAL" and sym["st_info"]["type"] == "STT_FUNC"}
            for name, (offset, size) in names.items():
                key = f"{unit}.{name}" if sdk and name in local else name
                record(key, start + offset)
                functions[key] = size
            for section in DATA_SECTIONS:
                if section not in addresses:
                    continue
                data = elf.get_section_by_name(section)
                if data is None or data["sh_type"] == "SHT_NOBITS" or elf.get_section_by_name(".rel" + section):
                    raise ValueError(f"{unit}: missing or unresolved {section}")
                check(unit + section, addresses[section], data.data())
            for sym in elf.get_section_by_name(".symtab").iter_symbols():
                index = sym["st_shndx"]
                if isinstance(index, int) and sym["st_info"]["bind"] == "STB_GLOBAL":
                    if elf.get_section(index).name in DATA_SECTIONS:
                        record(sym.name, sym["st_value"])
    if not functions or sum(functions.values()) != total:
        raise ValueError("function sizes do not account for the verified code")
    return symbols, functions, sdk_functions, sdk_bytes


def check_snova_code(base, symbols, functions):
    """Require every byte between the dispatch and the end of MagicStart exactly once."""
    cursor = 0x40
    for name in sorted(functions, key=symbols.get):
        offset = symbols[name] - base
        if offset != cursor:
            raise ValueError(f"{name} starts at {offset:#x}, expected Super Nova code at {cursor:#x}")
        cursor += functions[name]
    if cursor != 0xA9B0:
        raise ValueError(f"Super Nova code ends at {cursor:#x}, expected 0xa9b0")


def guide_layout(plan, image, base, linked, assembly):
    """Account for bytes between Guide routines without adding to either code total."""
    layout = plan["text_layout"]
    start, end = int(layout["start"], 16), int(layout["end"], 16)
    if not base <= start < end <= base + len(image):
        raise ValueError("Guide text outside the image")
    ranges = [(a, b) for a, b in checked_ranges(linked) if a < end and b > start]
    # A missing demo can postpone an identity check. Keep its exact range
    # separate so an adjacent hole in the application still fails the build.
    pending = 0
    for name, entry in plan["hasm"].items():
        address = int(entry["start"], 16)
        ranges.append((address, address + entry["size"]))
        if name not in assembly:
            pending += entry["size"]

    def check(address, expected):
        if image[address - base:address - base + len(expected)] != expected:
            raise ValueError(f"Guide text data differs at {address:#x}")
        ranges.append((address, address + len(expected)))

    for unit, (library, stamp) in layout["ps_records"].items():
        entry = plan["units"][unit]
        address = int(entry["addresses"][".text"], 16) + entry["size"]
        check(address, struct.pack("<2sBBI", b"Ps", library, 12, int(stamp, 16)))
    limit = int(plan["hasm"]["DecDCTvlcSize"]["start"], 16) - 4
    check(limit, struct.pack("<I", 0x00FFFFFF))
    data = 8 * len(layout["ps_records"]) + 4
    if startup := plan["hasm"].get("__SN_ENTRY_POINT"):
        table = int(startup["start"], 16) + startup["size"]
        check(table, struct.pack("<I", 0x200000) * 4)
        data += 16

    # Never strip leading or trailing nops from a routine. Mixed gaps and
    # the nine words after DecDCTvlc have explicit boundaries in the map.
    padding = 0
    for key, size in layout["reviewed_zero_fill"].items():
        address = int(key, 16)
        if not (start + 8 <= address < address + size <= end) or size % 4 or address % 4:
            raise ValueError(f"invalid zero fill at {key}")
        if struct.unpack_from("<I", image, address - base - 8)[0] not in (RETURN, JR_T2):
            raise ValueError(f"zero fill at {key} must follow a return and its delay slot")
        check(address, bytes(size))
        padding += size
    cursor = start
    for a, b in sorted(ranges) + [(end, end)]:
        if a < cursor or b > end:
            raise ValueError(f"overlap or range outside Guide text at {a:#x}")
        gap = a - cursor
        if gap in (4, 8, 12) and not any(image[cursor - base:a - base]):
            padding += gap
        elif gap:
            raise ValueError(f"unmapped Guide text at {cursor:#x} ({gap} bytes)")
        cursor = b
    return data, padding, pending


def verify(version, path, *, linked=None):
    guide = version == "GUIDE"
    config = "GUIDE/main" if guide else f"SNOVA/{version}"
    source = Path("src/GUIDE" if guide else "src/retail/magic")
    plan = json.loads((ROOT / "configs" / (config + ".json")).read_text())
    folder = ROOT / "build" / config
    folder.mkdir(exist_ok=True, parents=True)
    with path.open("rb") as f:
        boot, entries = read_directory(f)
        name = boot if guide else "SNOVA/LASBOSS3.BIN"
        data = read_extent(f, *entries[name])
    if hashlib.sha1(data).hexdigest() != plan["sha1"]:
        raise ValueError(f"{name} differs from the reference for {version}")
    if guide:
        base, entry, gp = header(data)
        image = data[0x800:]
    else:
        base, image = 0x801B0000, data
    linked = {} if linked is None else linked
    symbols, functions, sdk_functions, sdk_bytes = verify_units(folder, source, version, plan["units"], image, base, linked)
    if not guide:
        check_snova_code(base, symbols, functions)
    elif gp != symbols["_gp"]:
        raise ValueError("startup and map disagree about gp")
    print(f"{config} {name}: {len(functions) - sdk_functions} functions, "
          f"{sum(functions.values()) - sdk_bytes} linked C bytes match")
    if sdk_bytes:
        print(f"{config} PsyQ: {sdk_functions} functions, {sdk_bytes} linked C bytes match")
    if guide:
        sizes = verify_hasm(plan["hasm"], image, base, symbols, checked_ranges(linked), functions, entry_point=entry)
        print(f"{config} hasm: {len(sizes)} verified SDK procedures, {sum(sizes.values())} bytes outside C")
        pending = len(plan["hasm"]) - len(sizes)
        if pending:
            print(f"{config} hasm: {pending} excluded pending comparison with extracted demos")
        data_size, padding, remaining = guide_layout(plan, image, base, linked, sizes)
        layout = plan["text_layout"]
        print(f"{config} [{layout['start']}, {layout['end']}): {data_size} bytes of embedded data, "
              f"{padding} bytes of zero fill, {remaining} bytes unverified")
    return symbols, functions, entries


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("versions", nargs="*", help="GUIDE for Disc 4, retail profile names for Disc 3")
    args = parser.parse_args()
    paths = images(ROOT / "disc")
    versions = args.versions or ["GUIDE", *(p.stem for p in sorted((ROOT / "configs/SNOVA").glob("*.json")))]
    for version in versions:
        number = 4 if version == "GUIDE" else 3
        if (version, number) not in paths:
            parser.error(f"need {version} Disc {number}")
        verify(version, paths[version, number])


if __name__ == "__main__":
    main()
