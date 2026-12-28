"""Check the PSX byte offsets, sizes and enum numbers printed in the game headers.

Run from the root with clang on PATH. With --write, update the annotations only
after every build sharing a header has agreed on all its numbers.
"""

import argparse
import os
import re
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

# Only flat declarations that readers need when following script addresses,
# actions, kernel records and save data. A record with a variable layout, e.g.
# SceneContainer, cannot have one set of offsets in a shared header.
COMMON = """
SavePartyMember SaveWork ItemRecord BattleUnit BattleState
BattleActionQueueEntry BattleQueueEntryType BattlePhase
"""
TYPES = {
    "SAMPLER": COMMON + """
        BattlePendingAction PendingActionQueue BattlePendingActions BattleAttackInfo
        EnemyRecord AttackRecord KernelData
    """,
    "PREVIEWS": COMMON + """
        SaveHeader AttackData WeaponRecord MateriaData
        BattleSetup FormationAIScripts BattleTurnWork BattleCurrentAction
        BattleScriptVm ScriptVmValueWidth ScriptVmOpcode BattleAiScriptType
        BattleActionEffect BattleEffectPhase BattleDmgFormulaId
        ActiveCharEnabledCounter BattleQueueTargetEntry BattleImpactData
        CurrentCharStats CurrentCharMagicCommand CurrentCharBattleMenuCommand
        ActiveCharacterData ActiveCharCommandMenu MagicRecord MateriaInfo
        MateriaInfoAttribute MateriaEquipEffect StatIndex BattleReservedItem
        BattleAutoAction BattleUnitAttackSetup BattleItemEntry
        BattleActionEntry BattleActionPriority BattleMenuList BattleMenuListFlags
    """,
}
HEADERS = ("game.h", "battle/battle.h", "battle/battle_private.h")
RELEASES = ("USA", "JP", "JP_INT", "PAL", "PAL_FR", "PAL_DE", "PAL_ES", "PAL_ES_REV1")
START = re.compile(r"typedef (struct|enum)(?: \w+)? \{")
END = re.compile(r"} (\w+);(?: +// size:0x[\dA-Fa-f]+)?")
OFFSET = re.compile(r"^/\* -?0x[\dA-Fa-f]+ \*/ ")
FIELD = re.compile(r"(?:volatile )?\w+\** (\w+)(?:\[[^]]+\])*;")
ENUM = re.compile(r"(\w+)(?: = [^,]+)?,?")


@dataclass
class Declaration:
    kind: str
    name: str
    closing: int
    members: dict[int, str]  # source line -> field or enumerator name

    def expressions(self):
        if self.kind == "enum":
            return self.members
        offsets = {i: f"__builtin_offsetof({self.name}, {field})" for i, field in self.members.items()}
        offsets[self.closing] = f"sizeof({self.name})"
        return offsets


def declarations(lines, names):
    """Keep member names intact for source navigation and layout measurements."""
    start = None
    for i, line in enumerate(lines):
        match = START.fullmatch(line)
        if match:
            start, kind = i, match[1]
        end = END.fullmatch(line)
        if not end:
            continue
        if end[1] not in names:
            start = None
            continue
        name = end[1]
        if start is None:
            raise ValueError(f"{name}: expected a flat struct or enum")
        members = {}
        for j in range(start + 1, i):
            code = lines[j].split("//", 1)[0].strip()
            if not code or (code.startswith("/*") and code.find("*/") == len(code) - 2):
                continue
            code = OFFSET.sub("", code, count=1)
            match = (FIELD if kind == "struct" else ENUM).fullmatch(code)
            if not match:
                raise ValueError(f"{name}: unsupported declaration {code!r}")
            members[j] = match[1]
        if not members:
            raise ValueError(f"{name}: no declarations")
        yield Declaration(kind, name, i, members)
        start = None


