"""check_magic_declarations.py [-v VERSION] [effect...]: do the sources of a battle effect declare a variable alike?

The units of an effect in configs/retail/effects.txt and the files in src/retail/magic_<effect> each declare what they
share, and the compiler never sees two of them together. Prints every variable whose type or number of elements
differs between them, with the files, and exits with 1 if there is one. Run it from the root; the disc is not needed.

Types are compared by their layout, with the typedefs resolved, and by their name. An array without a number agrees
with every number, and a struct that a file only knows by its name with every layout. Left out are
- g_BattleEffectSlots and g_BattleDetachedSlots: every kind of task sees its own struct in their entries,
- the frames of an animation: the data has as many as there are, the code reads all animations as SpriteAnim.
"""

import argparse
import hashlib
import json
import operator
import re
import shutil
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

from pycparser import c_ast, c_parser

EFFECTS = Path("configs/retail/effects.txt")
CACHE = Path("build/declarations")  # parsed sources, a complete run without them takes minutes
SLOTS = {"g_BattleEffectSlots", "g_BattleDetachedSlots"}
PREPROCESSORS = ("mipsel-linux-gnu-cpp", "cpp-16", "cpp-15", "cpp-14", "cpp-13")
INCLUDES = ("include/PREVIEWS", "include", "include/psxsdk", "assets/PREVIEWS")
DEFINES = ("-DFF7_STR", "-DVERSION_PREVIEWS", "-lang-c", "-undef", "-fno-builtin")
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
TOKEN = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|\s+|\w+|.', re.S)


def preprocess(path, version):
    """The source as cc.sh preprocesses it. Content from the disc is left out, it may not be extracted yet."""
    command = next((name for name in PREPROCESSORS if shutil.which(name)), None)
    if not command:
        raise SystemExit("needs a GNU cpp (brew install gcc)")
    text = re.sub(r'(?m)^\s*#include "[^"]+\.inc"', "0", path.read_text())
    folders = [f"-I{folder}" for folder in (f"assets/{version}", *INCLUDES, path.parent)]
    args = [command, "-P", f"-DRETAIL_{version}", *folders, *DEFINES, "-"]
    result = subprocess.run(args, input=text, capture_output=True, text=True, errors="replace")
    if result.returncode:
        raise ValueError(result.stderr.strip().splitlines()[0])
    return result.stdout


def without_bodies(text):
    """Drop what pycparser does not know: the bodies of functions, with their assembly, and words of GNU C."""
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r'_S\(("(?:\\.|[^"\\])*")\)', r"\1", text)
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
                last = self.value(item.value) if item.value else last + 1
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
            count = "" if node.dim is None else self.value(node.dim)
            return tuple(f"{text}[{count}]" for text in self.describe(node.type, around))
        if isinstance(node, c_ast.FuncDecl):
            params = [p for p in (node.args.params if node.args else ()) if not isinstance(p, c_ast.EllipsisParam)]
            columns = zip(self.describe(node.type, around), *(self.describe(p, around) for p in params))
            return tuple(f"{result}({', '.join(rest) if node.args else '?'})" for result, *rest in columns)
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
        return types.value(node.type.dim)
    if not isinstance(node.init, c_ast.InitList):
        return None
    items = node.init.exprs
    # One item can be content from the disc, and without inner braces several can be one element
    nested = any(isinstance(item, c_ast.InitList) for item in items)
    single = types.is_basic(node.type.type) or isinstance(node.type.type, c_ast.PtrDecl)
    return len(items) if nested or single and len(items) > 1 else None


def declarations(text):
    """(name, whether extern, name of the type, layout, number of elements) of the variables of a source.

    An array has the type of its elements with [] behind it. text: the result of preprocess"""
    types = Types()
    found = []
    for node in c_parser.CParser().parse(without_bodies(text)).ext:
        types.enter(node)
        if isinstance(node, c_ast.Typedef):
            types.typedefs[node.name] = node.type
        elif isinstance(node, c_ast.Decl) and node.name and "static" not in node.storage:
            if isinstance(node.type, c_ast.FuncDecl):
                continue
            count = None
            if isinstance(node.type, c_ast.ArrayDecl):
                shown, layout = (inner + "[]" for inner in types.describe(node.type.type))
                count = count_of(types, node)
            else:
                shown, layout = types.describe(node.type)
            found.append((node.name, "extern" in node.storage, shown, layout, count))
    return found


def read_source(path, version):
    """The declarations of a file, kept in CACHE under its preprocessed text and this script."""
    text = preprocess(path, version)
    kept = CACHE / hashlib.sha1(Path(__file__).read_bytes() + text.encode()).hexdigest()
    if kept.exists():
        return [tuple(row) for row in json.loads(kept.read_text())]
    found = declarations(text)
    CACHE.mkdir(parents=True, exist_ok=True)
    kept.write_text(json.dumps(found))
    return found


def differences(rows):
    """What differs between the declarations of one variable: (whether extern, type, layout, count)"""
    # An animation has the layout of a SpriteAnim up to the first quads
    anims = tuple(layout.split("[")[0] for _, shown, layout, _ in rows if shown == "SpriteAnim")
    rows = [row for row in rows if row[1] == "SpriteAnim" or not row[2].startswith(anims)]
    layouts = {layout for _, _, layout, _ in rows if "?" not in layout}
    found = []
    if len(layouts) > 1:
        found.append("type")
    elif len({shown for _, shown, _, _ in rows}) > 1:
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


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("-v", "--version", default="USA")
    parser.add_argument("effects", nargs="*")
    options = parser.parse_args()
    sources = effect_sources()
    read = {}
    number = 0
    for effect in options.effects or sorted(sources):
        variables = defaultdict(lambda: defaultdict(list))  # name -> declaration -> files
        for path in sources[effect]:
            if path not in read:
                try:
                    read[path] = read_source(path, options.version)
                except (ValueError, KeyError, c_parser.ParseError) as error:
                    raise SystemExit(f"{path}: cannot read it: {error!r}") from error
            for name, *row in read[path]:
                if path.stem not in variables[name][tuple(row)]:
                    variables[name][tuple(row)].append(path.stem)
        for name, rows in sorted(variables.items()):
            found = [] if name in SLOTS else differences(list(rows))
            if not found:
                continue
            number += 1
            print(f"{effect} {name}: {' and '.join(found)}")
            for (extern, shown, _, count), files in rows.items():
                shown = shown if count is None else f"{shown[:-1]}{count}]"
                print(f"    {'extern' if extern else '      '} {shown:32} {' '.join(files)}")
    print(f"{options.version}: {number} differences")
    return number > 0


if __name__ == "__main__":
    sys.exit(main())
