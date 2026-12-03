#pragma once

#include "RetailPackage.h"

#include <optional>

namespace UE3::Core
{
struct PackagePropertyTag
{
    PackageNameRef Name;
    PackageNameRef Type;
    std::int32_t ArrayIndex;
    std::int32_t SerializedValueSize;
    std::optional<PackageNameRef> StructType;
    std::optional<bool> Boolean;
    std::span<const std::byte> Payload;
    std::size_t TagOffset;
    std::size_t PayloadOffset;
};

struct PackagePropertyList
{
    std::vector<PackagePropertyTag> Tags;
    std::size_t SerializedSize;
};

PackagePropertyList ReadRetailPropertyList(const RetailPackage& Package,
    std::span<const std::byte> Input);
}
