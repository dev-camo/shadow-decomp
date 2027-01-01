#!/usr/bin/env python3

###
# Compares a linked PS2 executable with the release and names the places that differ, like "dtk dol diff"
# does for the GameCube builds. Exits with an error if there are any.
#
# Usage:
#   python3 tools/ps2/compare.py config/SLUS_212.61/config.yml build/SLUS_212.61/main.elf
###

import argparse
import bisect
import sys
from pathlib import Path
from typing import Dict, List

import yaml
from elftools.elf.elffile import ELFFile

from split import Symbol, Unit, load_splits, load_symbols

# A function of the wrong size moves everything behind it, so the first lines tell the most.
MAX_LINES = 20


class Image:
    """The program of an executable: its code and data, without .bss."""

    def __init__(self, path: Path) -> None:
        with open(path, "rb") as stream:
            elf = ELFFile(stream)
            main = elf.get_section_by_name("main")
            self.start = main["sh_addr"]
            self.contents = main.data()
            self.memory_size = elf.get_segment(0)["p_memsz"]
            # The release has no symbols.
            self.symbols: Dict[str, int] = {}
            table = elf.get_section_by_name(".symtab")
            if table is not None:
                for symbol in table.iter_symbols():
                    if symbol["st_info"]["bind"] != "STB_LOCAL":
                        self.symbols[symbol.name] = symbol["st_value"]

    def word(self, address: int) -> bytes:
        offset = address - self.start
        return self.contents[offset : offset + 4]


def find_moved_symbols(symbols: List[Symbol], linked: Image) -> List[str]:
    """Reports the global symbols that are missing or stand at another address than in the release."""
    messages = []
    for symbol in symbols:
        if symbol.scope == "local":
            continue
        address = linked.symbols.get(symbol.name)
        if address is None:
            messages.append(f"{symbol.name}: missing, expected at {symbol.address:#x}")
        elif address != symbol.address:
            messages.append(
                f"{symbol.name}: at {address:#x}, expected at {symbol.address:#x}"
            )
    return messages


def find_differences(
    symbols: List[Symbol], units: List[Unit], release: Image, linked: Image
) -> List[str]:
    """Reports every symbol with other contents than in the release. symbols: sorted by address."""
    symbol_starts = [symbol.address for symbol in symbols]
    ranges = sorted(
        (start, end, unit.name) for unit in units for start, end in unit.ranges.values()
    )
    range_starts = [start for start, _, _ in ranges]

    def name_place(address: int) -> str:
        file_name = "no known file"
        number = bisect.bisect_right(range_starts, address) - 1
        if number >= 0 and address < ranges[number][1]:
            file_name = ranges[number][2]

        number = bisect.bisect_right(symbol_starts, address) - 1
        if number >= 0 and address < symbols[number].address + symbols[number].size:
            return f"{symbols[number].name} ({file_name})"
        return f"data without a name ({file_name})"

    differences: Dict[str, List[int]] = {}  # by place: the addresses of the words
    size = min(len(release.contents), len(linked.contents))
    for address in range(release.start, release.start + size, 4):
        if release.word(address) != linked.word(address):
            differences.setdefault(name_place(address), []).append(address)
    return [
        f"{place}: differing words: {len(addresses)}, the first at {addresses[0]:#x}"
        for place, addresses in differences.items()
    ]


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Compare a linked PS2 executable with the release."
    )
    parser.add_argument("config", type=Path, help="config/<version>/config.yml")
    parser.add_argument("linked", type=Path, help="the linker's output")
    parser.add_argument("--stamp", type=Path, help="touch this file on success")
    args = parser.parse_args()

    config = yaml.safe_load(args.config.read_text(encoding="utf-8"))
    _, units = load_splits(Path(config["splits"]))
    symbols = sorted(
        load_symbols(Path(config["symbols"])), key=lambda symbol: symbol.address
    )
    release = Image(Path(config["object_base"]) / config["object"])
    linked = Image(args.linked)

    messages = find_moved_symbols(symbols, linked)
    if not messages:
        messages = find_differences(symbols, units, release, linked)
    sizes = (len(linked.contents), linked.memory_size), (
        len(release.contents),
        release.memory_size,
    )
    if sizes[0] != sizes[1]:
        messages.append(
            f"The program has {sizes[0][0]:#x} bytes ({sizes[0][1]:#x} with .bss), expected {sizes[1][0]:#x} ({sizes[1][1]:#x})"
        )
    if messages:
        more = len(messages) - MAX_LINES
        sys.exit(
            "\n".join(
                messages[:MAX_LINES] + ([f"... and {more} more"] if more > 0 else [])
            )
        )
    if args.stamp:
        args.stamp.touch()


if __name__ == "__main__":
    main()
