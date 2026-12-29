"""hasm.py [--write | --control]: the evidence that the handwritten assembly (hasm) is handwritten.

Every .s file of src/ says in its comment which signs distinguish it from the compiled code in these builds, function by function. This assembles the
files, counts these signs and compares them with the comments. docs/hasm.md explains the signs.

--write    puts the counted signs into the comments
--control  counts the same signs in all C of the game that is in build/, after `make verify-all verify-retail`.
           A sign is only one as long as none of it is there.
"""

import hashlib
import re
import subprocess
import sys
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from functools import cache
from pathlib import Path
from tempfile import TemporaryDirectory

from elftools.elf.elffile import ELFFile

from retail import cross

MARKER = "# hasm: "
HEAD = f"{MARKER}signs of handwritten or hand-edited assembly (docs/hasm.md):"
NO_SIGN = "no sign of its own, but stands among the others"
# Name -> what the comment says about a function, with the number behind it if there is more than one.
SIGNS = {
    "trap": "trapping add/addi/sub",
    "slot": "load or GTE instruction in a delay slot",
    "below_sp": "register saved below $sp",
    "at": "constant built in $at",
    "jr_at": "return through $at",
    "lui_ori": "address of a symbol from lui/ori",
    "ra": "$ra kept outside the stack",
    "frame": "stack frame that is no multiple of 8 bytes",
    "b_zero": "jump written as bgez $zero",
    "angle_fallthrough": "redundant bgez between angle negation and masking",
    "zero_ori": "zero loaded with ori",
    "dead_nop": "nop behind a jump that nothing reaches",
    "no_v": "only $t registers, with $v0 and $v1 free",
    "no_v1": "three or more temporaries, $v1 free and $v0 only returning an argument",
    "nops": "nop in a row",
    "data": "variable between the functions",
}
COP2 = 18
NOT_IN_SLOTS = {*range(32, 39), COP2, 50, 58}  # lb to lwr, the GTE with lwc2 and swc2
R_MIPS_LO16 = 6
INCLUDE = re.compile(r'^\.include "(src/[^"]+)"', re.M)


def is_branch(word):
    op = word >> 26
    return op in (1, 2, 3, 4, 5, 6, 7) or (op == 0 and word & 63 in (8, 9))


def registers(word):
    """All registers that the fields of an instruction name."""
    op, rs, rt, rd = word >> 26, word >> 21 & 31, word >> 16 & 31, word >> 11 & 31
    if op in (2, 3) or word == 0:
        return set()
    if op == 0:
        return {rs, rt, rd}
    if op in (16, COP2):
        return {rt} if rs < 16 else set()
    return {rs} if op in (1, 6, 7, 50, 58) else {rs, rt}


def longest_run(words, value):
    best = run = 0
    for word in words:
        run = run + 1 if word == value else 0
        best = max(best, run)
    return best


def jump_targets(words, start):
    """Offsets in the section that the branches and jumps of a function lead to."""
    for i, word in enumerate(words):
        if word >> 26 == 2:
            yield (word & 0x3FFFFFF) * 4
        elif is_branch(word) and word >> 26:
            yield start + (i + 1 + (word & 0x7FFF) - (word & 0x8000)) * 4


def returns_argument(words, used):
    """Two-argument leaf using only temporaries, with one copy of a0 or a1 into v0."""
    if not {2, 4, 5} <= used <= {0, 2, 4, 5, *range(8, 16), 24, 25, 31}:
        return False
    if len(words) < 2 or words[-2] != 0x03E00008:  # jr ra
        return False
    if any(w >> 26 == 3 or (w >> 26 == 0 and w & 63 == 9) for w in words):  # jal or jalr
        return False
    uses = [w for w in words if 2 in registers(w)]
    return len(uses) == 1 and uses[0] in (0x00801021, 0x00A01021)  # addu v0, a0/a1, zero


def count_signs(words, relocations, start):
    """The signs of one function at an offset of the section. relocations: index of the instruction -> type."""
    count = Counter()
    used = set()
    targets = set(jump_targets(words, start))
    for i, word in enumerate(words):
        op, rs, rt, function = word >> 26, word >> 21 & 31, word >> 16 & 31, word & 63
        immediate = (word & 0x7FFF) - (word & 0x8000)
        before = words[i - 1] if i else 0
        used |= registers(word)
        count["trap"] += op == 8 or (op == 0 and function in (32, 34))
        count["slot"] += is_branch(before) and op in NOT_IN_SLOTS
        count["below_sp"] += op == 43 and rs == 29 and immediate < 0
        count["at"] += op == 13 and rt == 1
        count["jr_at"] += op == 0 and function == 8 and rs == 1
        count["lui_ori"] += op == 13 and relocations.get(i) == R_MIPS_LO16
        count["ra"] += op in (35, 43) and rt == 31 and rs != 29
        count["frame"] += op == 9 and rs == rt == 29 and immediate < 0 and immediate % 8 != 0
        count["b_zero"] += op == 1 and rs == 0 and rt == 1
        # Both outcomes of bgez reach PC+8. The delay slot masks the negated angle either way.
        if op == 1 and rt == 1 and rs != 0 and immediate == 1 and i + 2 < len(words):
            negate = rs << 16 | rs << 11 | 0x23  # subu r, zero, r
            mask = 0x30000FFF | rs << 21 | rs << 16  # andi r, r, 0xfff
            count["angle_fallthrough"] += before == negate and words[i + 1] == mask
        count["zero_ori"] += op == 13 and rs == 0 and immediate == 0
        count["dead_nop"] += word == before == 0 and i > 1 and words[i - 2] >> 26 == 2 and start + i * 4 not in targets
    if len(used & set(range(8, 16))) > 2 and 3 not in used:
        if 2 not in used:
            count["no_v"] = 1
        elif returns_argument(words, used):
            count["no_v1"] = 1
    run = longest_run(words, 0)
    count["nops"] = run if run >= 16 else 0
    return +count


