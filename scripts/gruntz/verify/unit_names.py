"""gruntz.verify.unit_names - units that are not called like their source file.

    gruntz verify unit-names

A unit's name is its source's base name in lower case. The name is that of the
object, of the claim fragment and of the rows in the score ledger and the
review lists, so a source that was renamed can leave an old one behind. Every
verb finds such a unit by its source all the same (gruntz.manifest.find_unit);
this lists them for whoever renames them. A report: it always exits 0.
"""

from __future__ import annotations

from collections import Counter
from pathlib import Path
from typing import NamedTuple


class Misnamed(NamedTuple):
    unit: str
    source: str
    name: str                  # what it would be called
    obstacle: str              # why it cannot be, or ""


def misnamed(rows: list[dict]) -> list[Misnamed]:
    wanted = {row["unit"]: Path(row["source"]).stem.lower() for row in rows}
    shared = Counter(wanted.values())
    return [Misnamed(unit, row["source"], name,
                     f"{shared[name]} sources have this base name" if shared[name] > 1 else
                     "another unit has this name" if name in wanted else "")
            for row in rows for unit in (row["unit"],) for name in (wanted[unit],)
            if unit != name]


def main(argv=None) -> int:
    import argparse

    from gruntz import manifest
    argparse.ArgumentParser(
        prog="gruntz verify unit-names", description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter).parse_args(argv)
    rows = manifest.units()
    found = misnamed(rows)
    width = max((len(one.unit) for one in found), default=0)
    for one in found:
        print(f"{one.unit:<{width}}  {one.source}  -> {one.name}"
              + (f"   ({one.obstacle})" if one.obstacle else ""))
    print(f"unit-names: {len(found)} of {len(rows)} unit(s) are not called like their source")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
