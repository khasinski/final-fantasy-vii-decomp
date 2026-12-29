"""Find the definition behind a demo, retail or effect build without extracting a disc.

Index the authored source including both arms of conditionals. Profile membership
is at the translation unit level. Only the linked image answers which code was built.
"""

import argparse
import json
import os
import re
import subprocess
from collections import defaultdict
from functools import cache
from pathlib import Path

from check_layouts import HEADERS, TYPES, declarations
from lint import TYPE
from overlay_io import overlay_sources
from retail import BOOT, ROOT, address_map

DEMOS = ("SAMPLER", "PREVIEWS")
INCLUDE = re.compile(r'^\s*(?:#\s*|\.)include\s*["<]([\w./-]+)[">]', re.M)
MACRO = re.compile(r"^#define\s+([A-Z][A-Z_0-9]+)\b", re.M)
LABEL = re.compile(r"^(?:glabel|\.globl|\.global)\s+(\w+)", re.M)
PROTOTYPE = re.compile(r"^(?!typedef\b|static\b)[A-Za-z_][\w* ]*?[ *](\w+)\([^;{}]*?\)\s*;", re.M)
# Stop at the first body, even when it contains no semicolon. In old-style
# definitions the declarations of the parameters follow the closing parenthesis.
FUNCTION = re.compile(
    r"^(?!typedef\b|else\b)[A-Za-z_][\w* ]*?[ *](\w+)\([^;{}]*\)"
    r"(?:[ \t]*\n[A-Za-z_][\w*, \t]*;)*\s*\{", re.M
)
IDENTIFIER = re.compile(r"\b[A-Za-z_]\w*\b")
NON_CODE = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|//[^\n]*|/\*.*?\*/', re.S)


# A reading order across modules. Each entry is a function, not an inferred call edge.
GUIDES = {
    "Perfect Guide": [
        "GuideMain", "GuideInit", "GuideIndexFiles", "GuideInitRenderer", "GuideConfigure", "GuideStart",
        "GuideSavePage", "GuideRestorePage", "GuideRequestPage", "GuideRun",
        "GuideFrameLoop", "GuideBeginFrame", "GuidePollInput", "GuideAdjustDisplay", "GuideSwapBuffers",
        "GuideUnpackChunk", "GuideListMonsters",
    ],
    "Super Nova": [
        "MagicWaitForSuperNova", "MagicRunSuperNova", "MagicFlipPage",
        "MagicStartSuperNovaSort", "MagicSortSuperNovaFaces",
        "MagicSeedSuperNovaSky", "MagicDrawSuperNovaSky", "MagicDrawSuperNovaBackdrop",
        "MagicBreakSuperNovaRings", "MagicMoveSuperNovaFaces", "MagicPulseWhite",
        "MagicFadeFromWhite", "MagicSpawnSuperNovaStar", "MagicDrawSuperNovaStars",
    ],
    "Joining the party": [
        "JoinParty", "LoadLevelUpRow", "InitLevelUpRow", "SelectGrowthTierAndCalcExp", "GiveExp",
        "RollGrowthRank", "GrowStat", "GrowMaxHp", "GrowMaxMp", "StoreLevelUpRow",
    ],
    "Battle rewards and Limits": [
        "BattleResultsMain", "LearnLimitBreaks", "GivePartyMemberExp", "GiveReserveExp",
        "SysResultsExpInit", "SysResultsExpUpdate", "CommitBattleResults", "SysAddBattleEarnedItems",
    ],
    "Linked materia": [
        "SysInitPlayerStatFromMateria", "SysApplyLinkedSlots", "SysResolveSupportPair",
        "SysApplySupportMateria", "SysAddPairWithElemental", "SysAddPairWithAddedEffect",
    ],
    "AP and mastery": [
        "LearnEnemySkills", "SysGiveApToEquippedMateria", "SysUnpackMateria",
        "SysGetMateriaActivatedStars", "SysAddMateriaReplacingLowest", "SysPushObtainedMateria",
    ],
    "Yuffie encounters": [
        "WorldUpdateEncounter", "WorldSelectBattle", "WorldRandom", "WorldCanMeetYuffie",
        "SysGetCloudLevel", "WorldStartBattle", "WorldSetBattleToLoad", "WorldSetFieldToLoad",
    ],
    "Dialogue and choices": [
        "FieldEventOpcodeCycle", "OpcodeFuncMes", "DialogUpdateMessage", "OpcodeFuncAsk",
        "FieldEventReadMemoryU8", "DialogUpdateAsk", "FieldEventWriteMemoryU8", "DialogShrinkWindow",
    ],
    "AI target selection": [
        "BattleOpcodeCycle", "BattleScriptResolveAddr", "BattleOpcodeReadVal", "BattleOpcodeStoreVal",
        "BattleOpcodeLoadVal", "BattleScriptCollapseSet", "BattleOpcodeWriteVal", "BattleQueueOpcodeAction",
    ],
    "Knights of the Round": [
        "MagicUpdateKnights", "MagicLoadKnightFile", "MagicStartKnight", "MagicUpdateKnight3",
        "MagicCastKnight3", "MagicUpdateKnight4", "MagicQueueKnightDamage", "MagicUpdateArthur", "MagicDrawShatter",
    ],
    "Snowboard ghost": [
        "SnowRecordGhostFrame", "SnowRecordTrial", "SnowMainFadeToRestart", "SnowSaveGhost", "SnowUpdateGhost",
    ],
}


