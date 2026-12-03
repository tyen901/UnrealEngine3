#pragma once

#include "PackageObjectTables.h"
#include "RetailLzoDecoder.h"

#include <string_view>

namespace UE3::Core
{
class RetailPackage
{
public:
    explicit RetailPackage(std::span<const std::byte> File, LzoBlockDecoder Decode = DecodeRetailLzoBlock);
    const PackageFileSummary& Summary() const noexcept { return Archive.Summary; }
    const PackageObjectTables& ObjectTables() const noexcept { return Tables; }

    PackageNameRef ObjectName(std::int32_t PackageIndex) const;
    std::u16string_view ExportClassName(std::size_t ExportIndex) const;
    std::u16string DisplayName(PackageNameRef Name) const;
    std::vector<PackageNameRef> ObjectNamePath(std::int32_t PackageIndex) const;
    std::u16string ObjectPath(std::int32_t PackageIndex) const;
    std::span<const std::byte> SerialData(std::size_t ExportIndex) const;
    std::span<const std::int32_t> Dependencies(std::size_t ExportIndex) const;

private:
    PackageArchive Archive;
    PackageObjectTables Tables;
    std::vector<std::vector<std::int32_t>> ExportDependencies;
};
}
