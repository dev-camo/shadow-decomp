"""Verify the PS2 link and coverage before publishing objdiff's unmodified report."""

import argparse
import json
import re
import shutil
from collections import Counter, defaultdict
from pathlib import Path

from elftools.elf.elffile import ELFFile

CODE = (".text", ".init")


def check_ranges(split: dict, image: Path) -> tuple[int, bytes]:
    # The retail ELF has one nonempty load segment, including the zero-filled tail.
    with image.open("rb") as file:
        elf = ELFFile(file)
        (segment,) = (seg for seg in elf.iter_segments("PT_LOAD") if seg["p_memsz"])
        start = segment["p_vaddr"]
        end = start + segment["p_memsz"]
        data = segment.data()
        if len(data) != segment["p_memsz"]:
            raise ValueError("Expected the whole load segment in the original file")

    spans = [
        (section["address"], section["size"], unit["name"])
        for unit in split["units"]
        for section in unit["sections"]
    ]
    position = start
    for address, size, name in sorted(spans):
        if address != position or size <= 0:
            raise ValueError(f"{name}: expected a range starting at 0x{position:X}")
        position += size
    if position != end:
        raise ValueError(f"Ranges end at 0x{position:X}, expected 0x{end:X}")
    return start, data


def check_measures(unit: dict) -> Counter:
    counts = Counter()
    for key, value in unit["measures"].items():
        if key.endswith("_percent"):
            if not 0 <= value <= 100:
                raise ValueError(f"{unit.get('name', 'Total')}: invalid {key}")
        else:
            counts[key] = int(value)
    for field in ("code", "data", "functions", "units"):
        total = counts[f"total_{field}"]
        for prefix in ("matched", "complete"):
            key = f"{prefix}_{field}"
            count = counts[key]
            if not 0 <= count <= total:
                raise ValueError(f"{prefix} {field} exceeds the unit's size")
            # The tracker displays objdiff's percentages when present. Allow for
            # single-precision rounding and skip the empty-section convention.
            percent = unit["measures"].get(f"{key}_percent")
            if (
                total
                and percent is not None
                and abs(percent - 100 * count / total) > 1e-5
            ):
                raise ValueError(f"{key} percentage disagrees with its count")
    return counts


def read_map(path: Path) -> dict:
    # The map names the input file for each retained symbol, including weak
    # copies. A section marker has size zero and says nothing about ownership.
    rows = re.findall(
        r"^ +([0-9A-Fa-f]+) +([0-9A-Fa-f]+) +(\.\w+) +.*\t\(([^)]+)\)$",
        path.read_text(encoding="utf-8", errors="replace"),
        re.MULTILINE,
    )
    owners = defaultdict(set)
    for address, size, section, owner in rows:
        if int(size, 16):
            owners[owner].add((section, int(address, 16), int(size, 16)))
    return owners


def check_ownership(entry, placements, image, linked_from_source: bool) -> None:
    # Both the compiled object and the split object have the same basename.
    # The response file tells us which one was passed to the linker. The map
    # tells us if some other file supplied the bytes at the expected address.
    spans = {s["name"]: s for s in entry["sections"]}
    covered = defaultdict(list)
    for section, start, size in placements:
        span = spans.get(section)
        if (
            not span
            or start < span["address"]
            or start + size > span["address"] + span["size"]
        ):
            raise ValueError(
                f"{entry['name']}: unexpected {section} placement at 0x{start:X}"
            )
        covered[section].append((start, size))

    if not linked_from_source:
        return
    # Require a contribution for every data range credited to source. The
    # linker can insert zero padding between symbols and at the end.
    # The largest alignment in the linker script is 128 bytes.
    origin, data = image
    for section, span in spans.items():
        if section in CODE:
            continue
        pos = span["address"]
        end = pos + span["size"]
        if not covered[section]:
            raise ValueError(f"{entry['name']}: missing {section} contribution")
        for start, size in sorted(covered[section]) + [(end, 0)]:
            if not 0 <= start - pos < 128 or any(data[pos - origin : start - origin]):
                raise ValueError(
                    f"{entry['name']}: inconsistent data owner at 0x{pos:X}"
                )
            pos = start + size


def check_sections(entry, unit) -> None:
    # objdiff omits zero sizes. GNU as can add empty .data and .bss sections.
    expected = Counter((s["name"], s["size"]) for s in entry["sections"])
    actual = Counter(
        (s["name"], int(s["size"])) for s in unit["sections"] if s.get("size")
    )
    if expected != actual:
        raise ValueError(f"{unit['name']}: sections differ from the split")
    code = sum(s["size"] for s in entry["sections"] if s["name"] in CODE)
    data = sum(s["size"] for s in entry["sections"] if s["name"] not in CODE)
    if code != entry["code_size"] or data != entry["data_size"]:
        raise ValueError(f"{unit['name']}: inconsistent sizes in the split")


