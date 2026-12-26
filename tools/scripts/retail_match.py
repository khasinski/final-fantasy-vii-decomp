"""Find and independently relink complete translation units and individual C functions.

Discovery infers section placements and external symbol addresses. Checks only use saved
addresses and report the provenance of the map. GNU ld resolves the relocations in both cases.
"""

import hashlib
import io
import json
import os
import re
import struct
import subprocess
import time
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from functools import cache
from pathlib import Path
from tempfile import TemporaryDirectory
from threading import get_ident

from elftools.elf.elffile import ELFFile
from extract_assets import place_assets, write_assets

from retail import BOOT, address_map, cross, effect_units, layout, named_addresses
from retail_data import contradictions, listed, match_extra

CONFIG = Path("configs/retail")
REFERENCE = Path("reference/ff7-decomp")
JR_RA = struct.pack("<I", 0x03E00008)
MIN_FIXED = 24  # bytes besides the addresses that a search needs


def module_for(src):
    """Some retail objects are grouped by subsystem instead of by overlay."""
    if src.is_relative_to(REFERENCE):
        if src.parent.name == "menu":
            return "savemenu" if src.stem == "title" else src.stem
        if src.stem in ("batini", "batres"):
            return src.stem
    if "psxsdk" in src.parts:
        return "main"
    return src.parent.name


def load_module(info):
    """Read a module. BATRES.X ends with the jump of its last function: the empty delay
    slot behind it is not on the disc, but it is zero in memory. See disc_size."""
    data = Path(info["path"]).read_bytes()
    return data + bytes(4) if data[-4:] == JR_RA else data


def disc_size(info, start, size):
    """The part of a range which is really on the disc."""
    return min(start + size, info["size"]) - start


def in_ram(address):
    return 0x80000000 <= address < 0x80200000


def s16(value):
    return ((value + 32768) & 65535) - 32768


def locate(text, relocs, target):
    """Match unrelocated instructions, requiring a unique aligned position."""
    pieces = []
    last = 0
    for off, kind, *_ in sorted(relocs):
        pieces.append(re.escape(text[last:off]))
        if kind not in (4, 5, 6, 7):
            raise ValueError(f"unsupported MIPS relocation {kind}")
        width = 4 if kind == 4 else 2
        pieces.append(b"." * width)
        last = off + width
    pieces.append(re.escape(text[last:]))
    matches = [
        m.start()
        for m in re.finditer(b"(?=" + b"".join(pieces) + b")", target, re.DOTALL)
        if not m.start() % 4
    ]
    if len(matches) != 1:
        raise ValueError(f"{len(matches)} aligned matches")
    return matches[0]


def object_code(obj, *, named_calls=False):
    with obj.open("rb") as f:
        elf = ELFFile(f)
        sym = elf.get_section_by_name(".symtab")
        text = elf.get_section_by_name(".text").data()
        rel = elf.get_section_by_name(".rel.text")
        if not text:
            raise ValueError("no text")
        relocs = []
        for r in rel.iter_relocations() if rel else []:
            idx = r["r_info_sym"]
            symbol = sym.get_symbol(idx)
            section = symbol["st_shndx"]
            local = isinstance(section, int)
            if (
                named_calls
                and local
                and symbol["st_info"]["bind"] == "STB_WEAK"
                and symbol["st_info"]["type"] == "STT_FUNC"
            ):
                local = False
            name = elf.get_section(section).name if local else symbol.name
            relocs.append(
                (
                    r["r_offset"],
                    r["r_info_type"],
                    idx,
                    name,
                    symbol["st_value"] if local else 0,
                )
            )
        text_section = elf.get_section_index(".text")
        functions = {
            s.name: (s["st_value"], s["st_size"])
            for s in sym.iter_symbols()
            if s["st_info"]["type"] == "STT_FUNC"
            and s["st_shndx"] == text_section
            and s["st_size"] > 0
        }
    return text, relocs, functions


def jump_tables(obj):
    """Yield the words of .rodata that lead into a function: (offset in .rodata, offset in .text).

    A word that leads to the start of one is a pointer to it, which is data."""
    with obj.open("rb") as f:
        elf = ELFFile(f)
        rel = elf.get_section_by_name(".rel.rodata")
        if not rel:
            return []
        data = elf.get_section_by_name(".rodata").data()
        sym = elf.get_section_by_name(".symtab")
        text = elf.get_section_index(".text")
        starts = {s["st_value"] for s in sym.iter_symbols()
                  if s["st_shndx"] == text and s["st_info"]["type"] == "STT_FUNC"}
        words = []
        for r in rel.iter_relocations():
            symbol = sym.get_symbol(r["r_info_sym"])
            if symbol["st_shndx"] == text:
                at = r["r_offset"]
                words.append((at, struct.unpack_from("<I", data, at)[0] + symbol["st_value"]))
    return [(at, dest) for at, dest in words if dest not in starts]


def check_jump_tables(tables, spans, addresses, target, origin):
    """The instructions of a switch do not show which case goes where, only its table does."""
    for at, dest in tables:
        if not any(a <= dest < b for a, b in spans):
            continue
        if ".rodata" not in addresses:
            raise ValueError("no address for the jump table")
        place = int(addresses[".rodata"], 16) - origin + at
        word = struct.pack("<I", int(addresses[".text"], 16) + dest)
        if place < 0 or target[place : place + 4] != word:
            raise ValueError(f"jump table differs at {place:#x}")


def fixed_bytes(size, relocs):
    """Bytes that a search compares. Those of the addresses match anything."""
    return size - sum(4 if kind == 4 else 2 for _, kind, *_ in relocs)


def infer_whole(text, relocs, target, origin, gp):
    if fixed_bytes(len(text), relocs) < MIN_FIXED:
        raise ValueError("too few bytes for a search")
    return infer(text, relocs, target, origin, gp)