def measure(demo, version, expressions, *, header="battle/battle_private.h"):
    """Ask the target C compiler about padding, array bounds and enum gaps.

    LLVM IR lets us read integer constants without running MIPS code or needing
    a MIPS assembler. Apple clang has the MIPS frontend but no MIPS backend.
    """
    args = [
        os.environ.get("CLANG", "clang"), "-target", "mipsel-none-elf", "-std=gnu89",
        "-x", "c", "-S", "-emit-llvm", "-o", "-", "-undef", "-fno-builtin", "-DFF7_STR",
        f"-DVERSION_{demo}", f"-Iinclude/{demo}", "-Iinclude", "-Iinclude/psxsdk",
    ]
    if version != demo:
        args.append(f"-DRETAIL_{version}")
    # Nonzero first word prevents clang from folding an all-zero array into zeroinitializer.
    source = f'#include "{header}"\nconst int ff7_layout[] = {{ sizeof(void*),\n'
    source += ",\n".join(expressions) + "\n};\n"
    result = subprocess.run(args + ["-"], input=source, text=True, capture_output=True)
    if result.returncode:
        raise ValueError(f"{version}: {result.stderr.strip()}")
    line = next((s for s in result.stdout.splitlines() if s.startswith("@ff7_layout =")), "")
    values = [int(x) for x in re.findall(r"i32 (-?\d+)", line)]
    if len(values) != len(expressions) + 1 or values[0] != 4:
        raise ValueError(f"{version}: expected {len(expressions)} MIPS constants and a 4-byte pointer")
    return values[1:]


def shared_values(demo, expressions):
    common = measure(demo, demo, expressions)
    if demo == "PREVIEWS":
        for version in RELEASES:
            release = measure(demo, version, expressions)
            for expr, a, b in zip(expressions, common, release):
                if a != b:
                    raise ValueError(f"{expr} varies across profiles: {demo}={a}, {version}={b}")
    return dict(zip(expressions, common))


def annotate(lines, closing, members, values):
    width = max(2, max(len(f"{abs(values[expr]):X}") for expr in members.values()))
    for i, expr in members.items():
        value = values[expr]
        if i == closing:
            base, sep, _ = lines[i].partition("//")
            lines[i] = (base if sep else base + " ") + f"// size:0x{value:X}"
        else:
            number = ("-" if value < 0 else "") + f"0x{abs(value):0{width}X}"
            code = OFFSET.sub("", lines[i].lstrip(), count=1)
            lines[i] = f"    /* {number} */ {code}"


def annotated_headers(demo):
    names = set(TYPES[demo].split())
    files, blocks = {}, {}
    for header in HEADERS:
        path = Path("include", demo, header)
        lines = files[path] = path.read_text().splitlines()
        for decl in declarations(lines, names):
            name = decl.name
            if name in blocks:
                raise ValueError(f"{demo}: duplicate type {name}")
            blocks[name] = (lines, decl.closing, decl.expressions())
    missing = names - blocks.keys()
    if missing:
        raise ValueError(f"{demo}: missing declarations for {', '.join(sorted(missing))}")
    expressions = [expr for _, _, members in blocks.values() for expr in members.values()]
    values = shared_values(demo, expressions)
    for lines, closing, members in blocks.values():
        annotate(lines, closing, members, values)
    return {path: "\n".join(lines) + "\n" for path, lines in files.items()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true", help="update comments in the headers")
    args = parser.parse_args()
    outputs = {}
    for demo in TYPES:
        outputs.update(annotated_headers(demo))
    stale = False
    for path, expected in outputs.items():
        current = path.read_text()
        if current == expected:
            continue
        if args.write:
            path.write_text(expected)
            print(f"updated {path}")
        else:
            stale = True
            for number, (a, b) in enumerate(zip(current.splitlines(), expected.splitlines()), 1):
                if a != b:
                    print(f"{path}:{number}: expected {b.strip()}", file=sys.stderr)
    if stale:
        sys.exit("Run tools/scripts/check_layouts.py --write and review the layout changes.")
    count = sum(len(s.split()) for s in TYPES.values())
    print(f"Checked {count} layouts and enums in {len(TYPES) + len(RELEASES)} profiles.")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError) as exc:
        sys.exit(str(exc))
