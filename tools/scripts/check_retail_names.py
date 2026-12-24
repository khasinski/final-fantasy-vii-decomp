"""Lint of the retail maps: byte-equal code can still call an SDK function by a wrong name. Run from the root.

Prints the names of the USA map that the symbols of the reference checkout contradict, and in every map the names
that have several addresses, one of them in the executable. discover and verify compare the names with the
functions that matched.
"""

import json
import re
from collections import defaultdict
from pathlib import Path

from retail import BOOT, address_map, named_addresses

SYMBOLS = Path("reference/ff7-decomp/config/symbols.main.us.txt")
OVERLAYS = 0x800A0000  # the executable lies below
SDK = range(0x80034000, 0x80048000)
PLACEHOLDER = re.compile(r"(D|func|jtbl)_[0-9A-Fa-f]{8}")  # made from the address, says nothing about the name


def used_names(version):
    """Yield name, address and source of everything that the matched code refers to."""
    for source, unit in json.loads(address_map(version).read_text())["units"].items():
        for name, address in named_addresses(unit):
            yield name, int(address, 16), source


def reference_names(text):
    """Names by address."""
    names = defaultdict(set)
    for line in text.splitlines():
        match = re.match(r"\s*(\w+)\s*=\s*(0x\w+)", line)
        if match and not PLACEHOLDER.fullmatch(match[1]):
            names[int(match[2], 16)].add(match[1])
    return names


def wrong_names():
    """(name, address, names of the reference there, address of the name in the reference) -> sources"""
    reference = reference_names(SYMBOLS.read_text())
    address_of = {name: address for address, names in reference.items() for name in names}
    wrong = defaultdict(set)
    for name, address, source in used_names("USA"):
        there = tuple(sorted(reference.get(address, ())))
        if address < OVERLAYS and address_of.get(name, address) != address:
            wrong[name, hex(address), there, hex(address_of[name])].add(source)
        if address in SDK and there and name not in there:
            wrong[name, hex(address), there, ""].add(source)
    return wrong


def ambiguous_names(version):
    """Names with several addresses. Overlays may share one, but the executable is always loaded."""
    places = defaultdict(lambda: defaultdict(list))
    for name, address, source in used_names(version):
        places[name][address].append(source)
    for name, found in places.items():
        if len(found) > 1 and min(found) < OVERLAYS and name != "_gp":
            yield name, {hex(address): sources[:3] for address, sources in found.items()}


if __name__ == "__main__":
    for key, sources in sorted(wrong_names().items()):
        print(key, len(sources), sorted(sources)[:3])
    for version in BOOT:
        if version != "PAL_ES_REV1":  # it shares the map of PAL_ES
            for name, found in ambiguous_names(version):
                print(version, name, found)
