"""lint.py: the rules of docs/STYLE.md that clang-format does not know. Run it with make lint.

Checks the names of files, functions and types, the guards of the headers and the integer types. The sources in
.clang-format-ignore are of others and not checked. check_debt.py looks for the workarounds.
"""

import re
import sys

from format import ROOT, sources

FILE_NAME = re.compile(r"[a-z0-9_]+\.(?:[ch]|inc)")
FUNCTION = re.compile(r"^(?!typedef\b|else\b)[A-Za-z_][\w* ]*?[ *](\w+)\([^;]*\)\s*\{", re.M)
TYPE = re.compile(r"^(?:typedef (?:struct|union|enum)\b[^;{]*\{.*?^)\} (\w+);", re.M | re.S)
RAW_TYPE = re.compile(r"\b(?:un)?signed (?:char|short|int)\b")
PASCAL_CASE = re.compile(r"[A-Z][A-Za-z0-9]*(?:_[A-Za-z0-9]+)*")
NOT_CODE = re.compile(r'"(?:\\.|[^"\\\n])*"|//[^\n]*|/\*.*?\*/', re.S)
LIBRARY_NAMES = {"main", "abs"}
# The one place that defines s8, u8 and so on.
TYPES_HEADER = "include/common.h"
# Tables and pieces of functions that a single file includes.
FRAGMENTS = "src/retail/magic/"


def blank(match):
    """The same number of lines, so that a place in the text keeps its line."""
    return "\n" * match[0].count("\n")


def problems(name, text):
    """Pairs of a line and what is wrong with it."""
    code = NOT_CODE.sub(blank, text)
    line = lambda match: code.count("\n", 0, match.start(match.lastindex or 0)) + 1
    if not FILE_NAME.fullmatch(name.rsplit("/", 1)[-1]):
        yield 1, "the name of the file is not in snake_case"
    if name.endswith(".h") and not name.startswith(FRAGMENTS):
        if not re.search(r"^#ifndef (\w+)\n#define \1$", code, re.M):
            yield 1, "the header has no guard"
    for match in FUNCTION.finditer(code):
        if match[1] not in LIBRARY_NAMES and not PASCAL_CASE.fullmatch(match[1]):
            yield line(match), f"the function {match[1]} is not in PascalCase"
    for match in TYPE.finditer(code):
        if not PASCAL_CASE.fullmatch(match[1]):
            yield line(match), f"the type {match[1]} is not in PascalCase"
    if name != TYPES_HEADER:
        for match in RAW_TYPE.finditer(code):
            yield line(match), f"{match[0]} instead of a type of common.h"


def main():
    count = 0
    for path in sources([]):
        name = str(path.relative_to(ROOT))
        for line, message in problems(name, path.read_text()):
            print(f"{name}:{line}: {message}")
            count += 1
    return 1 if count else 0


if __name__ == "__main__":
    sys.exit(main())
