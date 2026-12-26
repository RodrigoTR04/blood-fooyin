#!/usr/bin/env python3
"""Puts the player where the desktop finds it: the program, its entry in the menus, what software centres say about it, and
its icons.

    python3 tools/install.py [PREFIX]      # ~/.local without one, or /usr with DESTDIR set for a package
"""
import os
import re
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent.parent
ROOT = HERE.parent
NAME = "org.fooyin.fooyin"


def mime_types() -> list[str]:
    """The kinds of files as the C++ version's parts name them."""
    found: list[str] = []
    for path in sorted([ROOT / "CMakeLists.txt", *ROOT.glob("src/**/CMakeLists.txt")]):
        for block in re.findall(r"\bMIMETYPES\s+((?:[\w.+-]+/[\w.+-]+\s+)+)", path.read_text()):
            for x in block.split():
                if x not in found:
                    found.append(x)
    return found


def main() -> None:
    prefix = Path(sys.argv[1] if len(sys.argv) > 1 else "~/.local").expanduser()
    to = Path(os.environ.get("DESTDIR", "") + str(prefix))
    program = HERE / "fooyin"
    if not program.exists():
        sys.exit("Build it first: blood build fooyin.main -o fooyin")
    entry = (ROOT / "dist/linux" / f"{NAME}.desktop.in").read_text()
    entry = entry.replace("@FOOYIN_MIMETYPES@", ";".join(mime_types()) + ";").replace(";Qt;", ";")

    def put(what: Path | str, where: str, mode: int = 0o644) -> None:
        place = to / where
        place.parent.mkdir(parents=True, exist_ok=True)
        # A program that runs can't be written over, but it can be replaced.
        new = place.with_name(place.name + ".new")
        if isinstance(what, str):
            new.write_text(what)
        else:
            shutil.copyfile(what, new)
        new.chmod(mode)
        new.replace(place)
        print(place)

    put(program, "bin/fooyin", 0o755)
    for extra in ["fooyin-projectm"]:
        if (HERE / extra).exists():
            put(HERE / extra, f"bin/{extra}", 0o755)
    put(entry, f"share/applications/{NAME}.desktop")
    put(ROOT / "dist/linux" / f"{NAME}.metainfo.xml", f"share/metainfo/{NAME}.metainfo.xml")
    for text in sorted((HERE / "translations").iterdir()):
        put(text, f"share/fooyin-blood/translations/{text.name}")
    for size in [16, 22, 32, 48, 64, 128, 256, 512]:
        put(ROOT / "data/icons" / f"{size}-fooyin.png", f"share/icons/hicolor/{size}x{size}/apps/{NAME}.png")
    put(ROOT / "data/icons/sc-fooyin.svg", f"share/icons/hicolor/scalable/apps/{NAME}.svg")


if __name__ == "__main__":
    main()