def blank(match):
    return "\n" * match[0].count("\n")


def symbols(text, suffix):
    """Definition kind, name and line. Keep each overlay's local definitions separate."""
    code = NON_CODE.sub(blank, text)
    if suffix == ".s" or (suffix == ".inc" and LABEL.search(code)):
        patterns = [("assembly", LABEL)]
    else:
        patterns = [("function", FUNCTION), ("type", TYPE), ("macro", MACRO)]
    guards = set(re.findall(r"^#ifndef (\w+)\n#define \1$", code, re.M))
    for kind, pattern in patterns:
        for m in pattern.finditer(code):
            if kind == "macro" and m[1] in guards:
                continue
            yield kind, m[1], code.count("\n", 0, m.start(1)) + 1
            if kind == "type" and m[0].startswith("typedef enum"):
                body = code[m.start():m.end()]
                for value in re.finditer(r"^\s*([A-Z][A-Z_0-9]+)\b", body, re.M):
                    yield "enum", value[1], code.count("\n", 0, m.start() + value.start(1)) + 1


def prototypes(text):
    """External function declarations in a header, including multiline declarations."""
    code = NON_CODE.sub(blank, text)
    for match in PROTOTYPE.finditer(code):
        yield match[1], code.count("\n", 0, match.start(1)) + 1, " ".join(match[0].split())


def included_prototypes(path, names, headers, includes, parents=()):
    """Follow direct and indirect includes once, even when headers include each other."""
    found = defaultdict(list)
    seen = {path}
    pending = [*includes.get(path, ()), *parents]
    while pending:
        child = pending.pop()
        if child in seen:
            continue
        seen.add(child)
        pending.extend(includes.get(child, ()))
        for name, line, text in headers.get(child, ()):
            if name in names:
                found[name].append([str(child), line, text])
    return {name: sorted(found[name]) for name in sorted(found)}


def fields(path, lines):
    """Use the same set of stable binary layouts as check-layouts."""
    demo = path.parts[1]
    if path.parts[0] != "include" or demo not in TYPES or str(path.relative_to(Path("include", demo))) not in HEADERS:
        return
    for decl in declarations(lines, TYPES[demo].split()):
        if decl.kind == "struct":
            for i, field in decl.members.items():
                yield "field", f"{decl.name}.{field}", i + 1


def build_units():
    """Version, overlay name and translation unit. Effects can share a source."""
    for demo in DEMOS:
        for path in Path("src", demo, "main").glob("*"):
            yield demo, "main", path
        for cfg in Path("configs", demo, "overlays").glob("*.yaml"):
            for path in overlay_sources(demo, cfg.stem).glob("*"):
                yield demo, cfg.stem, path
    for unit in json.loads(Path("configs/GUIDE/main.json").read_text())["units"]:
        yield "GUIDE", "main", Path("src/GUIDE", unit + ".c")
    for config in sorted(Path("configs/SNOVA").glob("*.json")):
        for unit in json.loads(config.read_text())["units"]:
            yield config.stem, "snova", Path("src/retail/magic", unit + ".c")
    for version in BOOT:
        plan = json.loads(address_map(version).read_text())
        for part in ("units", "assembly", "data"):
            for name in plan[part]:
                path = Path(name)
                yield version, path.parent.name, path
        for module, units in plan["effects"].items():
            for unit in units:
                yield version, module, Path("src/retail/magic", unit + ".c")


