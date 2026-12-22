#!/usr/bin/env python3
"""Removes what fooyin can't use from an AppDir made by quick-sharun.

    trim.py APPDIR [--dry-run]

quick-sharun deploys every plugin of each kind that Qt and KDE Frameworks have, along with everything those link to. Most
can't be reached from fooyin, such as the plugins for writing Wayland compositors or the KIO worker for Windows shares.

Plugins are removed by the patterns below. Libraries are never removed by name: one is only removed if it was in use
before the plugins were removed and nothing that's left refers to it any more. A reference is either being linked to it
or containing its name, which is how libraries that are loaded at runtime are found. Libraries which nothing referred to
in the first place are left alone, as they're loaded in some way that can't be seen here.
"""

import argparse
import fnmatch
import os
import re
import subprocess
import sys
from pathlib import Path

UNUSED_PLUGINS = [
    # Only the compositor side of Wayland uses these. The client side is in wayland-graphics-integration-client
    "lib/qt6/plugins/wayland-graphics-integration-server/*",
    # Platforms without a window system. fooyin's desktop file and its docs only cover X11 and Wayland
    "lib/qt6/plugins/platforms/libqeglfs.so",
    "lib/qt6/plugins/platforms/libqlinuxfb.so",
    "lib/qt6/plugins/platforms/libqminimalegl.so",
    "lib/qt6/plugins/platforms/libqvkkhrdisplay.so",
    # Needs QML files which aren't deployed
    "lib/qt6/plugins/platforminputcontexts/libqtvirtualkeyboardplugin.so",
    # fooyin only opens SQLite databases
    "lib/qt6/plugins/sqldrivers/libqsqlibase.so",
    "lib/qt6/plugins/sqldrivers/libqsqlmysql.so",
    "lib/qt6/plugins/sqldrivers/libqsqlodbc.so",
    "lib/qt6/plugins/sqldrivers/libqsqlpsql.so",
    # Video decoding
    "lib/dri/*_drv_video.so",
    "lib/vdpau/*",
]

# KIO workers which the file dialog uses for browsing. appimage-build.sh only asks for the first, and quick-sharun adds
# all of the others that are installed
USED_KIO_WORKERS = {"kio_file.so", "kio_trash.so", "kio_remote.so", "desktop.so", "recentlyused.so"}

LIBRARY_NAME = re.compile(rb"lib[A-Za-z0-9_+.-]+\.so(?:\.[0-9]+)*")


def is_library(path):
    return re.fullmatch(r"lib/(samba/|mbedtls3/)?[^/]+", path) is not None


def needed(path):
    output = subprocess.run(["readelf", "-dW", path], capture_output=True, text=True, check=False).stdout
    return re.findall(r"\(NEEDED\).*\[(.*)\]", output)


class AppDir:
    def __init__(self, root):
        self.root = root
        self.files = {}
        self.names = {}
        links = []
        for directory, _, names in os.walk(root):
            for name in names:
                path = Path(directory, name)
                relative = str(path.relative_to(root))
                if path.is_symlink():
                    links.append(path)
                    continue
                data = path.read_bytes()
                if data[:4] != b"\x7fELF":
                    continue
                references = set(needed(path)) | {match.decode() for match in LIBRARY_NAME.findall(data)}
                self.files[relative] = references
                self.names.setdefault(name, set()).add(relative)
        for link in links:
            target = os.path.relpath(os.path.realpath(link), os.path.realpath(root))
            if target in self.files:
                self.names.setdefault(link.name, set()).add(target)

    def reachable(self, removed=frozenset()):
        todo = [path for path in self.files if not is_library(path) and path not in removed]
        found = set()
        while todo:
            path = todo.pop()
            if path in found or path in removed:
                continue
            found.add(path)
            for name in self.files[path]:
                todo.extend(self.names.get(name, ()))
        return found


def unused_plugins(files):
    for path in files:
        if any(fnmatch.fnmatch(path, pattern) for pattern in UNUSED_PLUGINS):
            yield path
        elif path.startswith("lib/qt6/plugins/kf6/kio/") and os.path.basename(path) not in USED_KIO_WORKERS:
            yield path


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("appdir", type=Path)
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()

    if not (args.appdir / "AppRun").exists():
        sys.exit(f"{args.appdir} is not an AppDir")

    appdir = AppDir(args.appdir)
    plugins = set(unused_plugins(appdir.files))
    if not plugins:
        sys.exit("None of the unused plugins were found. Has the layout of the AppDir changed?")

    unused = plugins | (appdir.reachable() - appdir.reachable(plugins))

    size = 0
    for path in sorted(unused):
        size += (args.appdir / path).stat().st_size
        print(f"Removing {path}")
        if not args.dry_run:
            (args.appdir / path).unlink()

    if not args.dry_run:
        for directory, _, names in os.walk(args.appdir):
            for name in names:
                path = Path(directory, name)
                if path.is_symlink() and not path.exists() and not os.path.isabs(os.readlink(path)):
                    path.unlink()

    print(f"Removed {len(unused)} files, {size / 1e6:.1f} MB")


if __name__ == "__main__":
    main()
