# FFmpeg 7.1.6

The game links the four shared Win32 libraries in `Win32/` to read Bink movies.
The public headers and MSVC-format import libraries are from the same build as the
DLLs. No separate FFmpeg installation, executable or codec pack is needed.

| Library | Runtime |
| --- | --- |
| avcodec | avcodec-61.dll |
| avformat | avformat-61.dll |
| avutil | avutil-59.dll |
| swresample | swresample-5.dll |

[Unmodified upstream release](https://ffmpeg.org/releases/ffmpeg-7.1.6.tar.xz):
the corresponding source is included at `Source/ffmpeg-7.1.6.tar.xz`, SHA-256
`d1406dea139dba8b99409d78222272fe25fe30cc5dad7e11c70874f45e4ed17f`.
This configuration uses LGPL 2.1 or later; see [the license](COPYING.LGPLv2.1)
and [upstream licensing notes](LICENSE.md). Releases containing the DLLs must
retain the notices and provide the matching source.

## Rebuilding the dependency

Only maintainers replacing these libraries need this step. Use Zig 0.15.2,
GNU make, a POSIX shell and Python. Extract the source to a directory called
`src` inside an empty build directory. Expose the engine's
`../../Toolchains/ZigWin32Windres.py` as the executable `ffmpeg-windres` on PATH.
From the build directory:

```sh
export RETAIL_ZIG=zig
sh src/configure --prefix=/ffmpeg --arch=x86 --target-os=mingw32 \
  --enable-cross-compile --cc='zig cc -target x86-windows-gnu' \
  --cxx='zig c++ -target x86-windows-gnu' --ld='zig cc -target x86-windows-gnu' \
  --ar='zig ar' --ranlib='zig ranlib' --windres=ffmpeg-windres \
  --disable-asm --disable-x86asm --disable-programs --disable-doc \
  --disable-everything --disable-autodetect --enable-shared --disable-static \
  --disable-avdevice --disable-avfilter --disable-swscale --enable-swresample \
  --disable-postproc --disable-network --disable-stripping --enable-protocol=file \
  --enable-demuxer=bink --enable-decoder=bink,binkaudio_dct,binkaudio_rdft
make -j4 'DLLTOOL=zig dlltool' DESTDIR="$PWD/install" install
```

Keep the headers from `install/ffmpeg/include/`. From `install/ffmpeg/bin/`,
place the four DLLs in `Win32/bin/` and their four `.lib` files in `Win32/lib/`.