def dependency(path, name, demo, paths):
    """Resolve direct project includes against the header tree for the build."""
    local = Path(os.path.normpath(path.parent / name))
    search = (local, Path("include", demo, name), Path("include", name))
    if path.suffix in (".s", ".inc"):
        search = (Path(name), *search)
    for candidate in search:
        if candidate in paths:
            return candidate


def catalogue():
    tracked = subprocess.check_output(["git", "ls-files", "src", "include"], text=True).splitlines()
    paths = {Path(p) for p in tracked if "/psxsdk/" not in p and p.endswith((".c", ".h", ".s", ".inc"))}
    profiles = defaultdict(lambda: defaultdict(set))
    includes, uses = defaultdict(set), defaultdict(set)
    directives, headers = {}, {}
    functions = defaultdict(set)
    rows = []
    for path in sorted(paths):
        text = path.read_text()
        directives[path] = INCLUDE.findall(text)
        if path.suffix == ".h":
            headers[path] = list(prototypes(text))
        lines = text.splitlines()
        definitions = list(symbols(text, path.suffix))
        definitions.extend(fields(path, lines))
        if not definitions:
            # Thin wrappers and data-only files are entrances to the include tree.
            rows.append([path.name, "file", str(path), 1, ""])
        for kind, name, line in definitions:
            if kind == "function" and not lines[line - 1].startswith("static "):
                functions[path].add(name)
            start = line - 1
            while start and lines[start - 1].startswith("// ") and line - start < 5:
                start -= 1
            excerpt = "\n".join(lines[start:line]).strip()
            rows.append([name, kind, str(path), line, excerpt])
        if path.suffix in (".c", ".h") or (path.suffix == ".inc" and not LABEL.search(text)):
            for word in set(IDENTIFIER.findall(NON_CODE.sub(blank, text))):
                uses[word].add(str(path))

    @cache
    def children(path, demo):
        result = set()
        for name in directives[path]:
            included = dependency(path, name, demo, paths)
            if included:
                result.add(included)
        includes[path].update(result)
        return result

    for version, module, path in build_units():
        if path.suffix not in (".c", ".s") or path not in paths:
            continue
        demo = version if version in DEMOS else "PREVIEWS"
        pending = [path]
        while pending:
            current = pending.pop()
            if module in profiles[current][version]:
                continue
            profiles[current][version].add(module)
            pending.extend(children(current, demo))
    # Function fragments see declarations from the enclosing compilation unit.
    parents = defaultdict(set)
    for parent, children_used in includes.items():
        for child in children_used:
            if child.suffix == ".inc" and functions.get(child):
                parents[child].add(parent)
    files = {}
    for path in sorted(paths):
        files[str(path)] = {
            "builds": {v: sorted(names) for v, names in profiles[path].items()},
            "includes": [str(child) for child in sorted(includes[path])],
        }
        if functions.get(path):
            found = included_prototypes(path, functions[path], headers, includes, parents[path])
            if found:
                files[str(path)]["prototypes"] = found
    names = {row[0] for row in rows}
    refs = {name: sorted(uses[name]) for name in sorted(names) if uses[name]}
    count = sum(row[1] != "file" for row in rows)
    return {"symbols": sorted(rows), "files": files, "references": refs, "definitions": count, "guides": GUIDES}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("query", nargs="?", help="part of a symbol or source path, ignoring case")
    parser.add_argument("-v", "--version", choices=[*DEMOS, *BOOT, "GUIDE"])
    parser.add_argument("--html", action="store_true", help="build the offline browser in docs/local")
    args = parser.parse_args()
    if not (args.query or args.html):
        parser.error("give a name or --html")
    os.chdir(ROOT)
    data = catalogue()
    if args.html:
        template = Path(__file__).with_suffix(".html").read_text()
        page = Path("docs/local/sources.html")
        page.parent.mkdir(parents=True, exist_ok=True)
        payload = json.dumps(data, separators=(",", ":")).replace("<", "\\u003c")
        page.write_text(template.replace("@@INDEX@@", payload))
        print(f"{page} · {data['definitions']} definitions")
    if args.query:
        found = False
        for name, kind, path, line, _ in data["symbols"]:
            builds = data["files"][path]["builds"]
            if args.version and args.version not in builds:
                continue
            if args.query.casefold() in f"{name} {path}".casefold():
                print(f"{path}:{line}  {kind} {name}  {' '.join(builds)}".rstrip())
                found = True
        if not found:
            raise SystemExit("No definition found")


if __name__ == "__main__":
    main()
