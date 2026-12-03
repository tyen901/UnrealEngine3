#pragma once

#include "PackagePropertyTags.h"

#include <variant>

namespace UE3::Core
{
struct PackageObjectReference
{
    std::int32_t Index;
};

using PackageScalarProperty = std::variant<bool, std::uint8_t, std::int32_t, float,
    std::u16string, PackageNameRef, PackageObjectReference>;

PackageScalarProperty ReadRetailScalarProperty(const RetailPackage& Package,
    const PackagePropertyTag& Tag);

class FMemoryReader;

namespace Detail
{

PackageScalarProperty ReadRetailScalarItem(const RetailPackage& Package,
    std::u16string_view Type, FMemoryReader& Reader, bool NamedByte);
}
}
