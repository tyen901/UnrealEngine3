#pragma once

#include "PackageScriptMetadata.h"

#include <string_view>
#include <variant>

namespace UE3::Core
{
struct ScriptBodyBinding {};
struct NativeIndexBinding { std::uint16_t Index; };
struct NativeNameBinding { std::u16string Symbol; };
using FunctionBinding = std::variant<ScriptBodyBinding, NativeIndexBinding, NativeNameBinding>;

struct NativeClassBindingContext
{
    std::uint32_t Flags;
    std::uint8_t PlatformMask;
    std::u16string_view NativePrefix;
    std::u16string_view Name;
};

FunctionBinding BindRetailFunction(const PackageFunction& Function,
    const NativeClassBindingContext& Owner, std::u16string_view FunctionName);
}
