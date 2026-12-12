#!/usr/bin/env python3

###
# PyGhidra helpers for decomp-toolkit projects.
#
# Keeps one headless Ghidra project per game version in ghidra_project/. Each
# mirrors that version's main.dol and the names in its symbols.txt, and the
# script answers questions about it from the command line.
#
# Commands that only read do not lock the project, so several processes can
# query it at once. Commands that write wait for the lock.
#
# Usage:
#   uv run --group decomp tools/ghidra_dtk.py import
#   uv run --group decomp tools/ghidra_dtk.py decompile fn_80001234
#   uv run --group decomp tools/ghidra_dtk.py xrefs lbl_80100000
#
# Append --help to any subcommand to see its options.
###

import argparse
import os
import re
import runpy
import struct
import sys
import time
from pathlib import Path
from typing import Any, Dict, Iterator, List, NamedTuple, Optional, Tuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
from versions import detect_version, list_versions  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent

# Preferred first. Gekko_Broadway comes from the Ghidra-GameCube-Loader
# extension and knows the paired-single instructions. Stock Ghidra does not.
LANGUAGES = ["PowerPC:BE:32:Gekko_Broadway", "PowerPC:BE:32:default"]

GHIDRA_DIRS = [
    "/opt/ghidra",
    "/usr/share/ghidra",
    "/usr/lib/ghidra",
    "/usr/local/share/ghidra",
    "/Applications/ghidra",
]


def die(msg: str) -> None:
    sys.exit(f"error: {msg}")


###
# Project files
###


def read_config(version: str) -> Dict[str, str]:
    """Reads the top-level scalar keys of config.yml. Enough for paths, and it
    keeps PyYAML out of the dependencies."""
    out: Dict[str, str] = {}
    path = ROOT / "config" / version / "config.yml"
    if not path.is_file():
        return out
    for line in path.read_text(encoding="utf-8").splitlines():
        m = re.match(r"^([A-Za-z_]+):\s*(\S.*?)\s*(?:#.*)?$", line)
        if m:
            out[m.group(1)] = m.group(2).strip("\"'")
    return out


def find_binary(version: str, cfg: Dict[str, str]) -> Path:
    obj = cfg.get("object")
    if not obj:
        die(f"no `object` in config/{version}/config.yml, pass --binary")
    path = ROOT / cfg.get("object_base", "") / str(obj)
    if not path.is_file():
        die(
            f"{path.relative_to(ROOT)} not found. If the game files are still inside "
            "a disc image, run the build once so decomp-toolkit extracts them, "
            "or pass --binary."
        )
    return path


class Symbol(NamedTuple):
    name: str
    section: str
    address: int
    attrs: Dict[str, str]
    line: int

    @property
    def size(self) -> int:
        return int(self.attrs.get("size", "0"), 16)


SYMBOL_RE = re.compile(r"^(.+?)\s*=\s*([^:\s]+):0x([0-9A-Fa-f]+);\s*(?://\s*(.*))?$")


def parse_symbols(path: Path) -> List[Symbol]:
    symbols: List[Symbol] = []
    if not path.is_file():
        return symbols
    for i, line in enumerate(path.read_text(encoding="utf-8").splitlines()):
        m = SYMBOL_RE.match(line)
        if not m:
            continue
        attrs: Dict[str, str] = {}
        for word in (m.group(4) or "").split():
            key, _, value = word.partition(":")
            attrs[key] = value
        symbols.append(Symbol(m.group(1), m.group(2), int(m.group(3), 16), attrs, i))
    return symbols


def primary_symbols(symbols: List[Symbol]) -> Dict[int, Symbol]:
    """Picks the symbol that names each address in Ghidra. symbols.txt can give
    one address several names, and a function's own name wins over labels."""
    primary: Dict[int, Symbol] = {}
    for sym in symbols:
        current = primary.get(sym.address)
        if current is None or (
            sym.attrs.get("type") == "function"
            and current.attrs.get("type") != "function"
        ):
            primary[sym.address] = sym
    return primary


