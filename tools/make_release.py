#!/usr/bin/env python3
"""Assemble a drop-in release zip for DSCS Complete Edition (Steam)."""

from __future__ import annotations

import argparse
import shutil
import sys
from pathlib import Path


def copy_tree(source: Path, target: Path) -> None:
    if not source.exists():
        return
    shutil.copytree(source, target, dirs_exist_ok=True)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--loader", required=True, type=Path, help="extracted DSCSModLoader release folder")
    parser.add_argument("--plugin", required=True, type=Path, help="built BattleSpeedPlugin.dll")
    parser.add_argument("--config", type=Path, help="config.toml override")
    parser.add_argument("--ini", type=Path, help="battle_speed.ini override")
    parser.add_argument("--out", type=Path, default=Path("dist"))
    parser.add_argument("--name", default="digimon-battle-2x")
    options = parser.parse_args()

    root = Path(__file__).resolve().parent.parent
    loader = options.loader.resolve()
    plugin = options.plugin.resolve()
    if not loader.is_dir():
        print(f"loader folder not found: {loader}", file=sys.stderr)
        return 2
    if not plugin.is_file():
        print(f"plugin not found: {plugin}", file=sys.stderr)
        return 2

    options.out.mkdir(parents=True, exist_ok=True)
    stage = options.out / options.name
    if stage.exists():
        shutil.rmtree(stage)

    copy_tree(loader, stage)
    (stage / "resources" / "plugins").mkdir(parents=True, exist_ok=True)
    shutil.copy2(plugin, stage / "resources" / "plugins" / plugin.name)

    ini = options.ini or root / "config" / "battle_speed.ini"
    config = options.config or root / "config" / "config.toml"
    shutil.copy2(ini, stage / "resources" / "battle_speed.ini")
    shutil.copy2(config, stage / "config.toml")
    shutil.copy2(root / "README.md", stage / "README.txt")

    archive = shutil.make_archive(str(options.out / options.name), "zip", options.out, options.name)
    print(f"release: {archive}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
