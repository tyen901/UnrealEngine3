#pragma once

#include "PackagePropertyPath.h"

namespace UE3::Core
{
struct PackageClassDefaultLayer
{
    std::size_t Archive;
    std::size_t ClassExport;
    std::size_t DefaultObjectExport;
    std::int32_t NetIndex;
    PackagePropertyList Properties;
};

struct PackageDefaultScalar
{
    std::size_t Archive;
    std::size_t DefaultObjectExport;
    std::size_t TagOffset;
    PackageScalarProperty Value;
};

namespace Detail
{
std::vector<PackagePropertyListSource> ClassPropertySources(
    std::span<const PackageClassDefaultLayer> Layers, std::size_t AdditionalLayers = 0);
}

class PackageClassDefaults
{
public:
    PackageClassDefaults(std::span<const PackageCatalogSource> Sources,
        const PackageExportCatalog& Catalog) : Sources(Sources), Catalog(Catalog) {}
    PackageClassDefaults(std::span<const PackageCatalogSource>, const PackageExportCatalog&&) = delete;

    // Layers are base-to-derived. Their property payloads borrow the loaded package archives.
    std::vector<PackageClassDefaultLayer> Read(std::size_t Archive, std::size_t ClassExport) const;
    std::optional<PackageDefaultScalar> FindScalar(std::span<const PackageClassDefaultLayer> Layers,
        std::u16string_view Name, std::int32_t NameNumber = 0, std::int32_t ArrayIndex = 0) const;
    std::optional<PackageDefaultScalar> FindScalar(std::span<const PackageClassDefaultLayer> Layers,
        std::span<const PackagePropertyMember> Path) const;

    // Leave DynamicIndex unset at the array to read. Untagged leaves remain empty slots.
    std::optional<std::vector<std::optional<PackageDefaultScalar>>> FindArrayScalars(
        std::span<const PackageClassDefaultLayer> Layers, std::span<const PackagePropertyMember> Path) const;

private:
    std::span<const PackageCatalogSource> Sources;
    const PackageExportCatalog& Catalog;
};
}
