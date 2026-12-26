#!/usr/bin/env python3
"""Recalculate objdiff's overall and category fuzzy scores from the unit scores."""

import json
import math
import sys
from pathlib import Path


def update_fuzzy_percent(measures: dict, units: list[dict]) -> None:
    # objdiff encodes byte counts as strings and omits zero values.
    total_code = int(measures.get("total_code", 0))
    if not total_code:
        return

    weighted_sum = math.fsum(
        int(unit["measures"].get("total_code", 0))
        * unit["measures"].get("fuzzy_match_percent", 0.0)
        for unit in units
    )
    measures["fuzzy_match_percent"] = weighted_sum / total_code


def main(path: Path) -> None:
    report = json.loads(path.read_bytes())
    units = report["units"]
    update_fuzzy_percent(report["measures"], units)
    for category in report.get("categories", []):
        members = [
            unit
            for unit in units
            if category["id"] in unit.get("metadata", {}).get("progress_categories", [])
        ]
        update_fuzzy_percent(category["measures"], members)

    path.write_text(
        json.dumps(report, ensure_ascii=False, separators=(",", ":")), encoding="utf-8"
    )


if __name__ == "__main__":
    main(Path(sys.argv[1]))
