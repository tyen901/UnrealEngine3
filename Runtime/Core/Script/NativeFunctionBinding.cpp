#include "NativeFunctionBinding.h"
#include "NativePlatform.h"

#include <stdexcept>

namespace UE3::Core
{
FunctionBinding BindRetailFunction(const PackageFunction& Function,
    const NativeClassBindingContext& Owner, std::u16string_view FunctionName)
{
    constexpr std::uint32_t NativeFunctionFlag = 0x400;
    constexpr std::uint32_t InterfaceClassFlag = 0x4000;
    constexpr std::uint16_t NativeTableSize = 4096;

    if ((Function.FunctionFlags & NativeFunctionFlag) == 0 ||
        (Owner.Flags & InterfaceClassFlag) != 0 ||
        !AllowsRetailPcNative(Owner.PlatformMask))
        return ScriptBodyBinding{};

    if (Function.NativeIndex != 0)
    {
        if (Function.NativeIndex >= NativeTableSize)
            throw std::runtime_error("Retail function native index exceeds the dispatch table");
        return NativeIndexBinding{Function.NativeIndex};
    }

    std::u16string Symbol = u"int";
    Symbol.append(Owner.NativePrefix);
    Symbol.append(Owner.Name);
    Symbol.append(u"exec");
    Symbol.append(FunctionName);
    return NativeNameBinding{std::move(Symbol)};
}
}
