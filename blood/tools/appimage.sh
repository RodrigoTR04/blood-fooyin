#!/bin/sh
# Makes an AppImage in `out/` that runs on other systems too, with Podman:
#
#     sh tools/appimage.sh [FOLDER]
#
# It builds what's here in a container, and takes nothing along from this computer besides Blood itself.
set -eu
cd "$(dirname "$0")/.."
mkdir -p "${1:-out}"
out="$(cd "${1:-out}" && pwd)"
cache="${XDG_CACHE_HOME:-$HOME/.cache}/fooyin-blood-appimage"
mkdir -p "$cache"
podman build -q -t fooyin-blood-appimage -f tools/appimage/Containerfile tools/appimage
# The sources are only borrowed: what's written there is gone afterwards.
podman run --rm --security-opt label=disable --tmpfs /work:size=3g,exec \
    -v "$(cd .. && pwd)":/src:O -v "$(readlink -f "$HOME/.blood/default")":/opt/blood:O -v "$cache":/root/.cache -v "$out":/out \
    -e PATH=/opt/blood:/usr/local/bin:/usr/bin:/usr/sbin \
    fooyin-blood-appimage bash /src/blood/tools/appimage/inside.sh
