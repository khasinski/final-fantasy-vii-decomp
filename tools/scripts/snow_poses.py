"""Cross-check the fixed SNOBO script tables against verified code and pose data."""

import hashlib
import struct
from pathlib import Path

POSE_SIZE = 29 * 4
COMMANDS = 64 * 64


def inspect_table(info, plan, report, module):
    """Return reference counts and records. Keep the records out of the HTML."""
    data = Path(info["path"]).read_bytes()
    if hashlib.sha1(data).hexdigest() != plan["modules"][module]:
        raise ValueError(f"{module}: unexpected overlay hash")
    origin = info["origin"]
    symbols = {}
    addresses = {}
    for unit in ("script", "pose", "record", "interpolate", "motion", "course"):
        source = f"src/retail/{module}/{unit}.c"
        (match,) = (m for m in report["matches"] if m["source"] == source)
        base = origin + int(match["offset"], 16)
        for name, (offset, size) in match["symbols"].items():
            symbols[name] = (base + offset, size)
        for name, value in plan["units"][source]["addresses"].items():
            if name != ".text" and addresses.setdefault(name, int(value, 16)) != int(
                value, 16
            ):
                raise ValueError(f"{module}: inconsistent {name}")
    for name in ("SnowBeginPose", "SnowCopyPose", "SnowUpdatePose"):
        if addresses[name] != symbols[name][0]:
            raise ValueError(f"{module}: wrong target for {name}")

    def offset(name):
        pos = addresses[name] - origin
        if not 0 <= pos < len(data):
            raise ValueError(f"{module}: {name} outside overlay")
        return pos

    table = struct.unpack_from("<14I", data, offset("g_SnowScriptHandlers"))
    handlers = sorted(
        addr for name, (addr, _) in symbols.items() if name.startswith("SnowScript")
    )
    start, size = symbols["SnowScriptSetPose"]
    if list(table) != handlers or table[1] != start:
        raise ValueError(f"{module}: unexpected script dispatch table")

    # Look for J, JAL and literal pointers, including calls outside matched ranges.
    begin = symbols["SnowBeginPose"][0]
    direct = {
        begin,
        0x08000000 | ((begin >> 2) & 0x3FFFFFF),
        0x0C000000 | ((begin >> 2) & 0x3FFFFFF),
    }
    calls = [
        origin + i * 4
        for i, (word,) in enumerate(struct.iter_unpack("<I", data))
        if word in direct
    ]
    if len(calls) != 1 or not start <= calls[0] < start + size:
        raise ValueError(f"{module}: review other pose references")

    first = offset("g_SnowPoses")
    end = offset("g_SnowOffsets")
    count, remainder = divmod(end - first, POSE_SIZE)
    script = offset("g_SnowScripts")
    if remainder or count <= 0 or offset("g_SnowRider") - script != COMMANDS * 4 + 4:
        raise ValueError(f"{module}: unexpected fixed table layout")
    records = [data[i : i + POSE_SIZE] for i in range(first, end, POSE_SIZE)]
    refs = [0] * count
    for op, index, _, _ in struct.iter_unpack(
        "4B", data[script : script + 4 * COMMANDS]
    ):
        if op >= len(table):
            raise ValueError(f"{module}: unknown opcode {op}")
        if op == 1:
            if index >= count:
                raise ValueError(f"{module}: invalid pose {index}")
            refs[index] += 1
    return {"offset": first, "refs": refs}, records


def compare_poses(profiles):
    """Check all fixed layouts, including the second course on the JP disc."""
    results = {}
    records = {}
    for version, (disc, plan, report) in profiles.items():
        for module in ("snobo", "snobo2") if version == "JP" else ("snobo",):
            key = version if module == "snobo" else "JP2"
            results[key], records[key] = inspect_table(
                disc["modules"][module], plan, report, module
            )
    usa = set(records["USA"])
    jp = records["JP"]
    skipped = [i for i, n in enumerate(results["JP"]["refs"]) if not n]
    extra = {jp[i] for i in skipped}
    if not (
        len(jp) == 209
        and len(skipped) == 92
        and len(extra) == 86
        and not extra & usa
        and set(jp) == usa | extra
        and results["JP"]["refs"] == results["JP2"]["refs"]
        and all(records["JP2"][i] == jp[i] for i in skipped)
        and all(
            len(results[v]["refs"]) == 117 and all(results[v]["refs"])
            for v in profiles
            if v != "JP"
        )
        and all(sum(row["refs"]) == 233 for row in results.values())
    ):
        raise ValueError("Snowboard pose comparison changed. Review the report.")
    return {key: results[key] for key in ("JP", "JP2", "USA")}