def parse_splits(path: Path) -> Dict[str, List[Tuple[str, int, int]]]:
    """Maps each unit in splits.txt to its (section, start, end) ranges."""
    units: Dict[str, List[Tuple[str, int, int]]] = {}
    current: Optional[str] = None
    if not path.is_file():
        return units
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line.strip() or line.lstrip().startswith(("//", "#")):
            continue
        if not line[0].isspace():
            current = line.split(":")[0].strip()
            if current != "Sections":
                units[current] = []
            continue
        m = re.match(r"\s+(\S+)\s+start:0x([0-9A-Fa-f]+)\s+end:0x([0-9A-Fa-f]+)", line)
        if m and current in units:
            units[current].append(
                (m.group(1), int(m.group(2), 16), int(m.group(3), 16))
            )
    return units


class DolSection(NamedTuple):
    kind: str  # "text", "data" or "bss"
    index: int
    address: int
    size: int
    offset: int


def parse_dol(data: bytes) -> Tuple[List[DolSection], int]:
    if len(data) < 0x100:
        die("file is too small to be a DOL")
    offsets = struct.unpack_from(">18I", data, 0x00)
    addresses = struct.unpack_from(">18I", data, 0x48)
    sizes = struct.unpack_from(">18I", data, 0x90)
    bss_address, bss_size, entry = struct.unpack_from(">3I", data, 0xD8)

    sections: List[DolSection] = []
    for i in range(18):
        if sizes[i] == 0:
            continue
        if offsets[i] + sizes[i] > len(data):
            die("DOL section runs past the end of the file, is this really a DOL?")
        kind, index = ("text", i) if i < 7 else ("data", i - 7)
        sections.append(DolSection(kind, index, addresses[i], sizes[i], offsets[i]))
    sections.sort(key=lambda s: s.address)

    # The header describes .bss, .sbss and .sbss2 as one range that also
    # covers .sdata and .sdata2. The real bss blocks are the gaps.
    cursor, bss_end, index = bss_address, bss_address + bss_size, 0
    gaps: List[DolSection] = []
    for sect in sections + [DolSection("end", 0, bss_end, 0, 0)]:
        if sect.address + sect.size <= cursor:
            continue
        if sect.address >= bss_end:
            sect = DolSection("end", 0, bss_end, 0, 0)
        if sect.address > cursor:
            gaps.append(DolSection("bss", index, cursor, sect.address - cursor, 0))
            index += 1
        cursor = max(cursor, sect.address + sect.size)
        if cursor >= bss_end:
            break
    return sorted(sections + gaps, key=lambda s: s.address), entry


def find_sda_bases(data: bytes, sections: List[DolSection]) -> Dict[str, int]:
    """Finds the r13 and r2 small data bases from the `lis`/`ori` pairs in
    __init_registers."""
    bases: Dict[str, int] = {}
    patterns = {"r13": (0x3DA0, 0x61AD), "r2": (0x3C40, 0x6042)}
    for sect in sections:
        if sect.kind != "text":
            continue
        words = struct.unpack_from(f">{sect.size // 4}I", data, sect.offset)
        for a, b in zip(words, words[1:]):
            for reg, (lis, ori) in patterns.items():
                if reg not in bases and a >> 16 == lis and b >> 16 == ori:
                    bases[reg] = ((a & 0xFFFF) << 16) | (b & 0xFFFF)
        if len(bases) == len(patterns):
            break
    return bases


###
# Ghidra session
###


def start_ghidra(args: argparse.Namespace) -> Any:
    install_dir = args.ghidra_dir or os.environ.get("GHIDRA_INSTALL_DIR")
    if not install_dir:
        install_dir = next((d for d in GHIDRA_DIRS if Path(d, "Ghidra").is_dir()), None)
    try:
        import pyghidra
    except ImportError:
        die("pyghidra is not installed, run `uv sync --locked --group decomp`")
    if not pyghidra.started():
        pyghidra.start(install_dir=Path(install_dir) if install_dir else None)
    return pyghidra


def project_dir(args: argparse.Namespace) -> Path:
    """Where the Ghidra projects live. There is one project per game version."""
    chosen = args.project_dir or os.environ.get("GHIDRA_DTK_PROJECT_DIR")
    return Path(chosen).resolve() if chosen else ROOT / "ghidra_project"


