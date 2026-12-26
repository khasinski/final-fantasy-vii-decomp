#!/usr/bin/env python3
"""Link a whole module of a retail release and compare it with the file of the game.

retail_match.py compares every file alone, at its address. Here the linker gets the files of a module in their
order and works out all addresses itself, so a file of a wrong size, a missing variable or a name with two
meanings shows. Run it after `retail.py verify`, which leaves the objects and the list of their places:

    tools/scripts/retail_link.py USA main     one module, with everything that is wrong in it
    tools/scripts/retail_link.py USA          all modules, one line for each that differs

Bytes that no source has (Sony's assembly and tables, the header of the executable) are taken from the disc. They
are counted and listed, a link is only as good as this list is short.
"""

import argparse
import hashlib
import json
import subprocess
import sys
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from elftools.elf.elffile import ELFFile
from retail import address_map, cross, named_addresses
from retail_data import known_addresses
from retail_match import effect_externals, module_for

STORED = (".text", ".rodata", ".data", ".sdata")
EMPTY = (".sbss", ".bss")


def number(value):
    return int(value, 16) if isinstance(value, str) else value


def object_file(folder, source, kind):
    """The object which the verified pieces come from."""
    source = Path(source)
    part = {"matches": "units", "assembly": "assembly"}.get(kind, "data")
    name = f"{source.parent.name}_{source.name}.o" if "psxsdk" in source.parts else f"{source.name}.o"
    sub = "retail" if source.parts[1] == "retail" else ""
    parts = dict.fromkeys((part, "units", "data", "assembly"))
    for place in (folder / part / top / module_for(source) / name for part in parts for top in dict.fromkeys((sub, ""))):
        if place.is_file():
            return place
    raise SystemExit(f"no object of {source}, run retail.py verify first")


def weak_names(path):
    with path.open("rb") as f:
        table = ELFFile(f).get_section_by_name(".symtab")
        return {
            s.name for s in table.iter_symbols()
            if s["st_info"]["bind"] == "STB_WEAK" and s["st_shndx"] != "SHN_UNDEF"
        }


def make_local(objects, out):
    """retail_match.py lets cc.sh give static functions weak names. Those of several files are made local again."""
    count = Counter(name for path in objects.values() for name in weak_names(path))
    result = {}
    for source, path in objects.items():
        names = sorted(name for name in weak_names(path) if count[name] > 1)
        result[source] = path
        if names:
            result[source] = copy = out / "objects" / "_".join(path.parts[2:])
            copy.parent.mkdir(exist_ok=True)
            options = [f"--localize-symbol={name}" for name in names]
            subprocess.run([cross() + "objcopy", *options, path, copy], check=True)
    return result


def read_object(path):
    """Sizes of the sections, defined global names, common variables and undefined names."""
    with path.open("rb") as f:
        elf = ELFFile(f)
        sizes = {s.name: s["sh_size"] for s in elf.iter_sections() if s.name in STORED + EMPTY}
        defined, common, undefined = {}, {}, set()
        for sym in elf.get_section_by_name(".symtab").iter_symbols():
            if not sym.name or sym["st_info"]["bind"] == "STB_LOCAL":
                continue
            where = sym["st_shndx"]
            if where == "SHN_UNDEF":
                undefined.add(sym.name)
            elif where == "SHN_COMMON":
                common[sym.name] = sym["st_size"]
            elif isinstance(where, int):
                defined[sym.name] = (elf.get_section(where).name, sym["st_value"])
    return sizes, defined, common, undefined


def runs_of(matched, module, origin):
    """Neighbouring pieces of one section of one source, by address."""
    pieces = []
    for kind in ("matches", "assembly", "data", "assets", "buffers"):
        for row in matched.get(kind, []):
            if row["module"] == module:
                start = origin + int(row["offset"], 16)
                section = row.get("section", ".text")
                pieces.append((start, start + row["bytes"], section, row["source"], kind))
    runs = []
    for start, end, section, source, kind in sorted(pieces):
        last = runs[-1] if runs else None
        if last and (last["section"], last["source"]) == (section, source):
            last["end"] = max(last["end"], end)
        else:
            runs.append(dict(start=start, end=end, section=section, source=source, kind=kind))
    return runs


