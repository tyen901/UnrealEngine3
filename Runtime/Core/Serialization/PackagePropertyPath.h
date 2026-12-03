#pragma once

#include "PackageExportCatalog.h"
#include "PackageScalarProperty.h"

namespace UE3::Core
{
struct PackagePropertyMember
{
    std::u16string_view Name;
    std::int32_t NameNumber = 0;
    std::int32_t ArrayIndex = 0;
    std::optional<std::size_t> DynamicIndex = std::nullopt;
};

namespace Detail
{
struct PackagePropertyListSource
{
    std::size_t Archive;
    std::size_t Export;
    std::size_t SerialOffset;
    const PackagePropertyList& Properties;
    bool SerializingDefaults = false;
};

struct PackageScalarAtValue
{
    std::size_t Archive;
    std::size_t Export;
    std::size_t SerialOffset;
    PackageScalarProperty Value;
};

std::optional<PackageScalarAtValue> FindPackageScalar(std::span<const PackageCatalogSource> Sources,
    const PackageExportCatalog& Catalog, PackageCatalogExport Class,
    std::span<const PackagePropertyListSource> Layers, std::span<const PackagePropertyMember> Path);

std::optional<std::vector<std::optional<PackageScalarAtValue>>> FindPackageArrayScalars(
    std::span<const PackageCatalogSource> Sources, const PackageExportCatalog& Catalog,
    PackageCatalogExport Class, std::span<const PackagePropertyListSource> Layers,
    std::span<const PackagePropertyMember> Path);
}
}