def display(path: Path) -> str:
    try:
        return str(path.relative_to(ROOT))
    except ValueError:
        return str(path)


class Session:
    """A Ghidra project for one game version and one program inside it.

    Ghidra lets a single process hold a project open for writing. Commands that
    only read (`write=False`) open the project data without taking that lock,
    so any number of them can run next to each other and next to the GUI.
    Commands that change the project wait for the lock."""

    def __init__(
        self, args: argparse.Namespace, write: bool = False, create: bool = False
    ) -> None:
        self.args = args
        self.write = write
        self.version = detect_version(ROOT, args.version)
        self.config_dir = ROOT / "config" / self.version
        self.cfg = read_config(self.version)
        self.dir = project_dir(args)
        self.gpr = self.dir / f"{self.version}.gpr"
        if not create and not self.gpr.is_file():
            die(
                f"{display(self.gpr)} does not exist, run "
                f"`uv run --group decomp tools/ghidra_dtk.py import -v {self.version}` first"
            )
        self.pyghidra = start_ghidra(args)
        self.monitor = self.pyghidra.task_monitor()
        self.program: Any = None
        self._consumer: Any = None
        self.project: Any = None
        self._data: Any = None
        if write:
            self.dir.mkdir(parents=True, exist_ok=True)
            self.project = self._open_locked(create)
            self._data = self.project.getProjectData()
        else:
            from ghidra.framework.data import DefaultProjectData
            from ghidra.framework.model import ProjectLocator

            locator = ProjectLocator(str(self.dir), self.version)
            self._data = DefaultProjectData(locator, False, False)

    def _open_locked(self, create: bool) -> Any:
        from ghidra.framework.store import LockException

        deadline = time.monotonic() + self.args.lock_timeout
        announced = False
        while True:
            try:
                return self.pyghidra.open_project(self.dir, self.version, create=create)
            except LockException as e:
                if time.monotonic() >= deadline:
                    die(
                        f"could not open {display(self.gpr)} for writing ({e}). "
                        "Another Ghidra, GUI or script, still has it open."
                    )
                if not announced:
                    print(
                        f"{display(self.gpr)} is in use, waiting up to "
                        f"{self.args.lock_timeout}s for it",
                        file=sys.stderr,
                    )
                    announced = True
                time.sleep(2)

    def config_path(self, key: str, default: str) -> Path:
        return ROOT / self.cfg.get(key, f"config/{self.version}/{default}")

    def symbols(self) -> List[Symbol]:
        return parse_symbols(self.config_path("symbols", "symbols.txt"))

    def open_program(self) -> Any:
        from java.lang import Object  # type: ignore

        name = self.args.program
        file = self._data.getFile(f"/{name}")
        if file is None:
            self.close()
            die(
                f"program `{name}` is not in {display(self.gpr)}, "
                f"run `import -v {self.version}` first"
            )
        self._consumer = Object()
        if self.write:
            self.program = file.getDomainObject(
                self._consumer, True, False, self.monitor
            )
        else:
            # An in-memory copy. Changes to it cannot be saved.
            self.program = file.getReadOnlyDomainObject(
                self._consumer, -1, self.monitor
            )
        return self.program

    def program_names(self) -> List[str]:
        return sorted(str(f.getName()) for f in self._data.getRootFolder().getFiles())

    def save(self, comment: str) -> None:
        self.program.save(comment, self.monitor)

    def close(self) -> None:
        if self.program is not None:
            self.program.release(self._consumer)
            self.program = None
        if self.project is not None:
            self.project.close()
            self.project = None
        elif self._data is not None:
            self._data.close()
        self._data = None

    def __enter__(self) -> "Session":
        return self

    def __exit__(self, *exc: Any) -> None:
        self.close()

    # Address helpers

    def addr(self, value: int) -> Any:
        return (
            self.program.getAddressFactory().getDefaultAddressSpace().getAddress(value)
        )

    def resolve(self, target: str) -> List[Any]:
        """Turns a symbol name or hex address into addresses."""
        if re.fullmatch(r"(0x)?[0-9A-Fa-f]{8}", target):
            return [self.addr(int(target, 16))]
        found = [
            s.getAddress() for s in self.program.getSymbolTable().getSymbols(target)
        ]
        if not found:
            die(f"no symbol named `{target}`")
        return found

    def function_at(self, address: Any) -> Any:
        return self.program.getFunctionManager().getFunctionContaining(address)


