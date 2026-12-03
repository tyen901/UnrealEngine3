#pragma once

#include "UnName.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <variant>

namespace UE3::Core
{
class UObject;

using ScriptScalarValue = std::variant<std::uint8_t, std::int32_t, float, bool, UObject*, FName>;

enum class ScriptPropertyType : std::uint8_t
{
    Byte,
    Int,
    Float,
    Bool,
    Object,
    Name
};

struct ScriptMemberKey
{
    std::u16string_view Package;
    std::uint32_t DeclaringClass;
    std::uint32_t Property;

    bool operator==(const ScriptMemberKey&) const = default;
};

struct ScriptPropertyBinding
{
    std::uint32_t Reference;
    std::size_t Offset;
    ScriptPropertyType Type;
    std::uint32_t BoolMask;
    bool Networked = false;
    ScriptMemberKey Member{};
};


class ScriptScalarStorage
{
public:
    ScriptScalarStorage(std::span<std::byte> Storage, std::span<const ScriptPropertyBinding> Bindings)
        : Storage(Storage), Bindings(Bindings) {}

    const ScriptPropertyBinding& Resolve(std::uint32_t Reference) const;
    const ScriptPropertyBinding& Resolve(ScriptMemberKey Member) const;
    ScriptScalarValue Read(const ScriptPropertyBinding& Binding) const;
    void Write(const ScriptPropertyBinding& Binding, const ScriptScalarValue& Value);

private:
    std::span<std::byte> BytesFor(const ScriptPropertyBinding& Binding) const;

    std::span<std::byte> Storage;
    std::span<const ScriptPropertyBinding> Bindings;
};

}
