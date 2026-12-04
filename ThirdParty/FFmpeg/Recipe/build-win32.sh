#!/bin/sh
set -eu
archive=$(realpath "$1")
recipe=$(cd -- "$(dirname -- "$0")" && pwd)
test "$(zig version)" = 0.15.2
mkdir src
tar -xf "$archive" --strip-components=1 -C src
export RETAIL_ZIG=zig
sh src/configure --prefix=/ffmpeg --arch=x86 --target-os=mingw32 \
  --enable-cross-compile --cc='zig cc -target x86-windows-gnu' \
  --cxx='zig c++ -target x86-windows-gnu' --ld='zig cc -target x86-windows-gnu' \
  --ar='zig ar' --ranlib='zig ranlib' --windres="$recipe/ffmpeg-windres" \
  --disable-asm --disable-x86asm --disable-programs --disable-doc \
  --disable-everything --disable-autodetect --enable-shared --disable-static \
  --disable-avdevice --disable-avfilter --disable-swscale --enable-swresample \
  --disable-postproc --disable-network --disable-stripping --enable-protocol=file \
  --enable-demuxer=bink --enable-decoder=bink,binkaudio_dct,binkaudio_rdft
make -j4 'DLLTOOL=zig dlltool' DESTDIR="$PWD/install" install