def ghidra_name(name: str) -> str:
    # Ghidra rejects whitespace in labels. Templates like `foo<int, int>` have some.
    return re.sub(r"\s+", "_", name)


###
# import
###


def create_dol_program(s: Session, binary: Path) -> Any:
    from ghidra.program.database import ProgramDB
    from ghidra.program.model.lang import LanguageID, LanguageNotFoundException
    from ghidra.program.util import DefaultLanguageService
    from java.io import ByteArrayInputStream  # type: ignore
    from java.lang import Object  # type: ignore
    from java.math import BigInteger  # type: ignore

    data = binary.read_bytes()
    sections, entry = parse_dol(data)

    language = None
    service = DefaultLanguageService.getLanguageService()
    for lang_id in [s.args.language] if s.args.language else LANGUAGES:
        try:
            language = service.getLanguage(LanguageID(lang_id))
            break
        except LanguageNotFoundException:
            continue
    if language is None:
        die(f"Ghidra has no language `{s.args.language}`")
    if "Gekko" not in str(language.getLanguageID()):
        print(
            f"warning: using {language.getLanguageID()}. Paired-single instructions "
            "will not disassemble. Install the Ghidra-GameCube-Loader extension "
            "and re-import to get the Gekko/Broadway language.",
            file=sys.stderr,
        )

    s._consumer = Object()
    program = ProgramDB(
        s.args.program, language, language.getDefaultCompilerSpec(), s._consumer
    )
    s.program = program

    # Name each DOL section after the section symbols.txt puts its symbols in.
    names: Dict[int, str] = {}
    for sym in s.symbols():
        for i, sect in enumerate(sections):
            if sect.address <= sym.address < sect.address + sect.size:
                names.setdefault(i, sym.section)
                break

    with s.pyghidra.transaction(program, "Load DOL"):
        memory = program.getMemory()
        file_bytes = memory.createFileBytes(
            binary.name, 0, len(data), ByteArrayInputStream(data), s.monitor
        )
        for i, sect in enumerate(sections):
            name = names.get(i, f".{sect.kind}{sect.index}")
            start = s.addr(sect.address)
            if sect.kind == "bss":
                block = memory.createUninitializedBlock(name, start, sect.size, False)
            else:
                block = memory.createInitializedBlock(
                    name, start, file_bytes, sect.offset, sect.size, False
                )
            block.setRead(True)
            block.setWrite(sect.kind != "text")
            block.setExecute(sect.kind == "text")
            print(f"  {name:<12} 0x{sect.address:08X}  size 0x{sect.size:X}")

        program.setExecutablePath(str(binary))
        program.setExecutableFormat("Nintendo DOL")
        program.getSymbolTable().addExternalEntryPoint(s.addr(entry))

        # Without these the decompiler cannot follow r13/r2 relative accesses.
        context = program.getProgramContext()
        for reg, value in find_sda_bases(data, sections).items():
            for block in memory.getBlocks():
                context.setValue(
                    language.getRegister(reg),
                    block.getStart(),
                    block.getEnd(),
                    BigInteger.valueOf(value),
                )
            print(f"  {reg} = 0x{value:08X}")
    return program


