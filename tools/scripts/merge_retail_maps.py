"""Resolve configs/retail/*.json during a git merge, key by key. Run from the root after a conflicted merge.

A key changed on both sides in different ways is an error, and its file stays unmerged with our side of the key:
run discover for that version again.
"""

import json
import subprocess
from pathlib import Path


def git(*args):
    return subprocess.check_output(["git", *args], text=True)


def merge(base, ours, theirs, path, conflicts):
    if ours == theirs or theirs == base:
        return ours
    if ours == base:
        return theirs
    if not isinstance(ours, dict) or not isinstance(theirs, dict):
        conflicts.append("/".join(path))
        return ours
    base = base if isinstance(base, dict) else {}
    result = {}
    for key in [*ours, *(k for k in theirs if k not in ours)]:
        value = merge(
            base.get(key), ours.get(key), theirs.get(key), [*path, key], conflicts
        )
        if value is not None:
            result[key] = value
    return result


def drop_missing(plan, name):
    """A branch may still map a file which the other one renamed or removed."""
    for part in ("units", "assembly", "data"):
        for source in list(plan.get(part, {})):
            # The reference checkout is not part of the repository
            if source.startswith("src/") and not Path(source).exists():
                print(f"{name}: dropped {source}, run discover to map its successor")
                del plan[part][source]
    for module, units in plan.get("effects", {}).items():
        for unit in list(units):
            if not Path(f"src/retail/magic/{unit}.c").exists():
                print(f"{name}: dropped {module}/{unit}, run discover to map its successor")
                del units[unit]


def main():
    common = git("merge-base", "HEAD", "MERGE_HEAD").strip()
    conflicts = []
    for file in sorted(Path("configs/retail").glob("*.json")):
        sides = []
        for revision in (common, "HEAD", "MERGE_HEAD"):
            shown = subprocess.run(
                ["git", "show", f"{revision}:{file}"], capture_output=True, text=True
            )
            sides.append(json.loads(shown.stdout) if shown.returncode == 0 else None)
        found = []
        merged = merge(*sides, [file.stem], found)
        conflicts += found
        if merged is None:
            continue
        drop_missing(merged, file.stem)
        file.write_text(json.dumps(merged, indent=2) + "\n")
        if not found:
            git("add", str(file))
    if conflicts:
        raise SystemExit("Changed on both sides:\n" + "\n".join(conflicts))


if __name__ == "__main__":
    main()
