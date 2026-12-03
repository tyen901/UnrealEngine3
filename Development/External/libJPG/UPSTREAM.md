# jpeg-compressor 1.04

Richard Geldreich's public-domain JPEG encoder and decoder, from
`jpeg-compressor/tags/v104/` in the [Google Code source archive](https://storage.googleapis.com/google-code-archive-source/v2/code.google.com/jpeg-compressor/source-archive.zip)
(SHA-256 `7a0c9a9db5894efa730a95af1df50cd8043105b32518a7418b8d436003fdb795`).
This is the project referenced by UE3's `Engine/Src/UnJPEG.cpp`.

The only local codec change routes jpgd allocation and release through the
optional hooks selected by the Engine caller. The decoded pixel buffer
belongs to the same allocator as the Engine and Substance callers.
