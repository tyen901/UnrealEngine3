#include "PackageExportCatalog.h"

#include "PackageNameComparison.h"

#include <stdexcept>
#include <limits>

namespace UE3::Core
{
namespace
{
constexpr std::uint32_t ForcedExportFlag = 1;

bool IsForced(const PackageObjectExport& Export)
{
    return (Export.ExportFlags & ForcedExportFlag) != 0;
}
}

PackageExportCatalog::Name PackageExportCatalog::MakeName(std::u16string_view Text, std::int32_t Number)
{
    Name Result{std::u16string(Text), Number};
    for (auto& C : Result.Spelling)
        C = Detail::FoldPackageNameCharacter(C);
    return Result;
}

PackageExportCatalog::Name PackageExportCatalog::MakeName(const RetailPackage& Package, PackageNameRef Ref)
{
    return MakeName(Package.ObjectTables().Names.at(static_cast<std::size_t>(Ref.Index)).Text,
        Ref.Number);
}

std::vector<PackageExportCatalog::Name> PackageExportCatalog::MakePath(const RetailPackage& Package,
    std::int32_t Ref)
{
    const auto Path = Package.ObjectNamePath(Ref);
    std::vector<Name> Result;
    Result.reserve(Path.size());
    for (const auto Segment : Path)
        Result.push_back(MakeName(Package, Segment));
    return Result;
}

std::pair<PackageExportCatalog::Name, PackageExportCatalog::Name> PackageExportCatalog::ClassIdentity(
    const RetailPackage& Package, const Name& ArchiveName, std::int32_t ClassIndex)
{
    if (ClassIndex == 0)
        return {MakeName(u"Core"), MakeName(u"Class")};
    auto Path = MakePath(Package, ClassIndex);
    if (ClassIndex > 0 && !IsForced(Package.ObjectTables().Exports.at(static_cast<std::size_t>(ClassIndex - 1))))
        return {ArchiveName, std::move(Path.back())};
    if (Path.size() < 2)
        throw std::runtime_error("Retail class has no outer package");
    return {std::move(Path.front()), std::move(Path.back())};
}

PackageExportCatalog::PackageExportCatalog(std::span<const PackageCatalogSource> Sources)
{
    for (std::size_t Archive = 0; Archive < Sources.size(); ++Archive)
    {
        const auto& Source = Sources[Archive];
        const auto ArchiveName = MakeName(Source.Name);
        if (ArchiveName.Spelling.empty() || !Archives.emplace(ArchiveName, Archive).second)
            throw std::runtime_error("Invalid or duplicate retail archive name");

        const auto& Rows = Source.Package.ObjectTables().Exports;
        if (Rows.size() > static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()))
            throw std::runtime_error("Too many exports for retail package references");
        for (std::size_t Index = 0; Index < Rows.size(); ++Index)
        {
            const auto& Row = Rows[Index];
            const bool Forced = IsForced(Row);
            auto Path = MakePath(Source.Package, static_cast<std::int32_t>(Index + 1));
            if (!Forced)
                Path.insert(Path.begin(), ArchiveName);
            auto [ClassPackage, ClassName] = ClassIdentity(Source.Package, ArchiveName, Row.ClassIndex);
            Exports[{std::move(Path), std::move(ClassPackage), std::move(ClassName)}]
                .push_back({Archive, Index, Forced});
        }
    }
}

PackageImportCandidates PackageExportCatalog::FindImportCandidates(const RetailPackage& Source,
    std::size_t ImportIndex) const
{
    const auto& Import = Source.ObjectTables().Imports.at(ImportIndex);
    if (ImportIndex >= static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()))
        throw std::runtime_error("Too many imports for retail package references");
    auto Path = MakePath(Source, -static_cast<std::int32_t>(ImportIndex + 1));
    const auto Root = Archives.find(Path.front());
    const auto ClassPackage = MakeName(Source, Import.ClassPackage);
    const auto ClassName = MakeName(Source, Import.ClassName);
    const bool IsPackage = ClassPackage == MakeName(u"Core") && ClassName == MakeName(u"Package")
        && Path.size() == 1;
    const auto Found = Exports.find({std::move(Path), ClassPackage, ClassName});
    return {IsPackage,
        Root == Archives.end() ? std::nullopt : std::optional(Root->second),
        Found == Exports.end() ? std::span<const PackageCatalogExport>() : std::span(Found->second)};
}

PackageCatalogExport PackageExportCatalog::ResolveExport(const RetailPackage& Source,
    std::size_t SourceArchive, std::int32_t Reference) const
{
    if (Reference == 0)
        throw std::runtime_error("Null retail package reference does not identify an export");
    if (Reference > 0)
    {
        const auto Export = static_cast<std::size_t>(Reference - 1);
        const auto& Row = Source.ObjectTables().Exports.at(Export);
        return {SourceArchive, Export, IsForced(Row)};
    }
    const auto Candidates = FindImportCandidates(Source, static_cast<std::size_t>(-std::int64_t(Reference) - 1));
    if (Candidates.RefersToPackage || Candidates.Exports.size() != 1)
        throw std::runtime_error("Retail package import does not identify one export");
    return Candidates.Exports.front();
}
}
