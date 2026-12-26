#!/bin/bash
# Runs in the container: builds both programs and puts them in an AppImage with everything they need. See ../appimage.sh.
set -euo pipefail

[[ -e /runtime-x86_64 ]] || { echo "This only runs in its container, by tools/appimage.sh" >&2; exit 1; }
readonly A=/work/AppDir
rm -rf "$A"
mkdir -p "$A"/{bin,lib/gconv,share/vulkan,share/licenses}

cd /src/blood
# Blood's own packages, checked against package.lock.
blood pkg fetch
echo "Building the player"
blood build fooyin.main -o /work/fooyin
echo "Building the scenes"
blood build scenes.main -o /work/fooyin-projectm

# What a program or library needs, all the way down.
needs() { ldd "$1" | awk '/=> \//{print $3}'; }
bring() {
    local lib name
    while read -r lib; do
        name="$(basename "$lib")"
        [[ -e "$A/lib/$name" ]] || install -m755 "$(readlink -f "$lib")" "$A/lib/$name"
    done
}
install -m755 /work/fooyin "$A/lib/fooyin.program"
install -m755 /work/fooyin-projectm "$A/lib/fooyin-projectm.program"
needs /work/fooyin | bring
needs /work/fooyin-projectm | bring
# These are only looked for once it runs. Drivers for a graphics card aren't among them, as they have to fit the system, but
# there's one that does without a card.
for late in libvulkan.so.1 libvulkan_lvp.so libGLX.so.0 libEGL.so.1 libX11.so.6 libX11-xcb.so.1 libnss_dns.so.2; do
    if [[ -e "/usr/lib64/$late" ]]; then
        echo "/usr/lib64/$late" | bring
        needs "/usr/lib64/$late" | bring
    fi
done
sed 's#"library_path": *"[^"]*"#"library_path": "libvulkan_lvp.so"#' /usr/share/vulkan/icd.d/lvp_icd.x86_64.json \
    > "$A/share/vulkan/lvp_icd.json"
cp -rL /usr/lib64/gconv/. "$A/lib/gconv/"
rm -f "$A/lib/gconv/gconv-modules.cache"
strip --strip-unneeded "$A"/lib/*.so* "$A"/lib/*.program "$A"/lib/gconv/*.so || true

# The entry for the menus, the icons and the translations are the same as for an installed one.
cp /work/fooyin fooyin
DESTDIR="$A" python3 tools/install.py /usr > /dev/null
rm -r "$A/usr/bin"
mv "$A/usr/share/fooyin-blood" "$A/share/fooyin-blood"
ln -s usr/share/applications/org.fooyin.fooyin.desktop "$A/org.fooyin.fooyin.desktop"
cp "$A/usr/share/icons/hicolor/256x256/apps/org.fooyin.fooyin.png" "$A/org.fooyin.fooyin.png"
ln -s org.fooyin.fooyin.png "$A/.DirIcon"
cp ../COPYING "$A/share/licenses/fooyin"

# The loader of the C library has the player's name, so that this is what the program is called wherever it's looked up.
install -m755 "$(readlink -f /usr/lib64/ld-linux-x86-64.so.2)" "$A/bin/fooyin"
ln "$A/bin/fooyin" "$A/bin/fooyin-projectm.loader"
install -m755 tools/appimage/fooyin-projectm "$A/bin/fooyin-projectm"
install -m755 tools/appimage/AppRun "$A/AppRun"

du -sh "$A"
version="$(sed -n 's/^const VERSION: str = "\(.*\)"/\1/p' app/command_line.blood)"
out="/out/fooyin-blood-${version:?}-x86_64.AppImage"
mksquashfs "$A" /work/a.squashfs -root-owned -noappend -comp zstd -Xcompression-level 19 -b 256K -quiet -no-progress
cat /runtime-x86_64 /work/a.squashfs > "$out.new"
chmod 755 "$out.new"
mv "$out.new" "$out"
ls -lh "$out"
