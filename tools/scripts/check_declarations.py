"""check_declarations.py [-v VERSION]... [name...]: do the sources of a module agree on variables and function signatures?

Every source declares or includes what it shares with others, the compiler never sees two of them together, and the
linker only compares names. Reports differences in variable types, array sizes and function prototypes between the sources of a
module and of the executable, with the files, and exits with 1 if there is one. A battle effect is a module of its
units in configs/retail/effects.txt and the files in src/retail/magic_<effect>, compared with those of the battle too.
A name is one of a module or an effect, with or without magic_.
Run from the root without a disc. Use --strict-functions to report even the reviewed caller and callee differences.
Only external functions belong to the check. Declarations with no parameter list give no parameter information.

Types are compared by their layout, with the typedefs resolved, and by their name. An array without a number agrees
with every number, and a struct that a file only knows by its name with every layout. Left out are
- the variables in LEFT_OUT, for the reason that stands there,
- the frames of an animation: the data has as many as there are, the code reads all animations as SpriteAnim.
"""

import argparse
import hashlib
import json
import operator
import os
import re
import shutil
import subprocess
import sys
from collections import defaultdict
from concurrent.futures import ProcessPoolExecutor
from functools import partial
from itertools import combinations
from pathlib import Path

from overlay_io import overlay_sources
from function_signatures import reviewed_signatures

from pycparser import c_ast, c_parser

from retail import address_map
from retail_match import module_for, release_define

EFFECTS = Path("configs/retail/effects.txt")
CACHE = Path("build/declarations")  # parsed sources, a complete run without them takes minutes
PLACEHOLDERS = CACHE / "disc"
# Task-specific structs share the same 32-byte slots. Check each view at
# declaration time, including effects that only declare an unsized array.
SLOT_COUNTS = {"g_BattleEffectSlots": 100, "g_BattleDetachedSlots": 60}
LEFT_OUT = {
    "CD_status": "sys.c of the library reads the low byte of this int",
    "g_SnowSegYaw": "one function reads it like the member of a structure",
}
PREPROCESSORS = ("mipsel-linux-gnu-cpp", "cpp-16", "cpp-15", "cpp-14", "cpp-13")
DEMOS = ("SAMPLER", "PREVIEWS")
DEFINES = ("-DFF7_STR", "-lang-c", "-undef", "-fno-builtin")
SIZES = {"char": 1, "short": 2, "double": 8}
OPERATORS = {
    "+": operator.add,
    "-": operator.sub,
    "*": operator.mul,
    "/": operator.floordiv,
    "%": operator.mod,
    "<<": operator.lshift,
    ">>": operator.rshift,
    "&": operator.and_,
    "|": operator.or_,
    "^": operator.xor,
}
# A part of a layout that another source may not know, see agree
PART = re.compile(r"(?P<kind>struct|union)(?: \w+\?|\{)|<\d+>|(?P<unknown>\[\?\]|\(\?\))|[\[(]")
TOKEN = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|\s+|\w+|.', re.S)


def write_whole(path, text):
    """Write a file that other processes may read or write at the same time."""
    path.parent.mkdir(parents=True, exist_ok=True)
    unfinished = path.with_name(f"{path.name}.{os.getpid()}")
    unfinished.write_text(text)
    unfinished.replace(path)


def preprocess(path, version):
    """The source as cc.sh preprocesses it. What comes from the disc may not be extracted yet: it does not matter for
    a type, so a 0 takes its place, and the header with the places of the files is empty."""
    command = next((name for name in PREPROCESSORS if shutil.which(name)), None)
    if not command:
        raise SystemExit("needs a GNU cpp (brew install gcc)")
    demo = version if version in DEMOS else "PREVIEWS"  # the releases use the headers of this demo
    folders = [Path("include") / demo, Path("include"), Path("include/psxsdk"), PLACEHOLDERS]
    release = [] if version in DEMOS else [release_define(version)]
    options = [*release, f"-DVERSION_{demo}", *DEFINES, *(f"-I{folder}" for folder in folders)]
    tried = set()
    while True:
        result = subprocess.run([command, "-P", *options, path], capture_output=True, text=True, errors="replace")
        if not result.returncode:
            return result.stdout
        error = next(line for line in result.stderr.splitlines() if "error:" in line)
        missing = re.search(r"error: (\w+/\w+\.inc|retail_files\.h): No such file", error)
        if not missing or missing[1] in tried:
            raise ValueError(error)
        tried.add(missing[1])
        write_whole(PLACEHOLDERS / missing[1], "0\n" if missing[1].endswith(".inc") else "")


