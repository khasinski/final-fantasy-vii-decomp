"""Lint of the names in the data of the retail maps. Run from the root after make discover-retail or verify-retail.

A table of pointers has the same bytes whatever its targets are called, so the matcher cannot find a wrong name in it.
Prints the names of models (g_*Model, g_*Model2) that do not lie on a model, and the addresses with several names in
one module. The code that magic effects share calls the data of an effect g_Magic*, next to its own name: such pairs
are left out. Some of the others are meant: shared code has a general name for a variable that the effect calls by its
use, and a minigame uses a buffer of the executable for something else.
"""

import json
import re
import struct
from collections import defaultdict
from pathlib import Path

from retail import BOOT, address_map
from retail_match import module_for

MODEL_NAME = re.compile(r"g_\w+Model\d*")
# Size of a face and its number of corners, for each list behind the vertices
ENGINE_FACES = ((16, 3), (20, 4), (20, 3), (24, 4))
ICE_FACES = ((20, 3), (24, 4))  # the blocks of ice of magic_siva, see siva_models.c
VERTEX_SIZE = 8
# Behind these addresses lie the modules that the executable and the battle load, each with its own names
LOADED = {"main": 0x800A0000, "battle": 0x801B0000}


def model_size(data, start, lists):
    """Size of the model at an offset, or None. It is the size of the vertices, the vertices and lists of faces."""
    try:
        (vertices,) = struct.unpack_from("<I", data, start)
        at = start + 4 + vertices
        if not vertices or vertices % VERTEX_SIZE:
            return None
        for size, corners in lists:
            (count,) = struct.unpack_from("<h", data, at)
            at += 4
            if count < 0:
                return None
            for _ in range(count):
                for corner in struct.unpack_from(f"<{corners}h", data, at):
                    if corner % VERTEX_SIZE or not 0 <= corner < vertices:
                        return None
                at += size
        return at - start
    except struct.error:  # beyond the end of the module
        return None


def data_names(plan):
    """Yield module, name and address of every pointer in the matched data of a map."""
    for source, groups in plan.get("data", {}).items():
        for group in groups:
            for name, address in group["symbols"].items():
                if name[0] != ".":
                    yield module_for(Path(source)), name, int(address, 16)


def code_names(plan):
    """Yield module, name and address of everything that the matched code of src/retail refers to.

    The other sources, of the demos and of the reference, have names of their own for many functions.
    """
    retail = [source for source in plan["units"] if Path(source).is_relative_to("src/retail")]
    units = [(module_for(Path(source)), plan["units"][source]) for source in retail]
    for module, effect in plan.get("effects", {}).items():
        units += [(module, unit) for unit in effect.values()]
    for module, unit in units:
        for group in unit.get("groups", [unit]):
            for name, address in group["addresses"].items():
                if name[0] != "." and name != "_gp":
                    yield module, name, int(address, 16)


def wrong_models(plan, images):
    """Names of models in the data of the effects that point to something else. images: module -> (bytes, origin)"""
    for module, name, address in sorted(set(data_names(plan))):
        if module.startswith("magic_") and MODEL_NAME.fullmatch(name):
            data, origin = images[module]
            if address < origin:  # a model of another module
                continue
            if not any(model_size(data, address - origin, lists) for lists in (ENGINE_FACES, ICE_FACES)):
                yield module, name, hex(address)


def shared_addresses(plan):
    """(module, address, names) of the addresses that have several names in the data and the code of a module."""
    names = defaultdict(set)
    for module, name, address in [*data_names(plan), *code_names(plan)]:
        if address < LOADED.get(module, 1 << 32):
            names[module, address].add(name)
    for (module, address), found in sorted(names.items()):
        own = {name for name in found if not name.startswith("g_Magic")}
        if len(found) > 1 and (len(own) != 1 or len(found) > 2):
            yield module, hex(address), sorted(found)


def read_images(version, plan):
    """Contents and origin of the effects with matched data."""
    modules = json.loads((Path("build") / version / "disc.json").read_text())["modules"]
    used = {module for module, _, _ in data_names(plan) if module.startswith("magic_")}
    return {m: (Path(modules[m]["path"]).read_bytes(), modules[m]["origin"]) for m in used}


if __name__ == "__main__":
    for version in BOOT:
        if version != "PAL_ES_REV1":  # it shares the map of PAL_ES
            plan = json.loads(address_map(version).read_text())
            for row in wrong_models(plan, read_images(version, plan)):
                print(version, "not a model:", *row)
            for row in shared_addresses(plan):
                print(version, "several names:", *row)
