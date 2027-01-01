"""Pair PS2 initializers and numbered local symbols in objdiff."""

import argparse
import json
from pathlib import Path

from elftools.elf.elffile import ELFFile

INIT_NAMES = ("__sinit_", ".p__sinit_")


def local_key(name: str) -> str | None:
    if name.startswith(INIT_NAMES):
        return name.rstrip(" ")
    stem, _, suffix = name.rpartition("$")
    if stem and suffix.isdecimal():
        return stem + "$"
    return None


def unique_locals(path: Path) -> dict[tuple[str, str], str]:
    # The compiler pads initializer names with spaces and numbers local
    # symbols such as __arraydtor$992 in declaration order. Only pair a
    # name that occurs once in each object and has the same symbol type.
    names: dict[tuple[str, str], str | None] = {}
    with path.open("rb") as f:
        symbols = ELFFile(f).get_section_by_name(".symtab")
        for sym in symbols.iter_symbols():
            if sym["st_info"]["bind"] != "STB_LOCAL" or sym["st_shndx"] == "SHN_UNDEF":
                continue
            kind = sym["st_info"]["type"]
            key = local_key(sym.name)
            if key is None or kind not in ("STT_FUNC", "STT_OBJECT"):
                continue
            label = (kind, key)
            names[label] = sym.name if label not in names else None
    return {key: name for key, name in names.items() if name is not None}


def generated_pair(target: str, name: str) -> bool:
    key = local_key(target)
    return key is not None and name != target and local_key(name) == key


def pair_locals(target_obj: Path, base_obj: Path, pairs: dict[str, str]) -> None:
    targets = unique_locals(target_obj)
    if not targets:
        return
    for key, name in unique_locals(base_obj).items():
        target = targets.get(key)
        if target and target != name and name not in pairs.values():
            pairs.setdefault(target, name)


def configure(template: Path, output: Path) -> None:
    project = json.loads(template.read_text(encoding="utf-8"))
    # Ninja also runs this rule after edits to a source file. Keep any
    # unrelated mappings from objdiff and recompute the compiler pairs
    # since a header edit can move a local to a different number.
    old = None
    previous = {}
    if output.is_file():
        old = json.loads(output.read_text(encoding="utf-8"))
        previous = {unit["name"]: unit for unit in old["units"]}

    for unit in project["units"]:
        old_unit = previous.get(unit["name"], unit)
        pairs = old_unit.get("symbol_mappings", {})
        pairs = {
            target: name
            for target, name in pairs.items()
            if not generated_pair(target, name)
        }
        if "base_path" in unit:
            pair_locals(Path(unit["target_path"]), Path(unit["base_path"]), pairs)
        if pairs:
            unit["symbol_mappings"] = pairs
        else:
            unit.pop("symbol_mappings", None)
    if project != old:
        output.write_text(json.dumps(project, indent=2), encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("template", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    configure(args.template, args.output)