def apply_symbols(s: Session, force: bool = False) -> None:
    """Applies names, function bodies and data types from symbols.txt.

    Names that someone changed by hand in Ghidra are kept unless `force` is set."""
    from ghidra.app.cmd.disassemble import DisassembleCommand
    from ghidra.app.cmd.function import CreateFunctionCmd
    from ghidra.program.model.address import AddressSet
    from ghidra.program.model.data import (
        ByteDataType,
        DoubleDataType,
        FloatDataType,
        StringDataType,
        Undefined4DataType,
        UnicodeDataType,
        WordDataType,
    )
    from ghidra.program.model.symbol import SourceType

    program = s.program
    table = program.getSymbolTable()
    listing = program.getListing()
    functions = program.getFunctionManager()
    memory = program.getMemory()
    data_types = {
        "byte": ByteDataType.dataType,
        "2byte": WordDataType.dataType,
        "4byte": Undefined4DataType.dataType,
        "float": FloatDataType.dataType,
        "double": DoubleDataType.dataType,
        "string": StringDataType.dataType,
        "wstring": UnicodeDataType.dataType,
    }
    named = created = typed = kept = 0
    symbols = s.symbols()
    primaries = primary_symbols(symbols)

    with s.pyghidra.transaction(program, "Apply symbols.txt"):
        for sym in symbols:
            address = s.addr(sym.address)
            if not memory.contains(address):
                continue
            name = ghidra_name(sym.name)
            kind = sym.attrs.get("type")

            if kind == "function" and functions.getFunctionAt(address) is None:
                end = address.add(max(sym.size, 4) - 1)
                body = AddressSet(address, end)
                DisassembleCommand(address, body, True).applyTo(program, s.monitor)
                if CreateFunctionCmd(name, address, body, SourceType.IMPORTED).applyTo(
                    program, s.monitor
                ):
                    created += 1

            try:
                if primaries[sym.address] is not sym:
                    # Other names for the same address become extra labels.
                    if table.getSymbol(name, address, None) is None:
                        table.createLabel(address, name, SourceType.IMPORTED)
                        named += 1
                    continue
                primary = table.getPrimarySymbol(address)
                if primary is not None and primary.getName() == name:
                    pass
                elif (
                    primary is not None
                    and primary.getSource() == SourceType.USER_DEFINED
                    and not force
                ):
                    kept += 1
                elif primary is not None and primary.getSource() != SourceType.DEFAULT:
                    existing = table.getSymbol(name, address, None)
                    if existing is not None:
                        existing.setPrimary()
                    else:
                        primary.setName(name, SourceType.IMPORTED)
                    named += 1
                else:
                    table.createLabel(address, name, SourceType.IMPORTED).setPrimary()
                    named += 1
            except Exception as e:
                print(f"  could not name {name}: {e}", file=sys.stderr)

            data_type = data_types.get(sym.attrs.get("data", ""))
            if data_type is not None and listing.getDefinedDataAt(address) is None:
                try:
                    if data_type.getLength() > 0:
                        listing.createData(address, data_type)
                    else:
                        listing.createData(address, data_type, sym.size)
                    typed += 1
                except Exception:
                    pass  # Overlaps something Ghidra already defined.

    print(
        f"symbols.txt: {named} names applied, {created} functions created, "
        f"{typed} data items typed, {kept} hand-edited names kept"
    )


def cmd_import(args: argparse.Namespace) -> None:
    version = detect_version(ROOT, args.version)
    args.version = version
    binary = Path(args.binary).resolve() if args.binary else None
    if binary is None:
        binary = find_binary(version, read_config(version))
    if not binary.is_file():
        die(f"{binary} not found")
    if args.program is None:
        args.program = binary.stem

    with Session(args, write=True, create=True) as s:
        root = s.project.getProjectData().getRootFolder()
        existing = root.getFile(args.program)
        if existing is not None:
            if not args.overwrite:
                die(
                    f"`{args.program}` is already imported. Use `sync` to pull in "
                    "symbols.txt changes, or pass --overwrite to start again "
                    "(this discards anything done to it in Ghidra)."
                )
            existing.delete()

        print(f"Importing {binary.relative_to(ROOT, walk_up=True)}")
        if binary.read_bytes()[:4] == b"\x7fELF":
            # Linked ELFs and the partially linked REL objects (.plf) carry
            # their own sections and symbols, so Ghidra's loader does the work.
            loader = s.pyghidra.program_loader().project(s.project).source(str(binary))
            with loader.name(args.program).load() as results:
                results.save(s.monitor)
            s.open_program()
        else:
            create_dol_program(s, binary)
            apply_symbols(s)
            root.createFile(args.program, s.program, s.monitor)

        if not args.no_analysis:
            print("Analyzing (this can take a few minutes)")
            s.pyghidra.analyze(s.program, s.monitor)
        s.save("import")
        count = s.program.getFunctionManager().getFunctionCount()
        print(f"Saved {display(s.gpr)}:/{args.program} ({count} functions)")