def object_signs(path):
    """Function -> signs, in the order of the code, and the names of the variables in .text."""
    with Path(path).open("rb") as f:
        elf = ELFFile(f)
        index = elf.get_section_index(".text")
        if not index:
            return {}, []
        text = elf.get_section(index).data()
        table = elf.get_section_by_name(".rel.text")
        relocations = {r["r_offset"]: r["r_info_type"] for r in table.iter_relocations()} if table else {}
        functions, variables = {}, []
        symbols = [s for s in elf.get_section_by_name(".symtab").iter_symbols() if s["st_shndx"] == index]
        for symbol in sorted(symbols, key=lambda s: s["st_value"]):
            start, size = symbol["st_value"], symbol["st_size"]
            if symbol["st_info"]["type"] == "STT_FUNC" and size:
                words = [int.from_bytes(text[i : i + 4], "little") for i in range(start, start + size, 4)]
                own = {(at - start) // 4: kind for at, kind in relocations.items() if start <= at < start + size}
                functions[symbol.name] = count_signs(words, own, start)
            elif symbol.name.startswith("g_"):
                variables.append(symbol.name)
        return functions, variables


def assemble(source, folder):
    obj = Path(folder) / (source.replace("/", "_") + ".o")
    define = ["--defsym", "RETAIL_USA=1"] if source.startswith("src/retail/") else []
    command = [cross() + "as", "-march=r3000", "-no-pad-sections", "-I", ".", "-I", "include", *define, "-o", obj, source]
    subprocess.run(command, check=True)
    return obj


@cache
def evidence_file(source):
    """The file with the comment: the source or, if it only includes another one, that one. None without a comment."""
    text = Path(source).read_text()
    if re.search(f"^{MARKER}", text, re.M):
        return source
    code = [line for line in text.splitlines() if line.strip() and not line.startswith(("#", ".set"))]
    included = INCLUDE.findall(text)
    return evidence_file(included[0]) if len(code) == len(included) == 1 else None


def times(text, number):
    return f"{text} ({number:,})" if number > 1 else text


def block(functions, variables):
    """The lines of the comment behind the marker."""
    width = max(map(len, functions), default=0)
    lines = []
    for name, signs in functions.items():
        found = ", ".join(times(text, signs[key]) for key, text in SIGNS.items() if signs[key])
        lines.append(f"#   {name:<{width}}  {found or NO_SIGN}")
    if variables:
        lines.append(f"#   {times(SIGNS['data'], len(variables))}")
    return lines


def wrap(line, limit=120):
    if len(line) <= limit:
        return [line]
    cut = line.rindex(", ", 0, limit) + 1
    indent = len(line) - len(re.sub(r"^#   \S+ +", "", line))
    return [line[:cut], *wrap("#" + " " * (indent - 1) + line[cut + 1 :], limit)]


def sources():
    listed = subprocess.check_output(["git", "ls-files", "-co", "--exclude-standard", "src/*.s"], text=True)
    return listed.split()


def evidence_error(source, folder, write=False):
    """Classify a source only when its assembled instructions agree with the entire evidence block."""
    place = evidence_file(source)
    if place is None:
        return f"{source}: missing evidence block starting with '{HEAD}'"
    functions, variables = object_signs(assemble(source, folder))
    if not variables and not any(functions.values()):
        return f"{source}: no sign of handwritten code"
    wanted = "\n".join([HEAD, *(part for line in block(functions, variables) for part in wrap(line))]) + "\n"
    text = Path(place).read_text()
    old = re.search(rf"^{MARKER}.*\n(?:#   .*\n)*", text, re.M)
    if old and old.group() == wanted:
        return None
    if write and old and place == source:
        Path(place).write_text(text[: old.start()] + wanted + text[old.end() :])
        print(f"Updated {place}")
        return None
    return f"{source}: the comment in {place} differs from the code, run hasm.py --write"


def check(write=False):
    with TemporaryDirectory() as folder:
        return [error for source in sources() if (error := evidence_error(source, folder, write))]


def control():
    """The same count for the C of the game."""
    objects = [str(p) for p in Path("build").glob("*/**/*.c.o") if "psxsdk" not in str(p) and "objcache" not in str(p)]
    # Most objects are the same in every release.
    objects = list({hashlib.sha256(Path(p).read_bytes()).digest(): p for p in objects}.values())
    count, found, errors = 0, Counter(), []
    with ProcessPoolExecutor() as pool:
        for path, (functions, variables) in zip(objects, pool.map(object_signs, objects, chunksize=32), strict=True):
            count += len(functions)
            for name, signs in functions.items():
                found += signs
                errors += [f"{path}: {name}: {times(SIGNS[key], number)}" for key, number in signs.items()]
            errors += [f"{path}: {name}: variable in .text" for name in variables]
    if not count:
        return ["build/ has no objects, run make verify-all verify-retail"]
    print(f"{count:,} compiled functions in {len(objects):,} different objects, {sum(found.values())} signs of handwritten code")
    return errors


def main():
    options = sys.argv[1:]
    if options not in ([], ["--write"], ["--control"]):
        sys.exit(__doc__)
    errors = control() if options == ["--control"] else check(write=options == ["--write"])
    print("\n".join(errors[:40]) or "hasm: the evidence agrees with the code")
    return bool(errors)


if __name__ == "__main__":
    sys.exit(main())
