#!/usr/bin/env python3
"""The map of the places played (#225): Natural Earth's countries, made into the file the program ships.

    tools/make_world_map.py ZIP [OUT]

ZIP is Natural Earth's "Admin 0 - Countries" at 1:110m, as its site gives it:
    https://naciscdn.org/naturalearth/110m/cultural/ne_110m_admin_0_countries.zip
(version 5.1.1: SHA-256 0f243aeac8ac6cf26f0417285b0bd33ac47f1b5bdb719fd3e0df37d03ea37110). Natural Earth is in the
public domain (https://www.naturalearthdata.com/about/terms-of-use/). OUT defaults to study/data/countries-110m.txt.

The file written is text, one country after another, the largest first (so that a country inside another, Lesotho in
South Africa, is drawn after it and found first under the mouse):

    # comments
    FRA France                     a country: Natural Earth's ADM0_A3 code and its long name (NAME_LONG)
     -178,5094 -12,5065 ...        one of its outer rings: longitude,latitude in hundredths of a degree

Only the outer rings are kept (a hole's country is drawn over it), the ring's last point (its first again) left out,
and Antarctica left out (no game is played there). The shapefile is read here without any library: its .shp polygons
and its .dbf attributes, from the zip.
"""

import io
import struct
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
STEM = "ne_110m_admin_0_countries"


def read_dbf(data):
    """The records of a dBASE file, as dictionaries of their fields' text."""
    count, header_size, record_size = struct.unpack("<IHH", data[4:12])
    fields = []
    at = 32
    while data[at] != 0x0D:
        name = data[at : at + 11].split(b"\0", 1)[0].decode("ascii")
        size = data[at + 16]
        fields.append((name, size))
        at += 32
    records = []
    for r in range(count):
        start = header_size + r * record_size
        if data[start] == 0x2A:  # deleted
            continue
        at = start + 1
        row = {}
        for name, size in fields:
            row[name] = data[at : at + size].decode("utf-8", "replace").strip(" \0")
            at += size
        records.append(row)
    return records


def read_shp(data):
    """The polygons of a shapefile: for each record, its rings as lists of (x, y)."""
    shapes = []
    at = 100
    while at + 8 <= len(data):
        _, words = struct.unpack(">ii", data[at : at + 8])
        content = data[at + 8 : at + 8 + words * 2]
        at += 8 + words * 2
        kind = struct.unpack("<i", content[:4])[0]
        if kind == 0:
            shapes.append([])
            continue
        if kind != 5:
            raise SystemExit(f"a shape of type {kind}: polygons only")
        parts, points = struct.unpack("<ii", content[36:44])
        starts = list(struct.unpack(f"<{parts}i", content[44 : 44 + 4 * parts])) + [points]
        xy = struct.unpack(f"<{2 * points}d", content[44 + 4 * parts : 44 + 4 * parts + 16 * points])
        rings = []
        for p in range(parts):
            rings.append([(xy[2 * i], xy[2 * i + 1]) for i in range(starts[p], starts[p + 1])])
        shapes.append(rings)
    return shapes


def signed_area(ring):
    return sum(x0 * y1 - x1 * y0 for (x0, y0), (x1, y1) in zip(ring, ring[1:] + ring[:1])) / 2


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    source = Path(sys.argv[1])
    out = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "study" / "data" / "countries-110m.txt"
    with zipfile.ZipFile(source) as z:
        names = {Path(n).name: n for n in z.namelist()}
        shp = z.read(names[STEM + ".shp"])
        dbf = z.read(names[STEM + ".dbf"])
        version = z.read(names[STEM + ".VERSION.txt"]).decode().strip() if STEM + ".VERSION.txt" in names else "?"
    records = read_dbf(dbf)
    shapes = read_shp(shp)
    if len(records) != len(shapes):
        raise SystemExit(f"{len(records)} records for {len(shapes)} shapes")

    countries = []
    for record, rings in zip(records, shapes):
        code = record["ADM0_A3"]
        if code == "ATA":
            continue
        kept = []
        area = 0.0
        for ring in rings:
            if ring and ring[0] == ring[-1]:
                ring = ring[:-1]
            a = signed_area(ring)
            if a >= 0:  # counter-clockwise in a shapefile: a hole
                continue
            points = []
            for x, y in ring:
                p = (round(x * 100), round(y * 100))
                if not points or points[-1] != p:
                    points.append(p)
            if len(points) >= 3:
                kept.append(points)
                area += -a
        if kept:
            countries.append((area, code, record["NAME_LONG"] or record["NAME"], kept))
    countries.sort(key=lambda c: -c[0])

    lines = [
        f"# Natural Earth, Admin 0 - Countries, 1:110m, version {version}: public domain (naturalearthdata.com).",
        f"# Made by tools/make_world_map.py from {source.name}; do not edit by hand.",
        "# A country: its ADM0_A3 code and name; then its outer rings, longitude,latitude in hundredths of a degree.",
    ]
    points = 0
    for _, code, name, rings in countries:
        lines.append(f"{code} {name}")
        for ring in rings:
            lines.append(" " + " ".join(f"{x},{y}" for x, y in ring))
            points += len(ring)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
    print(f"{out}: {len(countries)} countries, {points} points, {out.stat().st_size} bytes")


if __name__ == "__main__":
    main()