###
# sync / renames
###


def cmd_sync(args: argparse.Namespace) -> None:
    with Session(args, write=True) as s:
        s.open_program()
        apply_symbols(s, force=args.force)
        s.save("sync symbols.txt")


def cmd_renames(args: argparse.Namespace) -> None:
    with Session(args) as s:
        from ghidra.program.model.symbol import SourceType

        s.open_program()
        table = s.program.getSymbolTable()
        path = s.config_path("symbols", "symbols.txt")
        changes: List[Tuple[Symbol, str]] = []
        for sym in primary_symbols(s.symbols()).values():
            primary = table.getPrimarySymbol(s.addr(sym.address))
            if primary is None or primary.getSource() != SourceType.USER_DEFINED:
                continue
            new = str(primary.getName())
            if new != ghidra_name(sym.name):
                changes.append((sym, new))

        if not changes:
            print("No names were changed in Ghidra.")
            return
        for sym, new in changes:
            print(f"0x{sym.address:08X}  {sym.name} -> {new}")
        if not args.apply:
            print(
                f"\n{len(changes)} renames. Pass --apply to write them to {path.name}."
            )
            return

        lines = path.read_text(encoding="utf-8").split("\n")
        for sym, new in changes:
            lines[sym.line] = new + lines[sym.line][len(sym.name) :]
        path.write_text("\n".join(lines), encoding="utf-8", newline="\n")
        print(f"\nWrote {len(changes)} renames to {path.relative_to(ROOT)}.")


###
# decompile
###


def cmd_decompile(args: argparse.Namespace) -> None:
    with Session(args) as s:
        from ghidra.app.decompiler import DecompInterface, DecompileOptions

        program = s.open_program()
        functions = program.getFunctionManager()
        targets: List[Any] = []

        if args.unit:
            units = parse_splits(s.config_path("splits", "splits.txt"))
            matches = [
                u for u in units if u == args.unit or u.endswith("/" + args.unit)
            ]
            if len(matches) != 1:
                die(
                    f"`{args.unit}` matches {len(matches)} units in splits.txt"
                    + (f": {', '.join(matches)}" if matches else "")
                )
            for _, start, end in units[matches[0]]:
                for fn in functions.getFunctions(s.addr(start), True):
                    if fn.getEntryPoint().getOffset() >= end:
                        break
                    targets.append(fn)
        for target in args.targets:
            for address in s.resolve(target):
                fn = s.function_at(address)
                if fn is None:
                    die(f"no function at {address} (`{target}`)")
                targets.append(fn)
        if not targets:
            die("nothing to decompile, pass a function name, an address or --unit")

        decomp = DecompInterface()
        options = DecompileOptions()
        options.grabFromProgram(program)
        decomp.setOptions(options)
        decomp.openProgram(program)
        out = open(args.output, "w", encoding="utf-8") if args.output else sys.stdout
        failed = 0
        try:
            for fn in targets:
                result = decomp.decompileFunction(fn, args.timeout, s.monitor)
                out.write(f"// {fn.getName()} @ 0x{fn.getEntryPoint()}\n")
                if result is not None and result.decompileCompleted():
                    out.write(
                        str(result.getDecompiledFunction().getC()).strip() + "\n\n"
                    )
                else:
                    failed += 1
                    message = (
                        result.getErrorMessage() if result is not None else "no result"
                    )
                    out.write(f"// decompilation failed: {message}\n\n")
        finally:
            decomp.dispose()
            if args.output:
                out.close()
        if args.output:
            print(f"Wrote {len(targets) - failed} functions to {args.output}")
        if failed:
            sys.exit(f"{failed} of {len(targets)} functions failed to decompile")


###
# xrefs / strings
###