def infer(text, relocs, target, origin, gp, offset_in_object=0):
    start = locate(text, relocs, target)
    names = {".text": origin + start - offset_in_object}
    hi = {}
    for off, kind, idx, name, offset in relocs:
        a = struct.unpack_from("<I", text, off)[0]
        b = struct.unpack_from("<I", target, start + off)[0]
        if kind == 4:  # R_MIPS_26
            value = 0x80000000 + ((b - a) & 0x3FFFFFF) * 4
        elif kind == 7:  # R_MIPS_GPREL16
            if not gp:
                raise ValueError("unknown gp")
            names["_gp"] = gp
            value = gp + s16(b - a)
        elif kind == 5:  # R_MIPS_HI16
            hi[idx] = a, b
            continue
        else:  # R_MIPS_LO16: low half is sign-extended by addiu or the load/store.
            if idx not in hi:
                raise ValueError("unpaired low relocation")
            src, dst = hi[idx]
            value = (((dst - src) << 16) + s16(b) - s16(a)) & 0xFFFFFFFF
        value -= offset
        if names.setdefault(name, value) != value:
            raise ValueError(f"inconsistent addresses for {name}")
    # An instruction with a constant fits one with an address too
    for name, value in names.items():
        if not in_ram(value):
            raise ValueError(f"{name} would be at {value:#x}, outside RAM")
    return {
        "size": len(text),
        "addresses": {n: hex(v) for n, v in sorted(names.items())},
    }


def infer_beside(code, neighbours, target, info, gp, ranges):
    """Place a whole object directly behind the file in front of it in sources.txt, or in front of the next one.

    Small library functions often have equal instructions, or too few for a search. The linker of Sony kept the
    order of the objects, which leaves one place."""
    text, relocs, _ = code
    before, after = neighbours
    starts = [before[1]] if before else []
    if after:
        starts.append(after[0] - len(text))
    for start in starts:
        try:
            check_range("main", start, len(text), len(target), ranges)
            return infer(text, relocs, target[start : start + len(text)], info["origin"] + start, gp)
        except ValueError:
            continue
    raise ValueError("does not fit beside its neighbours")


def link(obj, entry, output_path=None, *, check_rodata=False):
    """Link the code of an object at the addresses of a map entry and return it.

    Its data is left out, but the sections that the code refers to need their addresses."""
    lines = ["SECTIONS {"]
    for name, value in entry["addresses"].items():
        if name.startswith("."):
            attr = (
                ""
                if name == ".text" or (name == ".rodata" and check_rodata)
                else "(NOLOAD)"
            )
            lines.append(f"  {name} {value} {attr} : SUBALIGN(4) {{ *({name}) }}")
        else:
            lines.append(f"  {name} = {value};")
    lines.append("  /DISCARD/ : { *(*) }\n}")
    output_path = output_path or obj
    output_path.parent.mkdir(parents=True, exist_ok=True)
    ld = output_path.with_suffix(".ld")
    ld.write_text("\n".join(lines) + "\n")
    output = output_path.with_suffix(".elf")
    subprocess.run(
        [
            cross() + "ld",
            "-EL",
            "-T",
            ld,
            "--no-check-sections",
            "-o",
            output,
            obj,
        ],
        check=True,
    )
    with output.open("rb") as f:
        text = ELFFile(f).get_section_by_name(".text")
        if text is None or text["sh_addr"] != int(entry["addresses"][".text"], 16):
            raise ValueError(f"{obj}: no code at the address of the map")
        return text.data()


def demo_asset_modules(sources):
    """Modules whose sources take initializers of the demo. A source of retail may include one of the demo."""
    shared = {"battle", "itemmenu", "namemenu", "savemenu"}
    return shared & {
        module_for(Path(src)) for src in sources if src.startswith(("src/PREVIEWS/", "src/retail/"))
    }


def prepare_demo_assets(sources, version):
    """Provide initializers included by shared C sources without running a demo split."""
    listing = Path("configs/PREVIEWS/assets.txt").read_text().splitlines()
    for module in sorted(demo_asset_modules(sources)):
        rows = [line.split() for line in listing if line.startswith(module + " ")]
        if all(
            (Path("assets/PREVIEWS") / module / (row[4] + ".inc")).exists()
            for row in rows
        ):
            continue
        binary = Path("original/PREVIEWS/overlays") / (module + ".bin")
        if not binary.exists():
            raise RuntimeError(
                f"Missing {binary}. Run make VERSION=PREVIEWS extract overlay-configs first."
            )
        base = layout("PREVIEWS")[module][1]
        write_assets(rows, binary.read_bytes(), base, Path("assets") / version / module)


@cache
def tools_key():
    """Hash of everything besides the source and the flags that decides an object."""
    digest = hashlib.sha256()
    files = [*Path("tools").glob("old-gcc*/cc1"), Path("tools/scripts/maspsx_gp.py")]
    files += Path("tools/maspsx").rglob("*.py")
    files += [f for f in Path("include").rglob("*") if f.suffix in (".inc", ".s")]
    for file in sorted(files):
        digest.update(f"{file}\0".encode() + file.read_bytes())
    digest.update(subprocess.check_output([cross() + "as", "--version"]))
    return digest.hexdigest()


@cache
def headers_by_name(version):
    """All files that an #include can find, by name."""
    names = {}
    for top in ("include", "src", f"assets/{version}", REFERENCE / "include", REFERENCE / "src"):
        for folder, _, files in os.walk(top):
            for name in files:
                names.setdefault(name, []).append(f"{folder}/{name}")
    return {name: sorted(paths) for name, paths in names.items()}


FILE_DIGESTS = {}


