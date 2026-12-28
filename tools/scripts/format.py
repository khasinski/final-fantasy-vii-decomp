"""format.py [--check] [file...]: format C sources with clang-format, all of src/ and include/ without a file.

Tables, macros of several lines, lines with several uses of a macro and the heads of old functions keep their layout:
clang-format would put the entries of a table together or apart by their length. Files in .clang-format-ignore are left
alone. --check only prints the files that would change and exits with 1 if there are any.
"""

import argparse
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TABLE = re.compile(r"[^\s#/].*?=\s*(?=\{)")
# In a function, of several lines.
LOCAL_TABLE = re.compile(r"\s+[A-Za-z_][^=(]*=\s*\{[^}]*$")
MACRO_LIST = re.compile(r"[A-Z]\w*\([^;]*\);.*;$")
# The head of a function with the types of its parameters below it, as in old C.
OLD_HEAD = re.compile(r"[A-Za-z_][\w* ]*\([\w, ]+\)$")
NOT_CODE = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|//.*|/\*.*?\*/')


def kept_lines(lines):
    """The numbers, from 1, of the lines in tables and in macros of several lines."""
    kept = set()
    depth = 0  # of the braces in a table
    start = 1  # of the last declaration, a table can begin with the struct it is of
    macro = False
    head = False
    for number, line in enumerate(lines, 1):
        code = NOT_CODE.sub("", line)
        macro_start = line.startswith("#define") and line.endswith("\\")
        if macro or macro_start:
            kept.add(number)
            macro = line.endswith("\\")
        elif depth or TABLE.match(code) or LOCAL_TABLE.match(code.rstrip()):
            kept.update(range(start if line.startswith("}") and not depth else number, number + 1))
            entries = code if depth else TABLE.sub("", code, count=1)
            depth += entries.count("{") - entries.count("}")
        elif head or OLD_HEAD.match(code.rstrip()):
            kept.add(number)
            head = not code.startswith("{")
        elif MACRO_LIST.match(code.rstrip()):
            kept.add(number)
        if not depth and code[:1].isalpha():
            start = number
    return kept


def ranges(lines):
    """The other lines, as pairs of a first and a last line."""
    kept = kept_lines(lines)
    result = []
    for number in range(1, len(lines) + 1):
        if number in kept:
            continue
        if result and result[-1][1] == number - 1:
            result[-1][1] = number
        else:
            result.append([number, number])
    return result


def formatted(tool, path, text):
    wanted = ranges(text.splitlines())
    if not wanted:
        return text
    # clang-format takes some headers for C++ or Objective-C, which .clang-format has no style for.
    command = [tool, "--style=file", f"--assume-filename={path.with_suffix('.c')}"]
    command += [f"--lines={first}:{last}" for first, last in wanted]
    return subprocess.run(command, input=text, capture_output=True, text=True, check=True, cwd=ROOT).stdout


def ignored_patterns():
    lines = (ROOT / ".clang-format-ignore").read_text().splitlines()
    return [line for line in lines if line and not line.startswith("#")]


def function_fragment(path):
    """Include C function bodies, leaving assembler and data-only .inc files alone."""
    return path.suffix == ".inc" and bool(re.search(
        r"^[A-Za-z_]\w*[\w *]*\s+\w+\([^;{}]*\)\s*\{", path.read_text(), re.M))


def sources(names):
    if not names:
        command = ["git", "ls-files", "src", "include"]
        names = subprocess.run(command, capture_output=True, text=True, check=True, cwd=ROOT).stdout.split("\n")
    paths = (Path(os.path.abspath(ROOT / name)) for name in names)
    patterns = ignored_patterns()
    return [path for path in paths if (path.suffix in (".c", ".h") or function_fragment(path))
            and not any(path.relative_to(ROOT).match(pattern) for pattern in patterns)]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("files", nargs="*")
    args = parser.parse_args()
    local = ROOT / ".venv/bin/clang-format"
    tool = str(local) if local.exists() else shutil.which("clang-format")
    if not tool:
        sys.exit("clang-format is missing: .venv/bin/pip install -r requirements.txt")

    def run(path):
        text = path.read_text()
        new = formatted(tool, path, text)
        if new != text and not args.check:
            path.write_text(new)
        return new != text

    paths = sources(args.files)
    with ThreadPoolExecutor(int(os.environ.get("FF7D_JOBS", 4))) as pool:
        changed = [path for path, differs in zip(paths, pool.map(run, paths)) if differs]
    for path in changed:
        print(path.relative_to(ROOT))
    print(f"{len(changed)} of {len(paths)} files {'would change' if args.check else 'changed'}", file=sys.stderr)
    return 1 if args.check and changed else 0


if __name__ == "__main__":
    sys.exit(main())