def check_scores(unit: dict, counts: Counter, compared: bool) -> None:
    # The tracker displays individual scores as well as the totals. objdiff
    # counts a whole function or data section when it scores exactly 100%.
    functions = unit.get("functions", [])
    limit = 100 if compared else 0
    for item in functions + unit["sections"]:
        if not 0 <= item.get("fuzzy_match_percent", 0) <= limit:
            raise ValueError(f"{unit['name']}: invalid score for {item['name']}")
    matched = [f for f in functions if f.get("fuzzy_match_percent") == 100]
    data = sum(
        int(s.get("size", 0))
        for s in unit["sections"]
        if s["name"] not in CODE and s.get("fuzzy_match_percent") == 100
    )
    if (
        len(matched) != counts["matched_functions"]
        or sum(int(f["size"]) for f in matched) != counts["matched_code"]
        or data != counts["matched_data"]
    ):
        raise ValueError(f"{unit['name']}: scores disagree with match totals")


def check_code(entry, unit, image, placements) -> None:
    # A file can have both .text and .init. Function addresses in a report
    # start at zero in each. Use the target symbol table to tell them apart.
    code = {s["name"]: s for s in entry["sections"] if s["name"] in CODE}
    functions = defaultdict(list)
    if code:
        with Path(entry["object"]).open("rb") as file:
            elf = ELFFile(file)
            sections = {elf.get_section_index(name): name for name in code}
            for sym in elf.get_section_by_name(".symtab").iter_symbols():
                if sym["st_info"]["type"] == "STT_FUNC" and sym["st_size"]:
                    section = sections[sym["st_shndx"]]
                    functions[section].append(
                        (sym["st_value"], sym["st_size"], sym.name)
                    )

    expected = Counter()
    origin, data = image
    for name, span in code.items():
        address = span["address"]
        end = span["size"]
        pos = 0
        # Some routines are aligned to 64 bytes. The end of .text can
        # have up to 127 bytes of zero fill. None earns code credit.
        start = address - origin
        for offset, size, symbol in sorted(functions[name]) + [(end, 0, "")]:
            gap = offset - pos
            limit = 128 if offset == end else 64
            if not 0 <= gap < limit or any(data[start + pos : start + offset]):
                raise ValueError(
                    f"{unit['name']}: unaccounted code at 0x{address + pos:X}"
                )
            if size:
                expected[symbol, offset, size] += 1
                if (name, address + offset, size) not in placements:
                    raise ValueError(
                        f"{unit['name']}: missing link map entry for {symbol}"
                    )
            pos = offset + size

    actual = Counter(
        (fn["name"], int(fn["address"]), int(fn["size"]))
        for fn in unit.get("functions", [])
    )
    if expected != actual:
        raise ValueError(f"{unit['name']}: functions differ from the split object")


def check_pairs(obj: Path, unit: dict, project_unit: dict, linked: bool) -> None:
    # objdiff can give a missing function full credit in a completed unit.
    # For a partial unit, require a counterpart for every positive score,
    # allowing a different size until the function matches.
    with obj.open("rb") as file:
        elf = ELFFile(file)
        # Both tools emit ELF. A split object copied into src must not earn credit.
        comment = elf.get_section_by_name(".comment")
        if not comment or not comment.data().startswith(b"MW MIPS C Compiler"):
            raise ValueError(f"{obj}: expected a PS2 compiler object")
        sections = {s.name for s in elf.iter_sections() if s.data_size}
        symbols = elf.get_section_by_name(".symtab")
        compiled = Counter(
            (sym.name, sym["st_size"])
            for sym in symbols.iter_symbols()
            if sym["st_info"]["type"] == "STT_FUNC"
            and sym["st_size"]
            and sym["st_shndx"] != "SHN_UNDEF"
        )
    mappings = project_unit.get("symbol_mappings", {})
    # Count by name as well as by size so a partial match and a full
    # match cannot claim the same definition.
    available = Counter(name for name, _ in compiled.elements())
    for fn in unit.get("functions", []):
        score = fn.get("fuzzy_match_percent", 0)
        if not linked and not score:
            continue
        name = mappings.get(fn["name"], fn["name"])
        if not available[name]:
            raise ValueError(f"{obj}: missing compiled function {name}")
        available[name] -= 1
        if linked or score == 100:
            size = int(fn["size"])
            if not compiled[name, size]:
                raise ValueError(
                    f"{obj}: missing compiled function {name} ({size} bytes)"
                )
            compiled[name, size] -= 1

    for section in unit["sections"]:
        if (
            section.get("size")
            and section.get("fuzzy_match_percent")
            and section["name"] not in sections
        ):
            raise ValueError(f"{obj}: missing compiled section {section['name']}")


