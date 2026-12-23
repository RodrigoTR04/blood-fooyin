#!/bin/sh
# Downloads the wgpu-native release Blood's `ui` package draws with into pkg/ui/linux.
set -eu
version=v29.0.1.1
sum=95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a
ui=$(cd "$(dirname "$0")/../pkg/ui/linux" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
curl -fsSL -o "$tmp/wgpu.zip" \
    "https://github.com/gfx-rs/wgpu-native/releases/download/$version/wgpu-linux-x86_64-release.zip"
echo "$sum  $tmp/wgpu.zip" | sha256sum -c -
unzip -q "$tmp/wgpu.zip" -d "$tmp/wgpu"
mkdir -p "$ui/lib" "$ui/third_party/webgpu"
cp "$tmp/wgpu/lib/libwgpu_native.a" "$ui/lib/"
cp "$tmp"/wgpu/include/webgpu/*.h "$ui/third_party/webgpu/"
