#include <windows.h>
#include <d3d11.h>
#include "UnNvApi.h"

namespace
{
using FQueryInterface = void* (__cdecl *)(unsigned int);

struct FNvDriver
{
    HMODULE Module = LoadLibraryExW(L"nvapi.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    FQueryInterface Query = Module
        ? reinterpret_cast<FQueryInterface>(GetProcAddress(Module, "nvapi_QueryInterface"))
        : nullptr;
    NvAPI_Status Status = NVAPI_LIBRARY_NOT_FOUND;

    FNvDriver()
    {
        if (Query)
        {
            // IDs are published in NVIDIA's nvapi_interface.h.
            const auto Initialize = reinterpret_cast<decltype(&NvAPI_Initialize)>(Query(0x0150e828));
            Status = Initialize ? Initialize() : NVAPI_NO_IMPLEMENTATION;
        }
    }

    ~FNvDriver()
    {
        if (Status == NVAPI_OK)
        {
            const auto Unload = reinterpret_cast<decltype(&NvAPI_Unload)>(Query(0xd22bdd7e));
            if (Unload)
                Unload();
        }
        if (Module)
            FreeLibrary(Module);
    }
};

FNvDriver& GetDriver()
{
    static FNvDriver Driver;
    return Driver;
}

template <typename Function, typename... Args>
NvAPI_Status CallDriver(unsigned int Id, Args... Arguments)
{
    const auto& Driver = GetDriver();
    if (Driver.Status != NVAPI_OK)
        return Driver.Status;
    const auto Entry = reinterpret_cast<Function>(Driver.Query(Id));
    return Entry ? Entry(Arguments...) : NVAPI_NO_IMPLEMENTATION;
}
}

NvAPI_Status __cdecl NvAPI_Stereo_IsEnabled(NvU8* Enabled)
{
    return CallDriver<decltype(&NvAPI_Stereo_IsEnabled)>(0x348ff8e1, Enabled);
}

NvAPI_Status __cdecl NvAPI_Stereo_Disable()
{
    return CallDriver<decltype(&NvAPI_Stereo_Disable)>(0x2ec50c2b);
}

NvAPI_Status __cdecl NvAPI_Initialize()
{
    return GetDriver().Status;
}

NvAPI_Status __cdecl NvAPI_GetErrorMessage(NvAPI_Status Status, NvAPI_ShortString Description)
{
    return CallDriver<decltype(&NvAPI_GetErrorMessage)>(0x6c2d048c, Status, Description);
}

NvAPI_Status __cdecl NvAPI_D3D_GetCurrentSLIState(IUnknown* Device, NV_GET_CURRENT_SLI_STATE* State)
{
    return CallDriver<decltype(&NvAPI_D3D_GetCurrentSLIState)>(0x4b708b54, Device, State);
}

NvAPI_Status __cdecl NvAPI_Stereo_CreateConfigurationProfileRegistryKey(NV_STEREO_REGISTRY_PROFILE_TYPE Type)
{
    return CallDriver<decltype(&NvAPI_Stereo_CreateConfigurationProfileRegistryKey)>(0xbe7692ec, Type);
}

NvAPI_Status __cdecl NvAPI_Stereo_CreateHandleFromIUnknown(IUnknown* Device, StereoHandle* Handle)
{
    return CallDriver<decltype(&NvAPI_Stereo_CreateHandleFromIUnknown)>(0xac7e37f4, Device, Handle);
}

NvAPI_Status __cdecl NvAPI_Stereo_DestroyHandle(StereoHandle Handle)
{
    return CallDriver<decltype(&NvAPI_Stereo_DestroyHandle)>(0x3a153134, Handle);
}

NvAPI_Status __cdecl NvAPI_Stereo_GetEyeSeparation(StereoHandle Handle, float* Separation)
{
    return CallDriver<decltype(&NvAPI_Stereo_GetEyeSeparation)>(0xce653127, Handle, Separation);
}

NvAPI_Status __cdecl NvAPI_Stereo_GetSeparation(StereoHandle Handle, float* Separation)
{
    return CallDriver<decltype(&NvAPI_Stereo_GetSeparation)>(0x451f2134, Handle, Separation);
}

NvAPI_Status __cdecl NvAPI_Stereo_GetConvergence(StereoHandle Handle, float* Convergence)
{
    return CallDriver<decltype(&NvAPI_Stereo_GetConvergence)>(0x4ab00934, Handle, Convergence);
}

NvAPI_Status __cdecl NvAPI_Stereo_IsActivated(StereoHandle Handle, NvU8* Active)
{
    return CallDriver<decltype(&NvAPI_Stereo_IsActivated)>(0x1fb0bc30, Handle, Active);
}
