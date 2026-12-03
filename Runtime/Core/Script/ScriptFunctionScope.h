#pragma once

#include "ScriptScalarLocals.h"
#include "UnName.h"

#include <compare>
#include <optional>

namespace UE3::Core
{
class ScriptReceiver;

struct ScriptScopeKey
{
    std::u16string_view Package;
    std::uint32_t Export;
    auto operator<=>(const ScriptScopeKey&) const = default;
};

struct ScriptFunctionNameIndex { std::uint32_t Index; };

struct ScriptCallable
{
    using InvokeFunction = std::optional<ScriptScalarValue>(*)(const ScriptReceiver&,
        std::span<const ScriptScalarValue>);

    const void* Signature;
    InvokeFunction Invoke;
};

struct ScriptFunctionSlot
{
    FName Name{};
    const ScriptCallable* Body;
    bool DeclaredOnly = false;
};

struct ScriptFunctionScope
{
    std::span<const ScriptFunctionSlot> Functions;
    const ScriptFunctionScope* Super = nullptr;
};

}
