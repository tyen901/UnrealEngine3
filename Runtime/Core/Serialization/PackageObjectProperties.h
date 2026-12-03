#pragma once

#include "PackageClassDefaults.h"

namespace UE3::Core
{
struct PackagePushedState
{
    std::int32_t State;
    std::int32_t Node;
    std::int32_t CodeOffset;
};

struct PackageObjectStateFrame
{
    std::int32_t Node;
    std::int32_t StateNode;
    std::uint64_t ProbeMask;
    std::uint32_t LatentAction;
    std::vector<PackagePushedState> Stack;
    std::optional<std::int32_t> CodeOffset;
};

struct PackageComponentPrefix
{
    std::int32_t TemplateOwnerClass;
    std::optional<PackageNameRef> TemplateName;
};

struct PackageObjectPropertyLayer
{
    PackageCatalogExport Object;
    std::optional<PackageObjectStateFrame> State;
    std::optional<PackageComponentPrefix> Component;
    std::int32_t NetIndex;
    std::size_t TagListOffset;
    PackagePropertyList Properties;
    std::span<const std::byte> NativeTail;
};

struct PackageObjectPropertyLayers
{
    std::vector<PackageClassDefaultLayer> ClassDefaults;
    std::vector<PackageObjectPropertyLayer> Objects;
};

struct PackageObjectScalar
{
    std::size_t Archive;
    std::size_t Export;
    std::size_t SerialOffset;
    PackageScalarProperty Value;
};

class PackageObjectProperties
{
public:
    PackageObjectProperties(std::span<const PackageCatalogSource> Sources,
        const PackageExportCatalog& Catalog) : Sources(Sources), Catalog(Catalog) {}
    PackageObjectProperties(std::span<const PackageCatalogSource>, const PackageExportCatalog&&) = delete;

    // Layers are ordered from the class roots through archetypes to the requested export.
    PackageObjectPropertyLayers Read(std::size_t Archive, std::size_t Export) const;

    std::optional<PackageObjectScalar> FindScalar(const PackageObjectPropertyLayers& Layers,
        std::u16string_view Name, std::int32_t NameNumber = 0, std::int32_t ArrayIndex = 0) const;
    std::optional<PackageObjectScalar> FindScalar(const PackageObjectPropertyLayers& Layers,
        std::span<const PackagePropertyMember> Path) const;

    // Leave DynamicIndex unset at the array to read. Untagged leaves remain empty slots.
    std::optional<std::vector<std::optional<PackageObjectScalar>>> FindArrayScalars(
        const PackageObjectPropertyLayers& Layers, std::span<const PackagePropertyMember> Path) const;

private:
    bool IsOwnedByTemplate(PackageCatalogExport Object, std::uint64_t Flags) const;

    std::span<const PackageCatalogSource> Sources;
    const PackageExportCatalog& Catalog;
};
}