def file_digest(path):
    stat = os.stat(path)
    key = (path, stat.st_mtime_ns, stat.st_size)
    if key not in FILE_DIGESTS:
        FILE_DIGESTS[key] = hashlib.sha256(Path(path).read_bytes()).hexdigest()
    return FILE_DIGESTS[key]


def input_state(paths, version):
    """Contents of the inputs, and every file of the same name that could shadow one of them."""
    names = headers_by_name(version)
    return [[p, file_digest(p), names.get(os.path.basename(p), [])] for p in paths]


def object_inputs(obj):
    """The files an object was compiled from, as the preprocessor listed them."""
    words = Path(f"{obj}.d").read_text().replace("\\\n", " ").split("\n", 1)[0]
    return [os.path.relpath(p) for p in words.split(":", 1)[1].split()]


class DirectCache:
    """Finds the object of an unchanged source without starting a preprocessor.

    An entry lists the inputs that the preprocessor reported and their contents. The objects are
    the ones cc.sh would take from its cache, which is keyed by the preprocessed text."""

    def __init__(self, store, src, version, env):
        names = ("FF7D_TOOLS_KEY", "FF7D_VERSION", "FF7D_CPP_FLAGS")
        tools = [file_digest(p) for p in ("tools/scripts/cc.sh", "tools/str.c")]
        text = "\n".join([str(src), version, *(env[n] for n in names), *tools])
        self.version = version
        key = hashlib.sha256(text.encode()).hexdigest()
        self.folder = Path(store) / "direct" / key[:2] / key
        self.inputs = []  # of the object that find returned
        self.name = Path(src).name.encode()

    def find(self):
        for entry in self.folder.glob("*.json"):
            try:
                saved = json.loads(entry.read_text())
                if saved["inputs"] == input_state(
                    [p for p, *_ in saved["inputs"]], self.version
                ):
                    data = entry.with_suffix(".o").read_bytes()
                    # The debug symbols name the source. One entry once held another file.
                    if self.name in data:
                        self.inputs = [p for p, *_ in saved["inputs"]]
                        return data
            except (OSError, ValueError):
                continue
        return None

    def add(self, obj, started):
        paths = object_inputs(obj)
        # An input that changed during the compilation says nothing about the object.
        if any(os.stat(p).st_mtime_ns >= started for p in paths):
            return
        state = json.dumps({"inputs": input_state(paths, self.version)})
        name = hashlib.sha256(state.encode()).hexdigest()[:32]
        self.folder.mkdir(parents=True, exist_ok=True)
        for suffix, data in ((".o", obj.read_bytes()), (".json", state.encode())):
            temporary = self.folder / f"{name}{suffix}.{os.getpid()}.{get_ident()}"
            temporary.write_bytes(data)
            temporary.replace(self.folder / (name + suffix))


def map_symbols(plan, module):
    """Addresses of the names in the matched code of a module, if the code agrees on them."""
    values = {}
    units = [u for source, u in plan["units"].items() if module_for(Path(source)) == module]
    units += plan.get("effects", {}).get(module, {}).values()
    for unit in units:
        for name, value in named_addresses(unit):
            values.setdefault(name, set()).add(int(value, 16))
    return {name: next(iter(v)) for name, v in values.items() if len(v) == 1}


@cache
def reviewed_plan(version):
    path = address_map(version)
    return json.loads(path.read_text()) if path.exists() else {"units": {}}


@cache
def asset_list():
    path = CONFIG / "assets.txt"
    return tuple(path.read_text().splitlines()) if path.exists() else ()


def retail_assets(version, module, info, target, plan):
    """The rows of configs/retail/assets.txt for a module with their addresses, and the names without one."""
    lines = [line for line in asset_list() if line.startswith(module + " ")]
    if not lines:
        return [], []
    symbols = map_symbols(plan or reviewed_plan(version), module)
    return place_assets(lines, version, module, symbols, target, info["origin"])


WRITTEN = {}


def prepare_retail_assets(version, module, info, target, plan):
    """Extract the content of a module that its sources include."""
    rows, missing = retail_assets(version, module, info, target, plan)
    if WRITTEN.get((version, module)) == (rows, missing):
        return
    folder = Path("assets") / version / module
    if rows:
        write_assets(rows, target, info["origin"], folder)
    for name in missing:  # one of an earlier run may come from another place
        (folder / f"{name}.inc").unlink(missing_ok=True)
    WRITTEN[version, module] = rows, missing


def missing_assets(version, module):
    """Names in the list whose place the matched code does not tell, for a message."""
    return WRITTEN.get((version, module), ([], []))[1]


def effect_assets(listing, module, version):
    """Rows of the demo's asset list with the addresses of a retail version."""
    rows = [line.split() for line in listing if line.startswith(module + " ")]
    # The code of choco0 is 32 bytes longer in the demo and in the Japanese original than in the
    # later releases, so everything behind it moved. No other shared effect changed its size.
    if module == "magic_choco0" and version != "JP":
        for row in rows:
            row[1] = hex(int(row[1], 16) - 32)
    return rows


def cache_enabled():
    return bool(os.environ.get("FF7D_OBJ_CACHE", "build/objcache"))


