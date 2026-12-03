#pragma once

extern "C" bool RunWin32Structured(
    int (*Run)(void*), int (*Filter)(void*, void*), void* Context, int* Result);
