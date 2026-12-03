#pragma once

#include "RetailPackage.h"

#include <compare>
#include <map>
#include <optional>

namespace UE3::Core
{
struct PackageCatalogSource
{
    std::u16string_view Name;
    const RetailPackage& Package;
};

struct PackageCatalogExport
{
    std::size_t Archive;
    std::size_t Export;
    bool Forced;
};

struct PackageImportCandidates
{
    bool RefersToPackage;
    std::optional<std::size_t> RootArchive;
    std::span<const PackageCatalogExport> Exports;
};

class PackageExportCatalog
{
public:
    explicit PackageExportCatalog(std::span<const PackageCatalogSource> Sources);
    PackageImportCandidates FindImportCandidates(const RetailPackage& Source,
        std::size_t ImportIndex) const;

    PackageCatalogExport ResolveExport(const RetailPackage& Source,
        std::size_t SourceArchive, std::int32_t Reference) const;

private:
    struct Name
    {
        std::u16string Spelling;
        std::int32_t Number;

        auto operator<=>(const Name&) const = default;
    };

    struct Identity
    {
        std::vector<Name> Path;
        Name ClassPackage;
        Name ClassName;

        auto operator<=>(const Identity&) const = default;
    };

    static Name MakeName(std::u16string_view Text, std::int32_t Number = 0);
    static Name MakeName(const RetailPackage& Package, PackageNameRef Ref);
    static std::vector<Name> MakePath(const RetailPackage& Package, std::int32_t Ref);
    static std::pair<Name, Name> ClassIdentity(const RetailPackage& Package,
        const Name& ArchiveName, std::int32_t ClassIndex);

    std::map<Name, std::size_t> Archives;
    std::map<Identity, std::vector<PackageCatalogExport>> Exports;
};
}