def without_bodies(text):
    """Drop what pycparser does not know: the bodies of functions, with their assembly, and words of GNU C."""
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r'_S\(("(?:\\.|[^"\\])*")\)', r"\1", text)
    text = re.sub(r"([{,]\s*)(\w+)\s*:(?!:)", r"\1.\2 =", text)  # the old way to name a member in a value
    text = re.sub(r"__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)", " ", text)
    text = re.sub(r"\b(__inline__|__inline|inline|__extension__|__volatile__|__signed__)\b", " ", text)
    kept = []
    last = ""
    depth = body = 0  # open brackets outside of bodies, and open braces of a body
    for token in TOKEN.findall(text):
        if body:
            body += (token == "{") - (token == "}")
            if not body:
                kept.append(";")
                last = ";"
        elif token == "{" and depth == 0 and last == ")":
            body = 1
        else:
            depth += (token in ("{", "(")) - (token in ("}", ")"))
            kept.append(token)
            last = last if token.isspace() else token
    text = re.sub(r"(?m)^\s*#.*$", "", "".join(kept))
    return re.sub(r"(?:^|(?<=[;}]))\s*(?:__asm__|asm|__asm)\s*\(.*?\)\s*;", " ", text, flags=re.S)


class Types:
    """The typedefs, structs and constants that a source has defined so far."""

    def __init__(self):
        self.typedefs = {}
        self.structs = {}
        self.constants = {}

    def enter(self, node):
        """Note the structs and enums that are defined inside a declaration."""
        if isinstance(node, (c_ast.Struct, c_ast.Union)) and node.name and node.decls:
            self.structs[node.name] = node.decls
        if isinstance(node, c_ast.Enum):
            last = -1
            for item in node.values.enumerators if node.values else ():
                try:
                    last = self.value(item.value) if item.value else last + 1
                except ValueError:
                    break  # made from the place of a file on the disc
                self.constants[item.name] = last
        for _, child in node.children():
            self.enter(child)

    def value(self, node):
        """The number that a constant expression stands for."""
        if isinstance(node, c_ast.Constant) and node.type != "char":
            digits = node.value.rstrip("uUlL")
            return int(digits, 8 if re.fullmatch("0[0-7]+", digits) else 0)
        if isinstance(node, c_ast.ID) and node.name in self.constants:
            return self.constants[node.name]
        if isinstance(node, c_ast.Cast):
            return self.value(node.expr)
        if isinstance(node, c_ast.BinaryOp) and node.op in OPERATORS:
            return OPERATORS[node.op](self.value(node.left), self.value(node.right))
        if isinstance(node, c_ast.UnaryOp) and node.op == "sizeof":
            return self.size(node.expr)[0]
        if isinstance(node, c_ast.UnaryOp) and node.op == "-":
            return -self.value(node.expr)
        raise ValueError(f"no constant at {node.coord}")

    def count(self, dim):
        """The number of elements of an array, a ? if it is the size of a file on the disc."""
        try:
            return self.value(dim)
        except ValueError:
            return "?"

    def size(self, node):
        """Bytes and alignment of a type."""
        if isinstance(node, (c_ast.Typename, c_ast.TypeDecl, c_ast.Decl)):
            return self.size(node.type)
        if isinstance(node, c_ast.ArrayDecl):
            size, align = self.size(node.type)
            return size * self.value(node.dim), align
        if isinstance(node, c_ast.IdentifierType):
            if node.names[-1] in self.typedefs:
                return self.size(self.typedefs[node.names[-1]])
            size = next((size for word, size in SIZES.items() if word in node.names), 4)
            return size, size
        if not isinstance(node, (c_ast.Struct, c_ast.Union)):
            return 4, 4  # a pointer or an enum
        end, widest = 0, 1
        for member in node.decls or self.structs[node.name]:
            size, align = self.size(member.type)
            widest = max(widest, align)
            end = max(end, size) if isinstance(node, c_ast.Union) else -(-end // align) * align + size
        return -(-end // widest) * widest, widest

    def is_basic(self, node):
        """Whether a typedef only stands for a number or a pointer to one."""
        if isinstance(node, (c_ast.TypeDecl, c_ast.PtrDecl)):
            return self.is_basic(node.type)
        if not isinstance(node, c_ast.IdentifierType):
            return False
        name = node.names[-1]
        return name not in self.typedefs or self.is_basic(self.typedefs[name])

    def describe(self, node, around=(), typedef=None):
        """Name and layout of a type. A struct inside itself (around) is a number, one without members has a ?."""
        if isinstance(node, (c_ast.Typename, c_ast.Decl, c_ast.TypeDecl)):
            return self.describe(node.type, around, typedef)
        if isinstance(node, c_ast.PtrDecl):
            return tuple(text + "*" for text in self.describe(node.type, around))
        if isinstance(node, c_ast.ArrayDecl):
            count = "" if node.dim is None else self.count(node.dim)
            return tuple(f"{text}[{count}]" for text in self.describe(node.type, around))
        if isinstance(node, c_ast.FuncDecl):
            params = node.args.params if node.args else ()
            # K&R definitions list identifiers here, with types declared separately.
            if not params or isinstance(params[0], c_ast.ID):
                return tuple(result + "(?)" for result in self.describe(node.type, around))
            columns = zip(self.describe(node.type, around), *(self.parameter(p, around) for p in params))
            return tuple(f"{result}({', '.join(rest)})" for result, *rest in columns)
        if isinstance(node, c_ast.Enum):
            return "int", "int"
        if isinstance(node, c_ast.IdentifierType):
            name = " ".join(node.names)
            if name in self.typedefs:
                inner = self.describe(self.typedefs[name], around, name)
                return inner if self.is_basic(self.typedefs[name]) else (name, inner[1])
            words = [word for word in node.names if word not in ("signed", "int")]
            name = "unsigned int" if words == ["unsigned"] else " ".join(words) or "int"
            return name, name
        return self.describe_struct(node, around, typedef)

    def parameter(self, param, around):
        """In a parameter list C adjusts arrays and function designators to pointers."""
        if isinstance(param, c_ast.EllipsisParam):
            return "...", "..."
        if isinstance(param.type, c_ast.ArrayDecl):
            return tuple(text + "*" for text in self.describe(param.type.type, around))
        if isinstance(param.type, c_ast.FuncDecl):
            return tuple(text + "*" for text in self.describe(param.type, around))
        return self.describe(param, around)

    def describe_struct(self, node, around, typedef):
        kind = "union" if isinstance(node, c_ast.Union) else "struct"
        key = node.name or typedef or id(node)
        shown = typedef or f"{kind} {node.name or 'without a name'}"
        if key in around:
            return shown, f"<{around.index(key)}>"
        members = node.decls or self.structs.get(node.name)
        if members is None:
            return shown, f"{kind} {node.name}?"
        layouts = []
        for member in members:
            bits = f":{self.value(member.bitsize)}" if member.bitsize else ""
            layouts.append(self.describe(member.type, (*around, key))[1] + bits)
        return shown, f"{kind}{{{';'.join(layouts)}}}"


def count_of(types, node):
    """Number of elements of an array, or None if the source does not say it."""
    if node.type.dim is not None:
        count = types.count(node.type.dim)
        return None if count == "?" else count
    if not isinstance(node.init, c_ast.InitList):
        return None
    items = node.init.exprs
    # One item can be content from the disc, and without inner braces several can be one element
    nested = any(isinstance(item, c_ast.InitList) for item in items)
    single = types.is_basic(node.type.type) or isinstance(node.type.type, c_ast.PtrDecl)
    return len(items) if nested or single and len(items) > 1 else None


def declarations(text, *, functions=False):
    """(name, whether extern, name of the type, layout, number of elements) of symbols in one source.

    An array has the type of its elements with [] behind it. text: the result of preprocess"""
    types = Types()
    found = []
    for node in c_parser.CParser().parse(without_bodies(text)).ext:
        types.enter(node)
        if isinstance(node, c_ast.Typedef):
            types.typedefs[node.name] = node.type
        elif isinstance(node, c_ast.Decl) and node.name and "static" not in node.storage:
            if isinstance(node.type, c_ast.FuncDecl):
                if functions:
                    shown, layout = types.describe(node.type)
                    found.append((node.name, "function", shown, layout, None))
                continue
            count = None
            if isinstance(node.type, c_ast.ArrayDecl):
                shown, layout = (inner + "[]" for inner in types.describe(node.type.type))
                count = count_of(types, node)
            else:
                shown, layout = types.describe(node.type)
            if node.name in SLOT_COUNTS:
                if not isinstance(node.type, c_ast.ArrayDecl):
                    raise ValueError(f"{node.name} must be an array of task slots")
                stride, _ = types.size(node.type.type)
                if stride != 32:
                    raise ValueError(f"{node.name}: {shown} has a {stride}-byte stride, expected 32")
                if count is not None and count != SLOT_COUNTS[node.name]:
                    raise ValueError(f"{node.name}: {count} slots, expected {SLOT_COUNTS[node.name]}")
                # Different views can give the same four bytes different names and types.
                shown = layout = "BattleTask[32 bytes][]"
            found.append((node.name, "extern" in node.storage, shown, layout, count))
    return found


def read_source(path, version):
    """The declarations of a file, or why it has none. Kept in CACHE under its preprocessed text and this script."""
    try:
        text = preprocess(path, version)
        kept = CACHE / hashlib.sha1(Path(__file__).read_bytes() + text.encode()).hexdigest()
        if kept.exists():
            return [tuple(row) for row in json.loads(kept.read_text())]
        found = declarations(text, functions=True)
    except (ValueError, KeyError, c_parser.ParseError) as error:
        return f"{path}: cannot read it: {error}"
    write_whole(kept, json.dumps(found))
    return found


def part_at(text, start):
    """(kind, whether it is unknown, end) of the struct, size or parameters at a place in a layout, or None"""
    match = PART.match(text, start)
    if not match:
        return None
    kind = match["kind"] or match[0][0]  # a <number> has no kind, it can be a struct or a union
    if match[0][-1] in "?>" or match["unknown"]:
        return kind, match[0][-1] != ">", match.end()
    depth = 0
    for end in range(match.end() - 1, len(text)):
        depth += (text[end] in "([{") - (text[end] in ")]}")
        if not depth:
            return kind, False, end + 1
    raise ValueError(f"open bracket in {text}")


def agree(one, other):
    """Whether two layouts can be the same type. A ? stands for what a source does not know: the members of a struct,
    the parameters of a function, or the size of an array that is a file on the disc."""
    if one == other:
        return True
    i = j = 0
    while i < len(one) and j < len(other):
        part, other_part = part_at(one, i), part_at(other, j)
        if part and other_part and (part[1] or other_part[1]):
            kinds = {part[0], other_part[0]}
            if len(kinds) > 1 and not ("<" in kinds and kinds <= {"<", "struct", "union"}):
                return False
            i, j = part[2], other_part[2]
        elif one[i] == other[j]:
            i, j = i + 1, j + 1
        else:
            return False
    return i == len(one) and j == len(other)


def differences(rows):
    """What differs between the declarations of one variable: (whether extern, type, layout, count)"""
    # An animation has the layout of a SpriteAnim up to the first quads
    anims = tuple(layout.split("[")[0] for _, shown, layout, _ in rows if shown == "SpriteAnim")
    rows = [row for row in rows if row[1] == "SpriteAnim" or not row[2].startswith(anims)]
    found = []
    if not all(agree(one[2], other[2]) for one, other in combinations(rows, 2)):
        found.append("type")
    elif not all(agree(one[1], other[1]) for one, other in combinations(rows, 2)):
        found.append("name of the type")
    if len({count for *_, count in rows if count is not None}) > 1:
        found.append("number of elements")
    return found


def effect_sources():
    """Effect -> its units and data files"""
    sources = defaultdict(list)
    for line in EFFECTS.read_text().splitlines():
        effect, *units = line.split("#")[0].split() or [None]
        if effect:
            sources[effect] += [Path(f"src/retail/magic/{unit}.c") for unit in units]
    for path in sorted(Path("src/retail").glob("magic_*/*.c")):
        sources[path.parent.name.removeprefix("magic_")].append(path)
    return sources


def module_sources(version):
    """Module -> its sources, those of the executable included"""
    if version in DEMOS:
        paths = list(Path(f"src/{version}").glob("main/*.c"))
        for config in Path(f"configs/{version}/overlays").glob("*.yaml"):
            paths.extend(overlay_sources(version, config.stem).glob("*.c"))
    else:
        plan = json.loads(address_map(version).read_text())
        paths = [Path(name) for name in {**plan["units"], **plan["data"]}]
        paths = [path for path in paths if path.parts[2] != "magic" and not path.parts[2].startswith("magic_")]
    sources = defaultdict(list)
    for path in sorted(paths):
        sources[module_for(path)].append(path)
    main = sources.pop("main")
    return {"main": main, **{name: files + main for name, files in sources.items()}}


def all_sources(version):
    """Module or magic_<effect> -> its sources and those of the modules that are in memory with it"""
    groups = module_sources(version)
    if version not in DEMOS:
        effects = effect_sources().items()
        groups.update({f"magic_{effect}": files + groups["battle"] for effect, files in effects})
    return groups


def chosen(groups, names):
    """The groups with these names, or all of them. An effect also has its name without magic_."""
    found = {}
    for name in names:
        key = name if name in groups else f"magic_{name}"
        if key not in groups:
            raise SystemExit(f"there is no module or effect {name}")
        found[key] = groups[key]
    return found or groups


def check(version, names, *, strict_functions=False):
    """Print the differences in a version and return their number."""
    groups = chosen(all_sources(version), names)
    paths = sorted({path for files in groups.values() for path in files})
    with ProcessPoolExecutor(int(os.environ.get("FF7D_JOBS", 4))) as pool:
        read = dict(zip(paths, pool.map(partial(read_source, version=version), paths, chunksize=8)))
    seen = {error for error in read.values() if isinstance(error, str)}
    for error in sorted(seen):
        print(error)
    for group, files in groups.items():
        symbols = defaultdict(lambda: defaultdict(list))  # name -> declaration -> examples
        for path in files:
            for name, *row in [] if isinstance(read[path], str) else read[path]:
                examples = symbols[name][tuple(row)]
                if len(examples) < 3 and path.stem not in examples:
                    examples.append(path.stem)
        for name, rows in sorted(symbols.items()):
            if len(rows) == 1:
                continue
            kinds = {kind for kind, *_ in rows}
            if "function" not in kinds and name in LEFT_OUT:
                continue
            found = differences(list(rows))
            if found and kinds == {"function"} and not strict_functions:
                if reviewed_signatures(name, rows, group):
                    continue
            if not found or (name, *sorted(map(str, rows))) in seen:  # those of the executable are in every module
                continue
            seen.add((name, *sorted(map(str, rows))))
            print(f"{version} {group} {name}: {' and '.join(found)}")
            for (extern, shown, _, count), stems in rows.items():
                shown = shown if count is None else f"{shown[:-1]}{count}]"
                label = "extern" if extern is True else ""
                print(f"    {label:6} {shown:32} {' '.join(stems)}")
    return len(seen)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("-v", "--version", action="append", help="also a demo; USA without this option")
    parser.add_argument("--strict-functions", action="store_true", help="include reviewed calling conventions")
    parser.add_argument("names", nargs="*")
    options = parser.parse_args()
    return sum(check(v, options.names, strict_functions=options.strict_functions) for v in options.version or ["USA"]) > 0


if __name__ == "__main__":
    sys.exit(main())