def describe(s: Session, address: Any) -> str:
    fn = s.function_at(address)
    if fn is None:
        return f"0x{address}"
    offset = address.subtract(fn.getEntryPoint())
    return f"0x{address}  {fn.getName()}" + (f"+0x{offset:X}" if offset else "")


def cmd_xrefs(args: argparse.Namespace) -> None:
    with Session(args) as s:
        program = s.open_program()
        refs = program.getReferenceManager()
        for address in s.resolve(args.target):
            symbol = program.getSymbolTable().getPrimarySymbol(address)
            label = symbol.getName() if symbol is not None else "(no symbol)"
            incoming = list(refs.getReferencesTo(address))
            print(f"{label} @ 0x{address}: {len(incoming)} references")
            for ref in incoming:
                where = describe(s, ref.getFromAddress())
                print(f"  {str(ref.getReferenceType()):<22} {where}")

            fn = program.getFunctionManager().getFunctionAt(address)
            if fn is not None:
                callees = sorted(
                    fn.getCalledFunctions(s.monitor), key=lambda f: f.getEntryPoint()
                )
                print(f"calls {len(callees)} functions")
                for callee in callees:
                    print(f"  0x{callee.getEntryPoint()}  {callee.getName()}")


def cmd_strings(args: argparse.Namespace) -> None:
    pattern = re.compile(args.pattern, re.IGNORECASE) if args.pattern else None
    with Session(args) as s:
        from ghidra.program.util import DefinedStringIterator

        program = s.open_program()
        refs = program.getReferenceManager()
        shown = 0
        for data in DefinedStringIterator.forProgram(program):
            value = data.getValue()
            if value is None:
                continue
            text = str(value)
            if len(text) < args.min_length or (pattern and not pattern.search(text)):
                continue
            address = data.getAddress()
            users = sorted(
                {
                    str(fn.getName())
                    for fn in (
                        s.function_at(r.getFromAddress())
                        for r in refs.getReferencesTo(address)
                    )
                    if fn is not None
                }
            )
            print(
                f"0x{address}  {text!r}" + (f"  <- {', '.join(users)}" if users else "")
            )
            shown += 1
            if args.limit and shown >= args.limit:
                print(f"(stopped at {args.limit}, raise --limit to see more)")
                break


###
# run
###


def cmd_run(args: argparse.Namespace) -> None:
    script = Path(args.script)
    if not script.is_file():
        die(f"{script} not found")
    with Session(args, write=args.save) as s:
        from ghidra.program.flatapi import FlatProgramAPI

        program = s.open_program()
        script_globals = {
            "program": program,
            "currentProgram": program,
            "flat_api": FlatProgramAPI(program, s.monitor),
            "monitor": s.monitor,
            "project": s.project,  # None unless --save is given
            "session": s,
        }
        sys.argv = [str(script), *args.script_args]
        with s.pyghidra.transaction(program, f"Run {script.name}"):
            runpy.run_path(
                str(script), init_globals=script_globals, run_name="__main__"
            )
        if args.save:
            s.save(f"run {script.name}")
            print(f"Saved changes made by {script.name}")


###
# status
###


def cmd_status(args: argparse.Namespace) -> None:
    """Shows each game version, its binary and what is imported for it."""
    directory = project_dir(args)
    versions = (
        [detect_version(ROOT, args.version)] if args.version else list_versions(ROOT)
    )
    print(f"Ghidra projects: {display(directory)}")
    for version in versions:
        cfg = read_config(version)
        binary = ROOT / cfg.get("object_base", "") / cfg.get("object", "")
        found = "" if binary.is_file() else "  (missing)"
        print(f"{version}")
        print(f"  binary   {display(binary)}{found}")
        gpr = directory / f"{version}.gpr"
        if not gpr.is_file():
            print("  project  not imported")
            continue
        busy = (directory / f"{version}.lock").exists()
        print(
            f"  project  {display(gpr)}"
            + ("  (open for writing elsewhere)" if busy else "")
        )
        args.version = version
        with Session(args) as s:
            for name in s.program_names():
                print(f"  program  {name}")


###
# Arguments
###


