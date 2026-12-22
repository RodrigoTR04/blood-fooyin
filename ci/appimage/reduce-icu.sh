#!/usr/bin/env bash
# reduce-icu.sh APPDIR: removes the data which fooyin doesn't use from ICU
#
# fooyin uses ICU to sort, to detect and convert charsets, and to find the words to capitalise. That needs collation
# rules, converters and the root break rules. The rest is for formatting numbers and dates and for names of languages,
# regions, currencies, units and time zones. Nothing else in the AppImage may use ICU, which is checked first.

set -euo pipefail

readonly LIB_DIR="$1/lib"

library="$(readlink -f "$LIB_DIR"/libicudata.so.??)"
soname="$(objdump -p "$library" | awk '/SONAME/ {print $2}')"
major="${soname##*.}"
name="icudt${major}l"

users="$(find "$1" -type f -name '*.so*' ! -name 'libicu*' -print0 \
    | xargs -0 -I{} sh -c 'readelf -d "$1" 2>/dev/null | grep -q "NEEDED.*libicu" && echo "${1##*/}" || :' _ {} | sort -u)"
others="$(grep -v '^libfooyin_' <<< "$users" || :)"
if [[ -n "$others" ]]; then
    echo "ICU is also used by the following, so its data can't be reduced:" "$others" >&2
    exit 1
fi

work="$(mktemp -d)"
trap 'rm -r -- "$work"' EXIT

# The library only has one symbol, which is the data package
offset="$((16#$(readelf -sW "$library" | awk '/icudt[0-9]+_dat/ {print $2; exit}')))"
tail -c "+$((offset + 1))" "$library" > "$work/$name.dat"
icupkg -l "$work/$name.dat" | sed 's/^ *//' \
    | grep -E '^(unit|lang|curr|region|translit|rbnf|zone)/|^unames\.icu$|^[a-z]{2,3}(_[A-Za-z0-9_]+)?\.res$' > "$work/unused.txt"
mkdir "$work/reduced"
icupkg -r "$work/unused.txt" "$work/$name.dat" "$work/reduced/$name.dat"

cd "$work/reduced"
genccode -a gcc -e "icudt$major" -n "icudt$major" -d . "$name.dat"
"${CC:-cc}" -shared -nostdlib -Wl,-Bsymbolic -Wl,-soname,"$soname" -Wl,-z,max-page-size=4096 -Wl,-s -o data.so ./*.S
if (($(stat -c %s data.so) * 3 > $(stat -c %s "$library") * 2)); then
    echo "Hardly anything was removed from the ICU data. Has its layout changed?" >&2
    exit 1
fi
echo "Reduced ICU data from $(stat -c %s "$library") to $(stat -c %s data.so) bytes"
install -m755 data.so "$library"
