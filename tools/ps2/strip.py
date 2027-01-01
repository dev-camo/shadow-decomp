#!/usr/bin/env python3

###
# Removes the symbols and relocations from a linked PS2 executable.
#
# The releases went through "strip" from GNU binutils 2.9.1. This script writes a file with the same
# layout: the headers, the segments with .bss written out as zeros, the remaining sections, the names
# of the sections and the section headers.
#
# Usage:
#   python3 tools/ps2/strip.py build/SLUS_212.61/main.elf build/SLUS_212.61/SLUS_212.61
###

import argparse
import struct
from pathlib import Path
from typing import List, NamedTuple

HEADER_FORMAT = struct.Struct("<16s2H5I6H")
SEGMENT_FORMAT = struct.Struct("<8I")
SECTION_FORMAT = struct.Struct("<10I")

SECTION_TYPE_STRINGS = 3
SECTION_TYPE_RELOCATIONS = 9
SECTION_FLAG_ALLOCATED = 2

# The stripped file holds no symbols, but strip still writes the names of their sections.
SYMBOL_SECTIONS = (b".symtab", b".strtab")
NAME_SECTION = b".shstrtab"
# CodeWarrior's own section has a type that strip does not know, so it leaves the section out.
CODEWARRIOR_SECTION = b".mwcats"


class Header(NamedTuple):
    ident: bytes
    type: int
    machine: int
    version: int
    entry: int
    segments_offset: int
    sections_offset: int
    flags: int
    size: int
    segment_size: int
    segment_count: int
    section_size: int
    section_count: int
    name_section: int


class Segment(NamedTuple):
    type: int
    offset: int
    address: int
    physical_address: int
    file_size: int
    memory_size: int
    flags: int
    alignment: int


class Section(NamedTuple):
    name: int
    type: int
    flags: int
    address: int
    offset: int
    size: int
    link: int
    info: int
    alignment: int
    entry_size: int


def align(output: bytearray, alignment: int) -> int:
    """Fills the output with zeros up to a multiple of the alignment and returns its new size."""
    output.extend(bytes(-len(output) % alignment))
    return len(output)


def strip(linked: bytes) -> bytes:
    header = Header(*HEADER_FORMAT.unpack_from(linked))
    segments_end = header.segments_offset + header.segment_count * SEGMENT_FORMAT.size
    sections_end = header.sections_offset + header.section_count * SECTION_FORMAT.size
    segments = [
        Segment(*row)
        for row in SEGMENT_FORMAT.iter_unpack(
            linked[header.segments_offset : segments_end]
        )
    ]
    sections = [
        Section(*row)
        for row in SECTION_FORMAT.iter_unpack(
            linked[header.sections_offset : sections_end]
        )
    ]
    names_offset = sections[header.name_section].offset

    # The headers at the start are written last.
    output = bytearray(segments_end)

    new_segments: List[Segment] = []
    for segment in segments:
        offset = align(output, segment.alignment)
        data = linked[segment.offset : segment.offset + segment.file_size]
        output += data.ljust(segment.memory_size, b"\0")
        new_segments.append(
            segment._replace(offset=offset, file_size=segment.memory_size)
        )

    names = b"\0" + b"".join(name + b"\0" for name in (*SYMBOL_SECTIONS, NAME_SECTION))
    new_sections = [sections[0]]
    for section in sections[1:]:
        name_start = names_offset + section.name
        name = linked[name_start : linked.index(b"\0", name_start)]
        if name in (*SYMBOL_SECTIONS, NAME_SECTION, CODEWARRIOR_SECTION):
            continue

        section = section._replace(name=len(names))
        names += name + b"\0"
        if section.type == SECTION_TYPE_RELOCATIONS:
            # This section belongs to the one before it. It is empty now and has its place at the end
            # of the file, which is known only after the section headers.
            section = section._replace(
                size=0, link=0, info=len(new_sections) - 1, alignment=4
            )
        elif section.flags & SECTION_FLAG_ALLOCATED:
            offset = next(
                segment.offset
                for segment in new_segments
                if segment.address == section.address
            )
            section = section._replace(offset=offset)
        else:
            data = linked[section.offset : section.offset + section.size]
            section = section._replace(offset=align(output, section.alignment))
            output += data
        new_sections.append(section)

    name_section = Section(
        name=names.index(NAME_SECTION),
        type=SECTION_TYPE_STRINGS,
        flags=0,
        address=0,
        offset=len(output),
        size=len(names),
        link=0,
        info=0,
        alignment=1,
        entry_size=0,
    )
    new_sections.append(name_section)
    output += names

    new_sections_offset = align(output, 4)
    file_end = new_sections_offset + len(new_sections) * SECTION_FORMAT.size
    for section in new_sections:
        if section.type == SECTION_TYPE_RELOCATIONS:
            section = section._replace(offset=file_end)
        output += SECTION_FORMAT.pack(*section)

    new_header = header._replace(
        sections_offset=new_sections_offset,
        section_count=len(new_sections),
        name_section=len(new_sections) - 1,
    )
    HEADER_FORMAT.pack_into(output, 0, *new_header)
    for number, segment in enumerate(new_segments):
        SEGMENT_FORMAT.pack_into(
            output, header.segments_offset + number * SEGMENT_FORMAT.size, *segment
        )
    return bytes(output)


def main() -> None:
    parser = argparse.ArgumentParser(description="Strip a linked PS2 executable.")
    parser.add_argument("linked", type=Path, help="the linker's output")
    parser.add_argument("stripped", type=Path, help="the file to write")
    args = parser.parse_args()
    args.stripped.write_bytes(strip(args.linked.read_bytes()))


if __name__ == "__main__":
    main()
