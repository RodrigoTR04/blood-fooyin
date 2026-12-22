#!/usr/bin/env bash
# add-prefetch.sh APPDIR HOTNESS_LIST: makes the AppImage read what starting fooyin needs ahead of time (see prefetch.c)
#
# What's needed is recorded by starting fooyin on a virtual display. It's done with KDE's platform theme as that needs the
# most. HOTNESS_LIST is written for mkdwarfs, which puts the files in it into blocks that are fast to read.

set -euo pipefail

readonly SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
readonly APPDIR="$(cd -- "$1" && pwd)"
readonly HOTNESS_LIST="$2"

"${CC:-cc}" -Wall -Wextra -Os -static -pthread -s "$SCRIPT_DIR/prefetch.c" -o "$APPDIR/prefetch"

home="$(mktemp -d)"
mkdir -p "$home"/{config,data,state,cache,run,tmp}
chmod 700 "$home/run"
cleanup() {
    [[ -z "${app:-}" ]] || kill "$app" 2>/dev/null || true
    [[ -z "${server:-}" ]] || kill "$server" 2>/dev/null || true
    wait 2>/dev/null || true
    rm -r -- "$home"
}
trap cleanup EXIT

mkfifo "$home/display"
Xvfb -displayfd 3 -screen 0 1400x900x24 -nolisten tcp 3> "$home/display" 2>/dev/null &
server=$!
read -r display < "$home/display"

env -i PATH="$PATH" LANG="${LANG:-C.UTF-8}" DISPLAY=":$display" HOME="$home" TMPDIR="$home/tmp" \
    XDG_CONFIG_HOME="$home/config" XDG_DATA_HOME="$home/data" XDG_STATE_HOME="$home/state" \
    XDG_CACHE_HOME="$home/cache" XDG_RUNTIME_DIR="$home/run" \
    XDG_CURRENT_DESKTOP=KDE KDE_FULL_SESSION=true KDE_SESSION_VERSION=6 QT_QPA_PLATFORM=xcb \
    "$APPDIR/AppRun" > "$home/log" 2>&1 &
app=$!

for _ in {1..60}; do
    grep -q 'Startup took' "$home/log" && break
    sleep 0.5
done
if ! grep -q 'Startup took' "$home/log"; then
    echo "fooyin didn't start:" >&2
    cat "$home/log" >&2
    exit 1
fi
sleep 2

"$APPDIR/prefetch" -r "$APPDIR" "$app" > "$home/mapped"

# Libraries are mapped, and tell which parts of them are used. Scripts and the like are small enough to read in full
{
    cat "$home/mapped"
    for file in AppRun AppRun.lib AppRun.sh .env dash lib/lib.path; do
        [[ ! -f "$APPDIR/$file" ]] || printf '%s\n 0 %s\n' "$file" "$(stat -c %s "$APPDIR/$file")"
    done
} > "$APPDIR/prefetch.list"

files="$(grep -vc '^ ' "$APPDIR/prefetch.list")"
if ((files < 100)); then
    echo "Only $files files were recorded, which can't be right" >&2
    exit 1
fi
cat > "$APPDIR/bin/00-prefetch.hook" <<'HOOK'
#!/bin/sh

# This returns at once and carries on in the background
"$APPDIR"/prefetch "$APPDIR"/prefetch.list 2>/dev/null || :
HOOK

# AppRun and the files in bin are copies of sharun. mkdwarfs only stores one of them, so all have to be in the list for it
# to be in a fast block
{
    grep -v '^ ' "$APPDIR/prefetch.list"
    printf '%s\n' prefetch prefetch.list sharun
    (cd "$APPDIR" && find bin shared/bin -type f)
} | sort -u > "$HOTNESS_LIST"

awk -v files="$files" '/^ / {size += $2} END {printf "Prefetching %.1f MB of %d files\n", size / 1e6, files}' \
    "$APPDIR/prefetch.list"