def check_report(build: Path, report: dict) -> None:
    if report["version"] != 2:
        raise ValueError("Expected an objdiff v2 report")
    split = json.loads((build / "config.json").read_text(encoding="utf-8"))
    original = Path("orig") / build.name / build.name
    if (build / build.name).read_bytes() != original.read_bytes():
        raise ValueError(f"The rebuilt {build.name} differs from the retail file")
    image = check_ranges(split, original)
    owners = read_map(build / "main.elf.xMAP")
    lines = (build / "objects.txt").read_text(encoding="utf-8").splitlines()
    inputs = [Path(line.strip('"')) for line in lines]
    if len({obj.name for obj in inputs}) != len(inputs):
        raise ValueError("The PS2 link map needs unique object filenames")

    project = json.loads(Path("objdiff.json").read_text(encoding="utf-8"))
    references = {unit["name"]: unit for unit in project["units"]}
    units = {unit["name"]: unit for unit in report["units"]}
    if len(units) != len(report["units"]):
        raise ValueError("Duplicate unit in report")
    totals = Counter()
    categories = defaultdict(Counter)
    for entry, obj in zip(split["units"], inputs, strict=True):
        path = Path(entry["name"])
        name = (Path("PS2") / path.with_suffix("")).as_posix()
        if name not in units:
            raise ValueError(f"{name}: missing unit in report")
        unit = units.pop(name)
        reference = references[name]
        if Path(reference["target_path"]) != Path(entry["object"]):
            raise ValueError(f"{name}: objdiff used the wrong reference object")
        counts = check_measures(unit)
        check_sections(entry, unit)
        if counts["total_units"] != 1:
            raise ValueError(f"{name}: expected one unit")
        meta = unit.get("metadata", {})
        if meta.get("auto_generated") != entry["autogenerated"]:
            raise ValueError(f"{name}: inconsistent unit origin")
        unit_categories = meta.get("progress_categories", [])
        if not entry["autogenerated"] and not unit_categories:
            raise ValueError(f"{name}: missing progress category")
        if unit_categories != reference["metadata"].get("progress_categories", []):
            raise ValueError(f"{name}: progress categories differ from objdiff.json")
        linked_from_source = obj != Path(entry["object"])
        source = build / "src" / path.with_suffix(".o")
        compared = "base_path" in reference
        if compared:
            if (
                entry["autogenerated"]
                or Path(reference["base_path"]) != source
                or not source.is_file()
                or meta.get("source_path") != (Path("src") / path).as_posix()
            ):
                raise ValueError(f"{name}: unexpected compiler object")
            check_pairs(source, unit, reference, linked_from_source)
        else:
            # objdiff gives data-only units 100% for an empty code section.
            fuzzy = unit["measures"].get("fuzzy_match_percent", 0)
            matched = any(counts[k] for k in counts if k.startswith("matched_"))
            if matched or (counts["total_code"] and fuzzy):
                raise ValueError(f"{name}: objdiff gave credit to an extracted unit")

        if linked_from_source:
            if not compared or obj != source or not meta.get("complete"):
                raise ValueError(f"{name}: unexpected link input {obj}")
            if counts["complete_units"] != 1 or any(
                counts["complete_" + field] != counts["total_" + field]
                for field in ("code", "data")
            ):
                raise ValueError(f"{name}: incorrect source totals")
        elif meta.get("complete") or any(
            counts[k] for k in counts if k.startswith("complete_")
        ):
            raise ValueError(f"{name}: the linker used the split object")

        placements = owners.pop(obj.name, set())
        check_ownership(entry, placements, image, linked_from_source)
        check_code(entry, unit, image, placements)
        check_scores(unit, counts, compared)
        functions = unit.get("functions", [])
        code = sum(int(fn["size"]) for fn in functions)
        if code != counts["total_code"] or len(functions) != counts["total_functions"]:
            raise ValueError(f"{name}: inconsistent function totals")
        if counts["total_data"] != entry["data_size"]:
            raise ValueError(
                f"{name}: expected {entry['data_size']} data bytes, got {counts['total_data']}"
            )
        totals.update(counts)
        for category in unit_categories:
            categories[category].update(counts)

    if owners:
        raise ValueError(f"Unexpected objects in the link map: {sorted(owners)}")
    if units or check_measures(report) != totals:
        raise ValueError("Report totals differ from the split")
    reported = sorted((c["id"], c["name"]) for c in report["categories"])
    configured = sorted((c["id"], c["name"]) for c in project["progress_categories"])
    if reported != configured:
        raise ValueError("The report's categories differ from objdiff.json")
    for category in report["categories"]:
        if check_measures(category) != categories.get(category["id"]):
            raise ValueError(f"{category['name']}: totals differ from its files")
    if not totals["complete_code"]:
        raise ValueError("The build has no code from source")
    print(
        f"{build.name}: checked {len(inputs)} link inputs and {totals['total_functions']} functions"
    )


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("raw", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    if args.raw.stat().st_size > 16 * 1024 * 1024:
        raise ValueError("Report exceeds the tracker's 16 MiB upload limit")
    check_report(args.build, json.loads(args.raw.read_text(encoding="utf-8")))
    shutil.copyfile(args.raw, args.output)


if __name__ == "__main__":
    main()
