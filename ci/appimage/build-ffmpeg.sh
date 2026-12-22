#!/usr/bin/env bash
# build-ffmpeg.sh WORK_DIR: replaces the system's ffmpeg with one that only has what fooyin can use
#
# Distributions build ffmpeg with everything for video, which is most of its size and of the libraries it links to. This
# has all of the demuxers, muxers and parsers, and all of the audio decoders and encoders. For video, it keeps the common
# decoders, as they're used to identify the streams of files which have both. The version has to match the headers and
# libraries fooyin was built with, so it's checked against the system's.

set -euo pipefail

readonly VERSION=9.1
readonly SHA256=1a4d394ae63d190a526cd052eb4415c156b5c5e2df37efab41a7de0b8fde2433
readonly VIDEO_DECODERS='bmp|flv|gif|h263|h264|hevc|mjpeg|mpeg1video|mpeg2video|mpeg4|mpegvideo|msmpeg4v[123]|png|rawvideo|theora|vc1|vp8|vp9|webp|wmv[123]'

readonly WORK_DIR="$1/ffmpeg-$VERSION"

system_version="$(ffmpeg -hide_banner -version | sed -nE '1s/^ffmpeg version n?([0-9.]+).*/\1/p')"
if [[ "$system_version" != "$VERSION" ]]; then
    echo "The system has ffmpeg $system_version, but this builds $VERSION. Update VERSION and SHA256 in $0" >&2
    exit 1
fi

mkdir -p "$WORK_DIR"
cd "$WORK_DIR"
archive="ffmpeg-$VERSION.tar.xz"
if ! echo "$SHA256  $archive" | sha256sum --check --status 2>/dev/null; then
    curl --fail --silent --show-error --location --retry 3 -o "$archive" "https://ffmpeg.org/releases/$archive"
    echo "$SHA256  $archive" | sha256sum --check
fi
tar -xf "$archive" --strip-components=1

# Video, subtitle and data codecs of the system's ffmpeg. Anything that isn't recognised stays enabled
unused() {
    ffmpeg -hide_banner "-$1" 2>/dev/null | awk '/^ ------/ {list = 1; next} list && $1 ~ /^[VSD]/ {print $2}' | sort -u \
        | comm -12 - <(./configure "--list-$1" | tr -s ' \t' '\n' | sort -u) | grep -vxE "$2" | paste -sd,
}

./configure \
    --prefix=/usr --enable-shared --disable-static --disable-debug --disable-programs --disable-doc \
    --enable-small --enable-lto --enable-gpl --enable-version3 --disable-autodetect \
    --disable-avdevice --disable-swscale --disable-hwaccels \
    --enable-avisynth --enable-bzlib --enable-iconv --enable-lzma --enable-openssl --enable-zlib \
    --enable-libmodplug --enable-libmp3lame --enable-libopenmpt --enable-libopus --enable-libsoxr --enable-libspeex \
    --enable-libvorbis --enable-libxml2 \
    --disable-filters --enable-filter=abuffer,abuffersink,aformat,anull,anullsink,aresample,ebur128 \
    --disable-decoder="$(unused decoders "$VIDEO_DECODERS")" --disable-encoder="$(unused encoders '')"
make -j"$(nproc)"
make install
strip --strip-unneeded /usr/lib/lib{avcodec,avfilter,avformat,avutil,swresample}.so.*.*.*