def compile_unit(src, version, folder, info, target, plan=None, refresh=False):
    """Compile a source. The plan tells where its assets are, without one the reviewed map does."""
    cpp = f"-Iassets/{version}"
    if src.is_relative_to(REFERENCE):
        # Skip the upstream assembly stubs. Only locally compiled C is eligible.
        if not src.is_file():
            raise RuntimeError(
                f"Missing {src}. See README for the pinned reference checkout."
            )
        folder = folder / "reference"
        cpp = f"-DSKIP_ASM=1 -I{REFERENCE}/include -I{REFERENCE}/include/psxsdk"
    elif src.parts[1] == "retail":
        folder = folder / "retail"
        cpp += f" -DRETAIL_{version}"
    if not src.is_file():
        raise RuntimeError(f"{src} does not exist. If the map of {version} still names it, run discover.")
    module = module_for(src)
    obj_name = f"{src.parent.name}_{src.name}.o" if "psxsdk" in src.parts else f"{src.name}.o"
    obj = folder / module / obj_name
    if module.startswith("magic_"):
        listing = Path("configs/PREVIEWS/assets.txt").read_text().splitlines()
        rows = effect_assets(listing, module, version)
        write_assets(rows, target, info["origin"], Path("assets") / version / module)
    prepare_retail_assets(version, module, info, target, plan)
    env = dict(
        os.environ,
        FF7D_VERSION="PREVIEWS",
        FF7D_CPP_FLAGS=cpp,
        FF7D_FUNCTION_SYMBOLS="1",
        FF7D_TOOLS_KEY=tools_key(),
    )
    # Most objects are the same in every release. FF7D_OBJ_CACHE= turns this off.
    env.setdefault("FF7D_OBJ_CACHE", "build/objcache")
    obj.parent.mkdir(parents=True, exist_ok=True)
    direct = None
    if env["FF7D_OBJ_CACHE"]:
        direct = DirectCache(env["FF7D_OBJ_CACHE"], src, version, env)
        if not refresh and (data := direct.find()) is not None:
            obj.write_bytes(data)
            Path(f"{obj}.d").write_text(f"{obj}: {' '.join(direct.inputs)}\n")
            return obj
        if refresh:
            env["FF7D_OBJ_CACHE_REFRESH"] = "1"
    started = time.time_ns()
    # Another run in this worktree may compile the same file, so each works in a folder of its own.
    with TemporaryDirectory(dir=obj.parent, prefix=".cc-") as private:
        fresh = Path(private) / obj.name
        with obj.with_suffix(".log").open("wb") as log:
            proc = subprocess.run(
                ["tools/scripts/cc.sh", src, fresh], check=False, env=env, stderr=log
            )
            if proc.returncode:
                unknown = missing_assets(version, module)
                hint = f" ({module}: no matched code leads to {', '.join(unknown)})" if unknown else ""
                raise RuntimeError(f"compiler failed for {src}, see {log.name}{hint}")
        if direct:
            direct.add(fresh, started)
        fresh.replace(obj)
        Path(f"{fresh}.d").replace(f"{obj}.d")
    return obj


def recompile_if_cached(src, obj, version, folder, info, target, plan=None):
    """Recompile once without reading either cache layer; return True if the object changed."""
    if not cache_enabled():
        return False
    old = obj.read_bytes()
    compile_unit(src, version, folder / "units", info, target, plan, refresh=True)
    if obj.read_bytes() == old:
        return False
    print(f"WARNING: {src}: cached object differed from fresh compile; replaced cache entry and retrying")
    return True


def compile_ahead(plan, discover, sources, version, folder, modules):
    """Fill the object cache in FF7D_JOBS threads. What fails here is reported by its own turn."""
    if not os.environ.get("FF7D_OBJ_CACHE", "build/objcache"):
        return
    units = [(module_for(Path(s)), Path(s)) for s in sources]
    effects = effect_units() if discover else plan.get("effects", {})
    for module, names in effects.items():
        units += [(module, Path("src/retail/magic") / f"{n}.c") for n in names]
    data = listed("data.txt") if discover else plan.get("data", {})
    units += [(module_for(Path(s)), Path(s)) for s in data]
    groups, seen = {}, set()
    for module, src in units:
        if module in modules and src not in seen:
            seen.add(src)
            # Units of one effect write the same assets, so they stay in one thread.
            own = module if src.parts[1:3] != ("retail", "magic") else str(src)
            groups.setdefault(own, []).append((modules[module], src))

    def work(group):
        for info, src in group:
            try:
                compile_unit(
                    src, version, folder / "units", info, Path(info["path"]).read_bytes()
                )
            except (OSError, RuntimeError, ValueError):
                pass

    with ThreadPoolExecutor(int(os.environ.get("FF7D_JOBS", 3))) as pool:
        list(pool.map(work, groups.values()))


def check_range(module, start, size, limit, ranges):
    end = start + size
    if (
        start < (0x800 if module == "main" else 0)
        or end > limit
        or size <= 0
        or start % 4
        or size % 4
    ):
        raise ValueError(f"invalid {module} code range at {start:#x}")
    if any(start < b and end > a for a, b in ranges):
        raise ValueError(f"overlapping {module} code at {start:#x}")


def find_groups(code, target, info, gp, module, occupied, tables=()):
    """Use unique, aligned functions. Group only compatible placements of a .o."""
    text, relocs, functions = code
    groups = []
    claimed = list(occupied)
    for name, (off, size) in sorted(functions.items(), key=lambda item: item[1]):
        if size < 32 or off % 4 or off + size > len(text):
            continue
        local = [(p - off, *r) for p, *r in relocs if off <= p < off + size]
        if fixed_bytes(size, local) < MIN_FIXED:
            continue
        try:
            entry = infer(
                text[off : off + size], local, target, info["origin"], gp, off
            )
            addrs = entry["addresses"]
            start = int(addrs[".text"], 16) + off - info["origin"]
            check_range(module, start, size, len(target), claimed)
            check_jump_tables(
                tables, [(off, off + size)], addrs, target, info["origin"]
            )
        except ValueError:
            continue
        for group in groups:
            if all(group["addresses"].get(k, v) == v for k, v in addrs.items()):
                break
        else:
            group = {"addresses": {}, "functions": {}}
            groups.append(group)
        group["addresses"].update(addrs)
        group["functions"][name] = [off, size]
        claimed.append((start, start + size))
    add_enclosed(groups, code, target, info, gp, module, claimed, tables)
    return groups