def units_of(plan, module):
    units = [(Path(s), u) for s, u in plan["units"].items() if module_for(Path(s)) == module]
    effects = plan.get("effects", {}).get(module, {})
    return units + [(Path("src/retail/magic") / f"{name}.c", u) for name, u in effects.items()]


def names_of(plan, module):
    """Addresses of the names in the code of a module, and those with several."""
    values = {}
    tables = units_of(plan, module)
    tables += [(Path(s), u) for s, u in plan["assembly"].items() if module_for(Path(s)) == module]
    for source, unit in tables:
        for name, value in named_addresses(unit):
            values.setdefault(name, {})[number(value)] = str(source)
    for source, groups in plan["data"].items():
        if module_for(Path(source)) == module:
            for group in groups:
                for name, value in group["symbols"].items():
                    if name[0] != ".":
                        values.setdefault(name, {})[number(value)] = source
    return values


def finish(result, image, alignment):
    """The linked bytes as the file of the game has them, and what was done to them.

    Sony's assembler left garbage in the alignment behind a variable, other bytes in each release. retail_data.py
    finds these places, here they are filled where the linked bytes are zero. And some files, like BATTLE.X, end
    before their last zeros, so zeros behind the end of the file are cut off, but nothing else.
    """
    result, notes = bytearray(result), []
    garbage = 0
    for row in alignment:
        start = int(row["offset"], 16)
        end = start + row["bytes"]
        if end <= len(result) and not any(result[start:end]) and any(image[start:end]):
            result[start:end] = image[start:end]
            garbage += row["bytes"]
    if garbage:
        notes.append(f"{garbage} bytes of garbage behind variables are from the disc too")
    if len(result) > len(image) and not any(result[len(image):]):
        notes.append(f"the file ends before the last {len(result) - len(image)} bytes, which are zeros")
        del result[len(image):]
    return bytes(result), notes


def link_all(version, jobs):
    modules = json.loads((Path("build") / version / "disc.json").read_text())["modules"]
    command = [sys.executable, __file__, version]
    with ThreadPoolExecutor(jobs) as pool:
        runs = pool.map(lambda m: subprocess.run([*command, m], capture_output=True, text=True, check=False), modules)
        failed = [(module, run) for module, run in zip(modules, runs) if run.returncode]
    for module, run in failed:
        reason = [line for line in (run.stdout + run.stderr).splitlines() if line.startswith((" ", "DIFF")) or "Error" in line]
        print(f"{version} {module}: {reason[0].strip() if reason else 'failed'}")
    print(f"{version}: {len(modules) - len(failed)} of {len(modules)} modules link to the file of the game")
    return bool(failed)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("version")
    parser.add_argument("module", nargs="?")
    parser.add_argument("-j", "--jobs", type=int, default=8)
    args = parser.parse_args()
    return link_module(args.version, args.module) if args.module else link_all(args.version, args.jobs)


