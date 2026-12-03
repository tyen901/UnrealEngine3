#pragma once

#include "UnArcMemory.h"
#include "PackageField.h"
#include "RetailPackage.h"

#include <stdexcept>

namespace UE3::Core::Detail
{
inline PackageNameRef ReadFieldName(const RetailPackage& Package, FMemoryReader& Reader)
{
    const PackageNameRef Ref{Reader.Read<std::int32_t>(), Reader.Read<std::int32_t>()};
    if (Ref.Index < 0 || static_cast<std::size_t>(Ref.Index) >= Package.ObjectTables().Names.size()
        || Ref.Number < 0)
        throw std::runtime_error("Invalid name reference in retail script metadata");
    return Ref;
}

inline PackageField ReadField(const RetailPackage& Package, FMemoryReader& Reader, bool HasNoneTag)
{
    if (HasNoneTag)
    {
        const auto Name = ReadFieldName(Package, Reader);
        if (Name.Number != 0 ||
            Package.ObjectTables().Names[static_cast<std::size_t>(Name.Index)].Text != u"None")
            throw std::runtime_error("Expected None before retail script fields");
    }
    return {Reader.Read<std::int32_t>(), Reader.Read<std::int32_t>()};
}
}