def add_enclosed(groups, code, target, info, gp, module, claimed, tables):
    """Add functions too short or too similar for a search of their own. Matched neighbours
    on both sides, with the same placement as in the object, leave only one position."""
    text, relocs, functions = code
    ordered = sorted((off, size, name) for name, (off, size) in functions.items())
    for group in groups:
        members = group["functions"]
        run = None  # functions since the last matched one, without a hole
        end = 0
        for off, size, name in ordered:
            if off != end:
                run = None
            end = off + size
            if name not in members:
                if run is not None:
                    run.append((off, size, name))
                continue
            for item in run or ():
                add_function(group, item, code, target, info, gp, module, claimed, tables)
            run = []


def add_function(group, item, code, target, info, gp, module, claimed, tables):
    text, relocs, _ = code
    off, size, name = item
    local = [(p - off, *r) for p, *r in relocs if off <= p < off + size]
    start = int(group["addresses"][".text"], 16) + off - info["origin"]
    try:
        check_range(module, start, size, len(target), claimed)
        addrs = infer(
            text[off : off + size],
            local,
            target[start : start + size],
            info["origin"] + start,
            gp,
            off,
        )["addresses"]
        check_jump_tables(
            tables, [(off, off + size)], addrs, target, info["origin"]
        )
    except ValueError:
        return
    if all(group["addresses"].get(k, v) == v for k, v in addrs.items()):
        group["addresses"].update(addrs)
        group["functions"][name] = [off, size]
        claimed.append((start, start + size))


def select_relocations(data, spans):
    """Keep the original ELF .text, symbols and addends. Remove only relocation
    records for unrelated functions, which may have no counterpart in this build.
    The input is an assembler-produced little-endian ELF32 relocatable object.
    """
    elf = ELFFile(io.BytesIO(data))
    if elf.elfclass != 32 or not elf.little_endian or elf["e_type"] != "ET_REL":
        raise ValueError("expected little-endian ELF32 relocatable object")
    rel = elf.get_section_by_name(".rel.text")
    if rel is None:
        return data
    stride = rel["sh_entsize"]
    pos = rel["sh_offset"]
    kept = bytearray()
    for i, record in enumerate(rel.iter_relocations()):
        if any(a <= record["r_offset"] < b for a, b in spans):
            kept += data[pos + i * stride : pos + (i + 1) * stride]
    out = bytearray(data)
    out[pos : pos + len(kept)] = kept
    hdr = elf["e_shoff"] + elf.get_section_index(".rel.text") * elf["e_shentsize"]
    struct.pack_into("<I", out, hdr + 20, len(kept))  # Elf32_Shdr.sh_size
    return out


def function_addresses(group, functions, info, module):
    """Combine the addresses of selected bodies and named calls in the same object."""
    base = int(group["addresses"][".text"], 16)
    addresses = {name: base + off for name, (off, _) in group["functions"].items()}
    for name, value in group["addresses"].items():
        if name not in functions:
            continue
        address = int(value, 16)
        offset = address - info["origin"]
        if (
            offset % 4
            or offset < (0x800 if module == "main" else 0)
            or offset >= info["size"]
        ):
            raise ValueError(f"{name}: call outside {module}")
        if addresses.setdefault(name, address) != address:
            raise ValueError(f"{name}: call disagrees with linked definition")
    return addresses


def check_group(obj, code, group, module, target, info, occupied):
    text, relocs, functions = code
    spans = []
    rows = []
    checked = list(occupied)
    base = int(group["addresses"][".text"], 16) - info["origin"]
    for name, (off, size) in group["functions"].items():
        if functions.get(name) != (off, size) or off + size > len(text):
            raise ValueError(f"{name}: compiled function has changed boundaries")
        start = base + off
        check_range(module, start, size, len(target), checked)
        checked.append((start, start + size))
        rows.append((name, start, size))
        spans.append((off, off + size))
    if not spans:
        raise ValueError("empty function group")
    for pos, kind, _, symbol, _ in relocs:
        if not any(a <= pos < b for a, b in spans):
            continue
        if symbol not in group["addresses"] or (
            kind == 7 and "_gp" not in group["addresses"]
        ):
            raise ValueError(f"missing relocation target {symbol}")
    check_jump_tables(
        jump_tables(obj), spans, group["addresses"], target, info["origin"]
    )
    with TemporaryDirectory(dir=obj.parent) as tmp:
        partial = Path(tmp) / obj.name
        partial.write_bytes(select_relocations(obj.read_bytes(), spans))
        actual = link(partial, group)
    for (name, start, size), (a, b) in zip(rows, spans):
        if actual[a:b] != target[start : start + size]:
            raise ValueError(f"{name}: linked function differs at {module}+{start:#x}")
    return rows


def effect_externals(plan, linked=(), battle_origin=None, *, version=None):
    """Reuse only unambiguous addresses from independently linked game code."""
    values = {}
    if version is not None:
        # Independent EXE and assembly proofs in test_retail_externals.py.
        approved = json.loads((CONFIG / "externals.json").read_text())[version]
        values = {name: {addr} for name, addr in approved.items()}
    for unit in plan["units"].values():
        for name, value in named_addresses(unit):
            values.setdefault(name, set()).add(value)
    # A fully linked BATTLE unit can resolve internal calls without a named
    # relocation. JP's battle_popup.c exposes BattleModelScaleTick this way.
    if battle_origin is not None:
        for row in linked:
            if row["module"] != "battle":
                continue
            start = battle_origin + int(row["offset"], 16)
            if "function" in row:
                values.setdefault(row["function"], set()).add(hex(start))
            for name, (offset, _) in row.get("symbols", {}).items():
                values.setdefault(name, set()).add(hex(start + offset))
    return {name: next(iter(v)) for name, v in values.items() if len(v) == 1}