def link_module(version, module):
    folder = Path("build") / version
    matched = json.loads((folder / "matched.json").read_text())
    plan = json.loads(address_map(version).read_text())
    modules = json.loads((folder / "disc.json").read_text())["modules"]
    info = modules[module]
    image = Path(info["path"]).read_bytes()
    origin, size = number(info["origin"]), info["size"]
    out = folder / "link" / module
    out.mkdir(parents=True, exist_ok=True)

    runs = runs_of(matched, module, origin)
    for run in runs:
        if run["kind"] == "assembly":  # with the padding in front of the first function
            address = plan["assembly"][run["source"]]["addresses"][".text"]
            run["start"] = min(run["start"], number(address))
    objects, problems = {}, []
    paths = {}
    for run in runs:
        if run["source"] not in paths:
            paths[run["source"]] = object_file(folder, run["source"], run["kind"])
    for source, path in make_local(paths, out).items():
        objects[source] = (path, *read_object(path))
    # Jump tables are compared with the code that uses them, the map has only their address.
    present = {(run["source"], run["section"]) for run in runs}
    for source, unit in units_of(plan, module):
        for name in STORED:
            address = unit.get("addresses", {}).get(name)
            length = objects[str(source)][1].get(name, 0) if str(source) in objects else 0
            if address and length and (str(source), name) not in present:
                start = number(address)
                runs.append(dict(start=start, end=start + length, section=name, source=str(source), kind="matches"))
    runs.sort(key=lambda run: run["start"])
    used = set()
    layout, gaps, position, odd = [], [], origin, 0
    names = names_of(plan, module)
    for run in runs:
        key = (run["source"], run["section"])
        length = objects[run["source"]][1].get(run["section"], 0)
        if key in used:
            problems.append(f"{run['source']} {run['section']} has a second part at {run['start']:#x}")
            continue
        used.add(key)
        start = (position + 3) & ~3
        padding = image[position - origin:start - origin]
        if any(padding) and run["start"] >= start:  # what was in the memory of the old linker
            layout.append(("bytes", padding))
            odd += len(padding)
        if run["start"] > start:
            gaps.append((start, run["start"]))
            layout.append(("gap", start))
        elif run["start"] < start:
            problems.append(f"{run['source']} {run['section']} should be at {run['start']:#x}, the files before it end at {position:#x}")
        # The file of the game can end before the last contents do, if only zeros are missing.
        if length != run["end"] - run["start"] and not (run is runs[-1] and run["end"] == origin + size):
            problems.append(f"{run['source']} {run['section']} has {length} bytes, {run['end'] - run['start']} are compared")
        layout.append(("file", run["source"], run["section"]))
        position = run["start"] + length
    if position < origin + size:
        start = min((position + 3) & ~3, origin + size)
        padding = image[position - origin:start - origin]
        layout.append(("bytes", padding))
        odd += len(padding) if any(padding) else 0
        position = start
        if position < origin + size:
            gaps.append((position, origin + size))

    # Variables without contents. Their files stand in the map, the rest of the memory has only names.
    empty = []
    for source, unit in plan["units"].items():
        if module_for(Path(source)) != module or source not in objects:
            continue
        for name in EMPTY:
            length = objects[source][1].get(name, 0)
            if length and name in unit.get("addresses", {}):
                empty.append((number(unit["addresses"][name]), length, source, name))
            elif length:
                problems.append(f"{source} {name}: {length} bytes without a known address")
    empty.sort()

    defined, common, wanted = {}, {}, set()
    for source, (_, sizes, own, shared, missing) in objects.items():
        for name in own:
            defined.setdefault(name, []).append(source)
        for name, length in shared.items():
            common[name] = max(length, common.get(name, 0))
        wanted |= missing
    for name, sources in sorted(defined.items()):
        if len(sources) > 1:
            problems.append(f"{name} is defined in {', '.join(sources)}")

    # Names in the bytes from the disc move with them, the others are fixed addresses.
    # The executable is always there, and all effects are for BATTLE.X.
    around = {"main", "battle"} if module.startswith(("magic_", "bat")) else {"main"}
    origins = {n: number(m["origin"]) for n, m in modules.items()}
    outside = known_addresses(plan, matched["matches"] + matched["assembly"], around - {module}, origins, module_for)
    if module.startswith("magic_"):
        outside = {**effect_externals(plan, matched["matches"], origins["battle"], version=version), **outside}
    labels, fixed, unknown = {}, {}, []
    for name in sorted((wanted | set(common)) - set(defined)):
        places = names.get(name) or ({number(outside[name]): ""} if name in outside else {})
        if len(places) != 1:
            unknown.append(name if not places else f"{name} ({', '.join(map(hex, places))})")
            continue
        address = next(iter(places))
        gap = next((g for g in gaps if g[0] <= address < g[1]), None)
        if gap and any(image[gap[0] - origin:gap[1] - origin]):
            labels.setdefault(gap[0], {})[name] = address - gap[0]
        else:
            fixed[name] = address

    asm = [".set noreorder"]
    for start, end in gaps:
        asm.append(f'.section .gap_{start:x}, "a", @progbits')
        at = start
        for name, offset in sorted(labels.get(start, {}).items(), key=lambda x: x[1]):
            if start + offset > at:
                asm.append(f'.incbin "{info["path"]}", {at - origin}, {start + offset - at}')
                at = start + offset
            asm.append(f".globl {name}\n{name}:")
        asm.append(f'.incbin "{info["path"]}", {at - origin}, {end - at}')
    source, rest = out / "disc.s", out / "disc.o"
    source.write_text("\n".join(asm) + "\n")
    subprocess.run([cross() + "as", "-EL", "-march=r3000", "-G0", "-no-pad-sections", "-o", rest, source], check=True)

    lines = ["SECTIONS {"]
    gp = names.get("_gp") or {v: "" for u in plan["units"].values() for n, v in named_addresses(u) if n == "_gp"}
    if gp:
        lines.append(f"  _gp = {number(next(iter(gp))):#x};")
    lines += [f"  {name} = {address:#x};" for name, address in fixed.items()]
    lines.append(f"  .image {origin:#x} : SUBALIGN(4) {{")
    for item in layout:
        if item[0] == "bytes":
            lines += [f"    BYTE({value})" for value in item[1]]
        elif item[0] == "gap":
            lines.append(f"    {rest}(.gap_{item[1]:x})")
        else:
            lines.append(f"    {objects[item[1]][0]}({item[2]})")
    if gaps and gaps[-1][0] >= position:
        lines.append(f"    {rest}(.gap_{gaps[-1][0]:x})")
    lines.append("  }")
    for i, (address, _, source, name) in enumerate(empty):
        lines.append(f"  .empty_{i} {address:#x} (NOLOAD) : SUBALIGN(4) {{ {objects[source][0]}({name}) }}")
    lines.append("  /DISCARD/ : { *(*) }\n}")
    script, elf, binary = out / "module.ld", out / "module.elf", out / "module.bin"
    script.write_text("\n".join(lines) + "\n")
    files = [str(v[0]) for v in objects.values()] + [str(rest)]
    done = subprocess.run(
        [cross() + "ld", "-EL", "-T", script, "--no-check-sections", "-Map", out / "module.map", "-o", elf, *files],
        capture_output=True, text=True,
    )
    log = [line for line in done.stderr.splitlines() if "warning" not in line]
    stored = sum(end - start for start, end in gaps) + odd
    filled = sum(end - start for start, end in gaps if any(image[start - origin:end - origin])) + odd
    print(f"{version} {module}: {len(objects)} files, {size - stored} of {size} bytes from sources, "
          f"{filled} from the disc, {len(empty)} files with empty variables, {len(fixed)} fixed names")
    for title, rows in (("problems", problems), ("names without an address", unknown), ("linker", log)):
        if rows:
            print(f"{title}: {len(rows)}")
            print("\n".join(f"  {row}" for row in rows[:20]))
    if done.returncode:
        return 1
    subprocess.run([cross() + "objcopy", "-O", "binary", "-j", ".image", elf, binary], check=True)
    alignment = [row for row in matched["alignment"] if row["module"] == module]
    result, notes = finish(binary.read_bytes(), image, alignment)
    binary.write_bytes(result)
    for note in notes:
        print(note)
    if hashlib.sha1(result).hexdigest() == info["sha1"]:
        print(f"{info['sha1']}  OK")
        return 0
    wrong = [i for i in range(min(len(result), size)) if result[i] != image[i]]
    print(f"DIFFERENT: {len(result)} bytes instead of {size}, {len(wrong)} bytes differ")
    shown = {}
    for i in wrong:
        run = next((r for r in runs if r["start"] <= origin + i < r["end"]), None)
        shown.setdefault((run["source"], run["section"]) if run else ("disc", ""), []).append(origin + i)
    for (source, section), at in list(shown.items())[:40]:
        print(f"  {source} {section}: {len(at)} from {at[0]:#x}")
    return 1


if __name__ == "__main__":
    sys.exit(main())
