#include "WindowsStructuredException.h"

#if defined(_WIN32) && !defined(_XBOX) && (!defined(XBOX) || !XBOX)

extern "C" void* _exception_info();

extern "C" bool RunWin32Structured(
    int (*Run)(void*), int (*Filter)(void*, void*), void* Context, int* Result)
{
    __try
    {
        *Result = Run(Context);
        return true;
    }
    __except (Filter(Context, _exception_info()))
    {
        return false;
    }
}

#endif