def constant_pointers(obj):
    """Pointers in the constants of an object to variables of other units: (offset in .rodata, name, addend)."""
    with obj.open("rb") as f:
        elf = ELFFile(f)
        rel = elf.get_section_by_name(".rel.rodata")
        if not rel:
            return []
        data = elf.get_section_by_name(".rodata").data()
        sym = elf.get_section_by_name(".symtab")
        found = []
        for r in rel.iter_relocations():
            symbol = sym.get_symbol(r["r_info_sym"])
            if symbol["st_shndx"] == "SHN_UNDEF":
                at = r["r_offset"]
                found.append((at, symbol.name, struct.unpack_from("<I", data, at)[0]))
    return found


def add_constant_pointers(pointers, addresses, target, origin):
    """Give the addresses that no instruction of the unit shows, only the constants in the target."""
    for at, name, addend in pointers:
        if name in addresses or not effect_local(name):
            continue
        if ".rodata" not in addresses:
            raise ValueError(f"no address for the constants with {name}")
        place = int(addresses[".rodata"], 16) - origin + at
        if not 0 <= place <= len(target) - 4:
            raise ValueError(f"constants with {name} outside the overlay")
        addresses[name] = hex((struct.unpack_from("<I", target, place)[0] - addend) & 0xFFFFFFFF)


def effect_local(name):
    # MagicAnimationRegister lives in BATTLE, shared by every overlay.
    if name == "MagicAnimationRegister":
        return False
    return name in (".text", ".rodata") or name.startswith(("g_Magic", "Magic"))


def effect_addresses(relocs, common, local):
    # A MAGIC overlay replaces the previous one at the same address. Its own
    # buffers move, but its calls into the engine and SDK must stay fixed.
    required = {name for _, _, _, name, _ in relocs}
    private = {name for name in required if effect_local(name)}
    if set(local) != private | {".text"}:
        raise ValueError("unexpected overlay-local symbols")
    missing = required - private - common.keys()
    if missing:
        raise ValueError(f"unresolved shared symbols: {sorted(missing)}")
    return {**local, **{name: common[name] for name in sorted(required - private)}}


def check_effect_symbols(definitions, local, functions):
    """Cross-check calls, callbacks and globals between units in this overlay."""
    base = int(local[".text"], 16)
    for symbol, value in local.items():
        if not symbol.startswith("."):
            address = int(value, 16)
            if definitions.setdefault(symbol, address) != address:
                raise ValueError(f"{symbol}: inconsistent effect address")
    for symbol, (offset, _) in functions.items():
        if definitions.setdefault(symbol, base + offset) != base + offset:
            raise ValueError(f"{symbol}: effect call disagrees with definition")


def check_sprite_animation(local, target, origin):
    """Cross-check the frame limit against the sprite's on-disc animation pointer."""
    for desc in (
        "g_MagicImpact",
        "g_MagicImpactExact",
        "g_MagicBattleImpact",
        "g_MagicDrift",
    ):
        if desc not in local:
            continue
        offset = int(local[desc], 16) - origin
        if offset < 0 or offset + 12 > len(target):
            raise ValueError(f"{desc}: descriptor outside overlay")
        frames = struct.unpack_from("<I", target, offset)[0]
        if frames < origin or frames + 8 > origin + len(target):
            raise ValueError(f"{desc}: animation header outside overlay")
        # Drift addresses SpriteAnim itself. Impact references frameCount at +4.
        if desc == "g_MagicDrift":
            expected = int(local[desc + "Frames"], 16)
        else:
            expected = int(local[desc + "FrameCount"], 16) - 4
        if expected != frames:
            raise ValueError(f"{desc}: frame limit disagrees with animation pointer")


def link_effect(module, compiled, entry, common, info, target, ranges, output):
    """Link one unit of an effect at the addresses of its entry and compare it, with its jump tables."""
    obj, (text, relocs, _) = compiled
    pointers = [(at, 2, 0, name, 0) for at, name, _ in constant_pointers(obj)]
    addresses = effect_addresses(relocs + pointers, common, entry["addresses"])
    check_sprite_animation(entry["addresses"], target, info["origin"])
    for symbol, value in entry["addresses"].items():
        if symbol.startswith("Magic"):
            check_range(module, int(value, 16) - info["origin"], 4, len(target), [])
        if not in_ram(int(value, 16)):
            raise ValueError(f"{symbol} outside RAM")
    start = int(addresses[".text"], 16) - info["origin"]
    size = entry["size"]
    check_range(module, start, size, len(target), ranges)
    linked = link(obj, {"addresses": addresses}, output, check_rodata=True)
    if size != len(text) or linked != target[start : start + size]:
        raise ValueError(f"linked effect differs at {start:#x}")
    # The camera dispatcher uses two adjacent jump tables. Check the
    # linked destinations too, without counting the tables as code.
    if ".rodata" in addresses:
        with output.with_suffix(".elf").open("rb") as f:
            section = ELFFile(f).get_section_by_name(".rodata")
            offset = section["sh_addr"] - info["origin"]
            table = section.data()
        check_range(module, offset, len(table), len(target), ranges + [(start, start + size)])
        if table != target[offset : offset + len(table)]:
            raise ValueError("jump tables differ")
    return start


