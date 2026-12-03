#include "ScriptScalarLocals.h"

#include <bit>
#include <cstring>
#include <stdexcept>

namespace UE3::Core
{
namespace
{
std::uint32_t ReadBits(std::span<const std::byte> Storage)
{
    std::uint32_t Value = 0;
    unsigned Shift = 0;
    for (const auto Byte : Storage)
    {
        Value |= std::to_integer<std::uint32_t>(Byte) << Shift;
        Shift += 8;
    }
    return Value;
}

void WriteBits(std::span<std::byte> Storage, std::uint32_t Value)
{
    for (auto& Byte : Storage)
    {
        Byte = static_cast<std::byte>(Value & 0xff);
        Value >>= 8;
    }
}
}

const ScriptPropertyBinding& ScriptScalarStorage::Resolve(std::uint32_t Reference) const
{
    for (const auto& Binding : Bindings)
        if (Binding.Reference == Reference)
            return Binding;
    throw std::runtime_error("Retail script property reference is not linked");
}

const ScriptPropertyBinding& ScriptScalarStorage::Resolve(ScriptMemberKey Member) const
{
    if (Member.Property != 0 && Member.DeclaringClass != 0 && !Member.Package.empty())
        for (const auto& Binding : Bindings)
            if (Binding.Member == Member)
                return Binding;
    throw std::runtime_error("Retail script member is not linked to the receiver");
}

std::span<std::byte> ScriptScalarStorage::BytesFor(const ScriptPropertyBinding& Binding) const
{
    const std::size_t Width = Binding.Type == ScriptPropertyType::Object ? sizeof(UObject*) :
        Binding.Type == ScriptPropertyType::Byte ? 1 : Binding.Type == ScriptPropertyType::Name ? 8 : 4;
    if (Binding.Offset > Storage.size() || Width > Storage.size() - Binding.Offset)
        throw std::runtime_error("Retail script property exceeds linked storage");
    if (Binding.Type == ScriptPropertyType::Bool && !std::has_single_bit(Binding.BoolMask))
        throw std::runtime_error("Retail bool property requires a single mask bit");
    return Storage.subspan(Binding.Offset, Width);
}

ScriptScalarValue ScriptScalarStorage::Read(const ScriptPropertyBinding& Binding) const
{
    const auto Bytes = BytesFor(Binding);
    switch (Binding.Type)
    {
    case ScriptPropertyType::Byte: return static_cast<std::uint8_t>(ReadBits(Bytes));
    case ScriptPropertyType::Int: return std::bit_cast<std::int32_t>(ReadBits(Bytes));
    case ScriptPropertyType::Float: return std::bit_cast<float>(ReadBits(Bytes));
    case ScriptPropertyType::Bool: return (ReadBits(Bytes) & Binding.BoolMask) != 0;
    case ScriptPropertyType::Name:
        return FName{std::bit_cast<std::int32_t>(ReadBits(Bytes.first<4>())),
            std::bit_cast<std::int32_t>(ReadBits(Bytes.subspan<4>()))};
    case ScriptPropertyType::Object:
    {
        UObject* Object;
        std::memcpy(&Object, Bytes.data(), sizeof(Object));
        return Object;
    }
    }
    throw std::runtime_error("Unknown retail script scalar property type");
}

void ScriptScalarStorage::Write(const ScriptPropertyBinding& Binding, const ScriptScalarValue& Value)
{
    const auto Destination = BytesFor(Binding);
    switch (Binding.Type)
    {
    case ScriptPropertyType::Byte:
        WriteBits(Destination, std::get<std::uint8_t>(Value));
        break;
    case ScriptPropertyType::Int:
        WriteBits(Destination, std::bit_cast<std::uint32_t>(std::get<std::int32_t>(Value)));
        break;
    case ScriptPropertyType::Float:
        WriteBits(Destination, std::bit_cast<std::uint32_t>(std::get<float>(Value)));
        break;
    case ScriptPropertyType::Name:
    {
        const auto Name = std::get<FName>(Value);
        WriteBits(Destination.first<4>(), std::bit_cast<std::uint32_t>(Name.Index));
        WriteBits(Destination.subspan<4>(), std::bit_cast<std::uint32_t>(Name.Number));
        break;
    }
    case ScriptPropertyType::Object:
    {
        auto* Object = std::get<UObject*>(Value);
        std::memcpy(Destination.data(), &Object, sizeof(Object));
        break;
    }
    case ScriptPropertyType::Bool:
    {
        const auto Prior = ReadBits(Destination);
        const auto Changed = std::get<bool>(Value) ? Prior | Binding.BoolMask : Prior & ~Binding.BoolMask;
        WriteBits(Destination, Changed);
        break;
    }
    }
}
}
