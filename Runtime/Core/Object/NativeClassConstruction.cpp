#include "NativeClassConstruction.h"
#include "NativePlatform.h"

#include <string>

namespace UE3::Core
{
NativeClassConstructor SelectRetailClassConstructor(NativeClassConstruction& Class,
    const NativeClassLookup& Lookup)
{
    if (Class.Constructor)
        return Class.Constructor;

    constexpr std::uint64_t NativeObjectFlag = 0x0400000000000000ull;
    if ((Class.ObjectFlags & NativeObjectFlag) != 0 && AllowsRetailPcNative(Class.PlatformMask))
    {
        std::u16string Key = u"autoclass";
        Key.append(Class.Name);
        Class.Constructor = Lookup.FindConstructor(Key);
    }

    if (!Class.Constructor && Class.Super)
        Class.Constructor = SelectRetailClassConstructor(*Class.Super, Lookup);
    return Class.Constructor;
}
}