def match_effects(version, manifest, plan, discover, folder, occupied, totals, results):
    """Compile each shared source once, then link it separately for each file."""
    common = effect_externals(
        plan,
        results,
        manifest["modules"].get("battle", {}).get("origin"),
        version=version,
    )
    objects = {}
    catalog = effect_units()
    saved = plan.setdefault("effects", {})
    for module, units in (catalog if discover else saved).items():
        info = manifest["modules"].get(module)
        if discover and not info:
            continue
        if not info or module not in catalog:
            raise ValueError(f"{module}: missing effect overlay")
        target = Path(info["path"]).read_bytes()
        sha = hashlib.sha1(target).hexdigest()
        if sha != info["sha1"] or (not discover and plan["modules"][module] != sha):
            raise ValueError(f"{module}: effect SHA-1 mismatch")
        ranges = occupied.setdefault(module, [])
        definitions = {}
        for name in units:
            if name not in catalog[module]:
                raise ValueError(f"{module}: unlisted effect unit {name}")
            src = Path("src/retail/magic") / (name + ".c")
            if name not in objects:
                obj = compile_unit(src, version, folder / "units", info, target)
                objects[name] = obj, object_code(obj)
            obj, (text, relocs, functions) = objects[name]
            if discover:
                try:
                    candidate = infer_whole(
                        text, relocs, target, info["origin"], manifest["gp"]
                    )
                except ValueError:
                    continue
                entry = {
                    "size": len(text),
                    "addresses": {
                        k: v
                        for k, v in candidate["addresses"].items()
                        if effect_local(k)
                    },
                }
            else:
                entry = units[name]
            output = folder / "effects" / module / obj.name
            for attempt in range(2):
                try:
                    if discover:
                        add_constant_pointers(constant_pointers(obj), entry["addresses"], target, info["origin"])
                    start = link_effect(module, objects[name], entry, common, info, target, ranges, output)
                    check_effect_symbols(definitions, entry["addresses"], functions)
                    break
                except ValueError as exc:
                    if (
                        not discover
                        and attempt == 0
                        and recompile_if_cached(src, obj, version, folder, info, target)
                    ):
                        objects[name] = obj, object_code(obj)
                        obj, (text, relocs, functions) = objects[name]
                        continue
                    raise ValueError(f"{module}/{name}: {exc}") from exc
            size = entry["size"]
            ranges.append((start, start + size))
            if discover:
                saved.setdefault(module, {})[name] = entry
                plan["modules"][module] = sha
            totals[module] += size
            results.append(
                {
                    "source": str(src),
                    "module": module,
                    "offset": hex(start),
                    "bytes": size,
                    "symbols": functions,
                }
            )


def listed_files():
    """Everything that the lists name, by the part of a map that holds it."""
    return {
        "units": [str(src) for src in listed("sources.txt")],
        "assembly": [str(src) for src in listed("assembly.txt")],
        "data": [str(src) for src in listed("data.txt")],
        "effects": [f"{m}/{unit}" for m, units in effect_units().items() for unit in units],
    }


def saved_plans():
    maps = {address_map(version) for version in BOOT}
    return [json.loads(path.read_text()) for path in sorted(maps) if path.exists()]


def not_in_maps(files, plans):
    """Listed files that no release has in its map. verify would pass over them without a word."""
    known = {part: set() for part in files}
    for plan in plans:
        for part in files:
            known[part].update(
                (f"{m}/{unit}" for m, units in plan.get(part, {}).items() for unit in units)
                if part == "effects"
                else plan.get(part, {})
            )
    missing = {part: [n for n in names if n not in known[part]] for part, names in files.items()}
    return {part: names for part, names in missing.items() if names}


def place_beside(pending, sources, plan, manifest, occupied, totals, results):
    """Whole objects of the libraries that the search did not find. Repeated, because each one can lead to the next."""
    info = manifest["modules"]["main"]
    target = load_module(info)
    spans = {}
    for source, entry in plan["units"].items():
        if "psxsdk" in Path(source).parts:
            start = int(entry["addresses"][".text"], 16) - info["origin"]
            spans[source] = start, start + entry["size"]
    ranges = occupied.setdefault("main", [])
    order = [source for source in sources if "psxsdk" in Path(source).parts]
    found = True
    while found:
        found = False
        for item in list(pending):
            source, obj, _ = item
            if source not in order:
                continue
            i = order.index(source)
            neighbours = [
                spans.get(order[k]) if 0 <= k < len(order) else None for k in (i - 1, i + 1)
            ]
            code = object_code(obj)
            try:
                entry = infer_beside(code, neighbours, target, info, manifest["gp"], ranges)
                start = int(entry["addresses"][".text"], 16) - info["origin"]
                size = entry["size"]
                if link(obj, entry) != target[start : start + size]:
                    continue
                check_jump_tables(
                    jump_tables(obj), [(0, size)], entry["addresses"], target, info["origin"]
                )
            except ValueError:
                continue
            pending.remove(item)
            found = True
            spans[source] = start, start + size
            ranges.append(spans[source])
            plan["units"][source] = entry
            totals["main"] += size
            results.append(matched_file(source, "main", start, size, code[2], size))


def matched_file(source, module, start, length, functions, size):
    """Index symbols within a full match for source navigation. Count the bytes once."""
    return {
        "source": source,
        "module": module,
        "offset": hex(start),
        "bytes": length,
        "symbols": {
            name: [off, n]
            for name, (off, n) in sorted(functions.items(), key=lambda item: item[1])
            if off + n <= size
        },
    }


