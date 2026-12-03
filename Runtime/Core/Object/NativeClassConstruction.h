#pragma once

#include <cstdint>
#include <string_view>

namespace UE3::Core
{
class UObject;
using NativeClassConstructor = void (*)(UObject* Storage);

struct NativeClassConstruction
{
    std::u16string_view Name;
    std::uint64_t ObjectFlags;
    std::uint8_t PlatformMask;
    NativeClassConstructor Constructor;
    NativeClassConstruction* Super;
};

class NativeClassLookup
{
public:
    virtual ~NativeClassLookup() = default;
    virtual NativeClassConstructor FindConstructor(std::u16string_view AutoClassSymbol) const = 0;
};

NativeClassConstructor SelectRetailClassConstructor(NativeClassConstruction& Class,
    const NativeClassLookup& Lookup);
}
