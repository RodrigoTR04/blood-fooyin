#!/usr/bin/env bash
# replace-qtquick.sh APPDIR: replaces QtQuick and QML in an AppDir with stand-ins (see qtquick.cpp)

set -euo pipefail

readonly STUB_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
readonly LIB_DIR="$1/lib"

work="$(mktemp -d)"
trap 'rm -r -- "$work"' EXIT

moc="$(pkg-config --variable=libexecdir Qt6Core)/moc"
"$moc" "$STUB_DIR/qtquick.h" -o "$work/moc_qtquick.cpp"
echo 'Qt_6 { global: *; };' > "$work/version.map"

# The same library is used for both names, as they don't share any symbols
# shellcheck disable=SC2046
"${CXX:-c++}" -std=c++20 -Os -fPIC -shared -fvisibility=hidden -I"$STUB_DIR" -I"$work" \
    $(pkg-config --cflags Qt6Gui) "$STUB_DIR/qtquick.cpp" -o "$work/stub.so" \
    -Wl,--version-script="$work/version.map" -Wl,-soname,libQt6Quick.so.6 -Wl,-s -Wl,--as-needed \
    $(pkg-config --libs Qt6Core)

# Everything that's used from the real libraries has to be in the stand-in. This stops the build if an update of KDE's
# libraries starts using something else
symbols() { nm -D "$@" 2>/dev/null | awk '{print $NF}' | sed 's/@.*//' | sort -u; }

symbols --defined-only "$work/stub.so" > "$work/provided"
find "$LIB_DIR" -maxdepth 1 -type f -regextype posix-extended -regex ".*/libQt6(Quick|Qml).*" -print0 \
    | while IFS= read -r -d '' library; do symbols --defined-only "$library"; done | sort -u > "$work/replaced"

find "$1" -type f -name '*.so*' -print0 | while IFS= read -r -d '' file; do
    case "${file##*/}" in libQt6Quick* | libQt6Qml*) continue ;; esac
    if readelf -d "$file" 2>/dev/null | grep -qE 'NEEDED.*libQt6(Quick|Qml)'; then
        missing="$(symbols --undefined-only "$file" | comm -12 - "$work/replaced" | comm -23 - "$work/provided")"
        if [[ -n "$missing" ]]; then
            echo "${file##*/} needs symbols from QtQuick that aren't in $STUB_DIR/qtquick.cpp:" >&2
            c++filt <<< "$missing" >&2
            exit 1
        fi
    fi
done

find "$LIB_DIR" -maxdepth 1 -regextype posix-extended -regex ".*/libQt6(Quick|Qml).*" -delete
install -m755 "$work/stub.so" "$LIB_DIR/libQt6Quick.so.6"
ln -s libQt6Quick.so.6 "$LIB_DIR/libQt6QuickControls2.so.6"
echo "Replaced QtQuick with a stand-in"