def run(version, manifest, action):
    folder = Path("build") / version
    reviewed = address_map(version)
    candidate = folder / "candidate.json"
    discover_mode = action == "discover"
    output = folder / ("discovery.json" if discover_mode else "matched.json")
    output.unlink(missing_ok=True)
    if discover_mode:
        plan = {"exe": manifest["sha1"], "modules": {}, "units": {}}
        sources = [str(src) for src in listed("sources.txt")]
    else:
        path = reviewed
        if not path.exists():
            raise ValueError(
                f"missing reviewed map {reviewed}, run make VERSION={version} discover and review the candidate"
            )
        plan = json.loads(path.read_text())
        if plan["exe"] != manifest["sha1"]:
            raise ValueError(f"{path}: wrong executable revision")
        print(f"Address map: {path}")
        sources = plan["units"]
        for part, names in not_in_maps(listed_files(), saved_plans()).items():
            more = f" and {len(names) - 20} more" if len(names) > 20 else ""
            print(
                f"Not checked, {len(names)} files of {part} are in no map:"
                f" {', '.join(names[:20])}{more}. Run discover if they are new."
            )
    prepare_demo_assets(sources, version)
    compile_ahead(
        plan, discover_mode, sources, version, folder, manifest["modules"]
    )
    totals = Counter()
    occupied = {}
    results = []
    pending = []
    for source in sources:
        src = Path(source)
        module = module_for(src)
        info = manifest["modules"].get(module)
        if not info:
            if discover_mode:
                continue
            raise ValueError(f"{module}: module absent from disc")
        sha = hashlib.sha1(Path(info["path"]).read_bytes()).hexdigest()
        target = load_module(info)
        if sha != info["sha1"] or (
            not discover_mode and plan["modules"][module] != sha
        ):
            raise ValueError(f"{module}: module SHA-1 mismatch")
        obj = compile_unit(src, version, folder / "units", info, target, plan)
        ranges = occupied.setdefault(module, [])
        matched = False
        for attempt in range(2):
            try:
                if discover_mode:
                    code = object_code(obj)
                    entry = infer_whole(
                        *code[:2], target, info["origin"], manifest["gp"]
                    )
                else:
                    entry = plan["units"][source]
                if "groups" in entry:
                    pending.append((source, obj, entry))
                    break
                start = int(entry["addresses"][".text"], 16) - info["origin"]
                size = entry["size"]
                check_range(module, start, size, len(target), ranges)
                actual = link(obj, entry)
                if actual != target[start : start + size]:
                    raise ValueError(f"{source}: linked .text differs at offset {start:#x}")
                check_jump_tables(
                    jump_tables(obj),
                    [(0, size)],
                    entry["addresses"],
                    target,
                    info["origin"],
                )
                matched = True
                break
            except ValueError as exc:
                if not discover_mode:
                    if attempt == 0 and recompile_if_cached(src, obj, version, folder, info, target, plan):
                        continue
                    raise
                if str(exc) != "no text":
                    pending.append((source, obj, None))
                break
        if not matched:
            continue
        ranges.append((start, start + size))
        if discover_mode:
            plan["modules"][module] = sha
            plan["units"][source] = entry
        length = disc_size(info, start, size)
        totals[module] += length
        funcs = (code if discover_mode else object_code(obj))[2]
        results.append(matched_file(source, module, start, length, funcs, size))

    if discover_mode:
        place_beside(pending, sources, plan, manifest, occupied, totals, results)

    # Full sections always take precedence, regardless of source order.
    for source, obj, entry in pending:
        module = module_for(Path(source))
        info = manifest["modules"][module]
        target = load_module(info)
        ranges = occupied[module]
        for attempt in range(2):
            code = object_code(obj, named_calls=True)
            if discover_mode:
                tables = jump_tables(obj)
                groups = find_groups(
                    code, target, info, manifest["gp"], module, ranges, tables
                )
            else:
                groups = entry["groups"]
                if not groups:
                    raise ValueError(f"{source}: no functions in address map")
            accepted = []
            known_functions = {}
            unit_ranges = list(ranges)
            unit_rows = []
            try:
                for group in groups:
                    try:
                        addresses = function_addresses(group, code[2], info, module)
                        for name, addr in addresses.items():
                            if known_functions.get(name, addr) != addr:
                                raise ValueError(f"{name}: inconsistent address across groups")
                        rows = check_group(obj, code, group, module, target, info, unit_ranges)
                    except ValueError as exc:
                        if not discover_mode:
                            raise
                        print(f"Skipped group in {source}: {exc}")
                        continue
                    accepted.append(group)
                    known_functions.update(addresses)
                    for name, pos, length in rows:
                        unit_ranges.append((pos, pos + length))
                        unit_rows.append((name, pos, length))
                break
            except ValueError as exc:
                if (
                    not discover_mode
                    and attempt == 0
                    and recompile_if_cached(Path(source), obj, version, folder, info, target, plan)
                ):
                    continue
                raise ValueError(f"{source}: {exc}. If the source has changed, run discover.") from exc
        for name, pos, length in unit_rows:
            ranges.append((pos, pos + length))
            length = disc_size(info, pos, length)
            totals[module] += length
            results.append(
                {
                    "source": source,
                    "module": module,
                    "offset": hex(pos),
                    "bytes": length,
                    "function": name,
                }
            )
        if discover_mode and accepted:
            plan["modules"][module] = info["sha1"]
            plan["units"][source] = {"groups": accepted}
    match_effects(
        version, manifest, plan, discover_mode, folder, occupied, totals, results
    )
    if not results:
        raise ValueError("no code matched")
    extra = match_extra(
        version, manifest, plan, discover_mode, folder, occupied, results
    )
    named = [*results, *extra["assembly"]]
    for line in contradictions(plan, named, manifest["modules"], module_for):
        print(f"Contradiction in the names: {line}")
    if discover_mode:
        candidate.write_text(json.dumps(plan, indent=2) + "\n")
        print(f"Review {candidate} before adopting it as {reviewed}")
    report = {
        "version": version,
        "boot": manifest["boot"],
        "exe": manifest["sha1"],
        "map_sha256": hashlib.sha256(
            (candidate if discover_mode else path).read_bytes()
        ).hexdigest(),
        "totals": dict(totals),
        "matches": results,
        **extra,
    }
    output.write_text(json.dumps(report, indent=2) + "\n")
    print(
        f"{version}: {len(results)} matched code ranges, {sum(totals.values())} bytes in {len(totals)} binaries. Partial build only."
    )
