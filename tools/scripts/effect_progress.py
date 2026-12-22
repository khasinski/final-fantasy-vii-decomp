"""Measure verified shared MAGIC functions with and without repeated code."""

import hashlib
from pathlib import Path

from elftools.elf.elffile import ELFFile


def function_bytes(row, text):
    """Require a full partition: neither padding nor aliases can inflate this count."""
    end = 0
    for name, (offset, size) in sorted(
        row["symbols"].items(), key=lambda item: item[1]
    ):
        if offset != end or size <= 0 or offset + size > len(text):
            raise ValueError(f"{row['source']}: invalid bounds for {name}")
        end += size
        yield name, text[offset:end]
    if end != len(text) or end != row["bytes"]:
        raise ValueError(f"{row['source']}: incomplete function coverage")


def effect_progress(profiles, root):
    """Compare actual bytes, retaining addresses in the linked measurement."""
    linked = set()
    other = set()
    objects = set()
    names = set()
    instances = total = 0
    for version, (disc, plan, report) in profiles.items():
        binaries = {}
        compiled = {}
        seen = set()
        for row in report["matches"]:
            source = row["source"]
            module = row["module"]
            if module not in binaries:
                data = (root / disc["modules"][module]["path"]).read_bytes()
                if hashlib.sha1(data).hexdigest() != plan["modules"][module]:
                    raise ValueError(f"{version}: unexpected {module} hash")
                binaries[module] = data
            start = int(row["offset"], 16)
            code = binaries[module][start : start + row["bytes"]]
            if not source.startswith("src/retail/magic/"):
                if "function" in row:
                    other.add(code)
                else:
                    for offset, size in row["symbols"].values():
                        other.add(code[offset : offset + size])
                continue
            seen.add(module)
            if source not in compiled:
                obj = (
                    root
                    / "build"
                    / version
                    / "units/retail/magic"
                    / (Path(source).name + ".o")
                )
                with obj.open("rb") as f:
                    compiled[source] = ELFFile(f).get_section_by_name(".text").data()
            for name, body in function_bytes(row, code):
                linked.add(body)
                names.add(name)
                instances += 1
                total += len(body)
            for _, body in function_bytes(row, compiled[source]):
                objects.add(body)
        if seen != plan.get("effects", {}).keys():
            raise ValueError(f"{version}: missing MAGIC matches")
    return {
        "total": total,
        "instances": instances,
        "names": len(names),
        "linked": sum(map(len, linked)),
        "overlap": sum(map(len, linked & other)),
        "newLinked": sum(map(len, linked - other)),
        "compiled": sum(map(len, objects)),
        "linkedVariants": len(linked),
        "objectVariants": len(objects),
    }
