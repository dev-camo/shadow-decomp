###
# Picks the GameCube version that the helper scripts work on.
#
# Order: the --version argument, the DTK_VERSION environment variable, the only
# GameCube version in config/, and last the default version in configure.py.
###

import ast
import os
import sys
from pathlib import Path
from typing import List, Optional


def list_versions(root: Path) -> List[str]:
    """Lists the GameCube versions, which are the ones with a DOL. config/ also holds the
    PS2 releases, but the helper scripts only read PowerPC code."""
    return sorted(
        path.parent.name
        for path in (root / "config").glob("*/config.yml")
        if "main.dol" in path.read_text(encoding="utf-8")
    )


def configure_default(root: Path) -> Optional[str]:
    """Reads VERSIONS[DEFAULT_VERSION] from configure.py without running it."""
    values = {}
    try:
        tree = ast.parse((root / "configure.py").read_text(encoding="utf-8"))
        for node in tree.body:
            if isinstance(node, ast.Assign) and len(node.targets) == 1:
                target = node.targets[0]
                if isinstance(target, ast.Name) and target.id in (
                    "VERSIONS",
                    "DEFAULT_VERSION",
                ):
                    values[target.id] = ast.literal_eval(node.value)
        return str(values["VERSIONS"][values["DEFAULT_VERSION"]])
    except (OSError, SyntaxError, ValueError, KeyError, IndexError, TypeError):  # fmt: skip
        return None


def detect_version(root: Path, arg: Optional[str]) -> str:
    versions = list_versions(root)
    if not versions:
        sys.exit("error: config/ has no GameCube versions")
    listed = ", ".join(versions)

    for source, value in (
        ("--version", arg),
        ("DTK_VERSION", os.environ.get("DTK_VERSION")),
    ):
        if not value:
            continue
        # configure.py upper-cases its --version argument, so be as lenient.
        match = [v for v in versions if v.lower() == value.lower()]
        if not match:
            sys.exit(f"error: {source} is `{value}`, expected one of: {listed}")
        return match[0]

    if len(versions) == 1:
        return versions[0]
    default = configure_default(root)
    if default in versions:
        print(
            f"note: using version {default}, the default in configure.py. "
            f"Pass --version or set DTK_VERSION to pick from: {listed}",
            file=sys.stderr,
        )
        return default
    sys.exit(f"error: pass --version or set DTK_VERSION, one of: {listed}")
