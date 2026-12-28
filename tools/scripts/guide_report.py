"""Build the local Perfect Guide comparison from the user's data track."""

import base64
import json
import struct
import zlib
from pathlib import Path

from disc_compare import images
from guide_assets import monster_image, monster_tables
from retail import ROOT, header, read_directory, read_extent


def string(data):
    return data.partition(b"\0")[0].decode("cp932")


def report(exe, mlist, archive):
    records, areas, tables = monster_tables(mlist)
    names = [string(records[i:i + 32]) for i in range(0, len(records), 724)]
    result = {"names": names, "tables": tables, "cards": []}
    # Validate the archive index against every stream, including those absent from a sort.
    for index in range(len(names)):
        start, tim = monster_image(exe, archive, index)
        if index not in (48, 49):
            continue
        row = records[724 * index:724 * (index + 1)]
        area = struct.unpack_from("<I", row, 664)[0]
        if struct.unpack_from("<IHHHH", tim, 532)[3:] != (256, 240):
            raise ValueError("unexpected texture dimensions")
        result["cards"].append(dict(
            id=index, area=string(areas[area * 32:area * 32 + 32]), areaID=area, offset=hex(start),
            stats=[string(row[a:b]) for a, b in ((32, 36), (36, 46), (46, 52), (52, 60), (60, 66), (66, 72))],
            tim=base64.b64encode(zlib.compress(tim, 9)).decode("ascii"),
        ))
    return result


def main():
    path = images(ROOT / "disc")["GUIDE", 4]
    with path.open("rb") as f:
        boot, entries = read_directory(f)
        exe = read_extent(f, *entries[boot])
        if boot != "SLPS_010.60" or header(exe)[0] != 0x80010200:
            raise ValueError("expected Perfect Guide")
        data = report(exe, read_extent(f, *entries["TEXT/MLIST.LPK"]), read_extent(f, *entries["NPK_MON.NPK"]))
    page = Path(__file__).with_name("guide_report.html").read_text()
    dest = ROOT / "docs/local/perfect-guide.html"
    dest.parent.mkdir(exist_ok=True, parents=True)
    dest.write_text(page.replace("/*DATA*/", json.dumps(data, ensure_ascii=False).replace("<", "\\u003c")))
    print(f"{dest} · {len(data['names'])} records and textures checked")


if __name__ == "__main__":
    main()
