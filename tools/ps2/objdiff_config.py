"""Pair the PS2 compiler's space-padded initializer names in objdiff."""

import argparse
import json
from pathlib import Path

from elftools.elf.elffile import ELFFile

INIT_NAMES = ("__sinit_", ".p__sinit_")


def initializers(path: Path) -> list[str]:
    with path.open("rb") as f:
        obj = ELFFile(f)
        if obj.get_section_by_name(".init") is None:
            return []
        symbols = obj.get_section_by_name(".symtab")
        return [
            sym.name
            for sym in symbols.iter_symbols()
            if sym.name.startswith(INIT_NAMES)
        ]


def configure(template: Path, output: Path) -> None:
    project = json.loads(template.read_text(encoding="utf-8"))
    # Ninja also runs this rule after edits to a source file. Keep any
    # mappings the developer added in objdiff since the last configure.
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
            if not (
                target.startswith(INIT_NAMES)
                and name != target
                and name.rstrip(" ") == target
            )
        }
        if pairs:
            unit["symbol_mappings"] = pairs
        else:
            unit.pop("symbol_mappings", None)

        if "base_path" not in unit:
            continue
        # The amount of padding depends on the translation unit. Without
        # an explicit pair, objdiff can give an unpaired initializer full
        # credit because the file is marked complete.
        names = initializers(Path(unit["base_path"]))
        if not names:
            continue
        targets = initializers(Path(unit["target_path"]))
        for name in names:
            target = name.rstrip(" ")
            if target != name and target in targets:
                unit.setdefault("symbol_mappings", {})[target] = name
    if project != old:
        output.write_text(json.dumps(project, indent=2), encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("template", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    configure(args.template, args.output)
