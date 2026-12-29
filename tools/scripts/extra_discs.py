"""Fixed-address builds of the Perfect Guide and Super Nova from the later discs."""

import argparse
import hashlib
import json
import os
import subprocess
from pathlib import Path

from elftools.elf.elffile import ELFFile

from disc_compare import images
from guide_hasm import checked_ranges, verify_hasm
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
        sizes = verify_hasm(plan["hasm"], image, base, symbols, checked_ranges(linked), functions)
        print(f"{config} hasm: {len(sizes)} verified Sony procedures, {sum(sizes.values())} bytes outside C")
        pending = len(plan["hasm"]) - len(sizes)
        if pending:
            print(f"{config} hasm: {pending} excluded pending comparison with extracted demos")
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