def iter_subparsers(
    sub: Any, commands: List[Tuple[str, str, Any]]
) -> Iterator[Tuple[str, argparse.ArgumentParser]]:
    for name, help_text, func in commands:
        p = sub.add_parser(name, help=help_text, description=help_text)
        p.set_defaults(func=func)
        p.add_argument(
            "-v",
            "--version",
            metavar="GAMEID",
            help="game version (default: $DTK_VERSION, else the default in configure.py)",
        )
        p.add_argument(
            "--ghidra-dir",
            metavar="DIR",
            help="Ghidra install directory (default: $GHIDRA_INSTALL_DIR)",
        )
        p.add_argument(
            "--project-dir",
            metavar="DIR",
            help="directory of the Ghidra projects "
            "(default: $GHIDRA_DTK_PROJECT_DIR, else ghidra_project/)",
        )
        p.add_argument(
            "--lock-timeout",
            type=int,
            default=600,
            metavar="SECONDS",
            help="how long commands that write wait for a project "
            "that another Ghidra has open (default: 600)",
        )
        if name not in ("import", "status"):
            p.add_argument(
                "-p",
                "--program",
                default="main",
                help="program inside the Ghidra project (default: main)",
            )
        yield name, p


def main() -> None:
    parser = argparse.ArgumentParser(description="PyGhidra helpers for this project.")
    sub = parser.add_subparsers(dest="command", required=True, metavar="COMMAND")
    commands = [
        ("import", "Load the DOL into ghidra_project/, apply symbols.txt, analyze.", cmd_import),
        ("sync", "Re-apply symbols.txt to the Ghidra program.", cmd_sync),
        ("renames", "List names changed by hand in Ghidra, optionally write them to symbols.txt.", cmd_renames),
        ("decompile", "Print Ghidra's decompilation of functions or a whole unit.", cmd_decompile),
        ("xrefs", "List references to a symbol or address, and what a function calls.", cmd_xrefs),
        ("strings", "Search strings and show the functions that use them.", cmd_strings),
        ("run", "Run your own Python script against the Ghidra program.", cmd_run),
        ("status", "Show the versions, their binaries and what is imported.", cmd_status),
    ]  # fmt: skip
    for name, p in iter_subparsers(sub, commands):
        if name == "import":
            p.add_argument(
                "--binary",
                metavar="FILE",
                help="DOL or ELF to import (default: `object` from config.yml)",
            )
            p.add_argument(
                "-p",
                "--program",
                help="name inside the Ghidra project (default: file name without extension)",
            )
            p.add_argument(
                "--language",
                metavar="ID",
                help="Ghidra language ID for DOLs (default: Gekko_Broadway if installed)",
            )
            p.add_argument(
                "--overwrite",
                action="store_true",
                help="replace a program that was already imported",
            )
            p.add_argument(
                "--no-analysis",
                action="store_true",
                help="skip auto-analysis",
            )
        elif name == "sync":
            p.add_argument(
                "--force",
                action="store_true",
                help="also overwrite names that were changed by hand in Ghidra",
            )
        elif name == "renames":
            p.add_argument(
                "--apply",
                action="store_true",
                help="write the renames to symbols.txt",
            )
        elif name == "decompile":
            p.add_argument("targets", nargs="*", help="function names or addresses")
            p.add_argument(
                "-u",
                "--unit",
                metavar="NAME",
                help="decompile every function of a unit in splits.txt",
            )
            p.add_argument("-o", "--output", metavar="FILE", help="write to FILE")
            p.add_argument(
                "--timeout",
                type=int,
                default=60,
                help="seconds per function (default: 60)",
            )
        elif name == "xrefs":
            p.add_argument("target", help="symbol name or address")
        elif name == "strings":
            p.add_argument(
                "pattern", nargs="?", help="regular expression, case-insensitive"
            )
            p.add_argument("--min-length", type=int, default=4)
            p.add_argument("--limit", type=int, default=200)
        elif name == "run":
            p.add_argument("script", help="Python script to run")
            p.add_argument("script_args", nargs="*", help="arguments for the script")
            p.add_argument(
                "--save",
                action="store_true",
                help="save the program afterwards",
            )

    args = parser.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
