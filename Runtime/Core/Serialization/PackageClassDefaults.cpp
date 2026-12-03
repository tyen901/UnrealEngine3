#include "PackageClassDefaults.h"

#include "UnArcMemory.h"
#include "PackageScriptMetadata.h"

#include <algorithm>
#include <set>
#include <stdexcept>

namespace UE3::Core
{
namespace
{
constexpr std::uint64_t ClassDefaultObjectFlag = 0x200;
}

std::vector<PackageClassDefaultLayer> PackageClassDefaults::Read(std::size_t Archive,
    std::size_t ClassExport) const
{
    std::vector<PackageClassDefaultLayer> Layers;
    std::set<std::pair<std::size_t, std::size_t>> Visited;
    std::optional<PackageCatalogExport> Archetype;
    for (;;)
    {
        if (Archive >= Sources.size() || !Visited.emplace(Archive, ClassExport).second)
            throw std::runtime_error("Invalid or cyclic retail default object chain");
        const auto& Package = Sources[Archive].Package;
        const auto& Exports = Package.ObjectTables().Exports;
        const auto& ClassRow = Exports.at(ClassExport);
        const auto Metadata = ReadRetailScriptMetadata(Package, ClassExport);
        const auto* Class = Metadata ? std::get_if<PackageClass>(&Metadata->Type) : nullptr;
        if (!Class || Class->ClassDefaultObject <= 0 || Metadata->Struct.Field.Super != ClassRow.SuperIndex)
            throw std::runtime_error("Invalid retail class default object metadata");

        const auto DefaultObject = static_cast<std::size_t>(Class->ClassDefaultObject - 1);
        const auto& ObjectRow = Exports.at(DefaultObject);
        if ((ObjectRow.ObjectFlags & ClassDefaultObjectFlag) == 0 || ObjectRow.ClassIndex <= 0 ||
            static_cast<std::size_t>(ObjectRow.ClassIndex - 1) != ClassExport)
            throw std::runtime_error("Retail default object export does not belong to its class");
        if (Archetype && (Archetype->Archive != Archive || Archetype->Export != DefaultObject))
            throw std::runtime_error("Retail default object archetype disagrees with its superclass");

        const auto Bytes = Package.SerialData(DefaultObject);
        FMemoryReader Reader(Bytes, true);
        const auto NetIndex = Reader.Read<std::int32_t>();
        const auto Tags = Reader.TakeBytes(Reader.Remaining());
        auto Properties = ReadRetailPropertyList(Package, Tags);
        if (Properties.SerializedSize != Tags.size())
            throw std::runtime_error("Retail default object has bytes after its tagged properties");
        Layers.push_back({Archive, ClassExport, DefaultObject, NetIndex, std::move(Properties)});

        if ((ClassRow.SuperIndex == 0) != (ObjectRow.ArchetypeIndex == 0))
            throw std::runtime_error("Retail class and default object have different inheritance roots");
        if (ClassRow.SuperIndex == 0)
            break;

        Archetype = Catalog.ResolveExport(Package, Archive, ObjectRow.ArchetypeIndex);
        const auto Super = Catalog.ResolveExport(Package, Archive, ClassRow.SuperIndex);
        Archive = Super.Archive;
        ClassExport = Super.Export;
    }
    std::ranges::reverse(Layers);
    return Layers;
}

std::vector<Detail::PackagePropertyListSource> Detail::ClassPropertySources(
    std::span<const PackageClassDefaultLayer> Layers, std::size_t AdditionalLayers)
{
    std::vector<PackagePropertyListSource> Tags;
    Tags.reserve(Layers.size() + AdditionalLayers);
    for (const auto& Layer : Layers)
        Tags.push_back({Layer.Archive, Layer.DefaultObjectExport, sizeof(std::int32_t), Layer.Properties, true});
    return Tags;
}

std::optional<PackageDefaultScalar> PackageClassDefaults::FindScalar(
    std::span<const PackageClassDefaultLayer> Layers, std::u16string_view Name,
    std::int32_t NameNumber, std::int32_t ArrayIndex) const
{
    const PackagePropertyMember Member{Name, NameNumber, ArrayIndex};
    return FindScalar(Layers, std::span(&Member, 1));
}

std::optional<PackageDefaultScalar> PackageClassDefaults::FindScalar(
    std::span<const PackageClassDefaultLayer> Layers, std::span<const PackagePropertyMember> Path) const
{
    if (Layers.empty())
        return std::nullopt;
    const auto Tags = Detail::ClassPropertySources(Layers);
    const auto& Class = Layers.back();
    auto Value = Detail::FindPackageScalar(Sources, Catalog, {Class.Archive, Class.ClassExport, false},
        Tags, Path);
    if (!Value)
        return std::nullopt;
    return PackageDefaultScalar{Value->Archive, Value->Export, Value->SerialOffset - sizeof(std::int32_t),
        std::move(Value->Value)};
}

std::optional<std::vector<std::optional<PackageDefaultScalar>>> PackageClassDefaults::FindArrayScalars(
    std::span<const PackageClassDefaultLayer> Layers, std::span<const PackagePropertyMember> Path) const
{
    if (Layers.empty())
        return std::nullopt;
    const auto Tags = Detail::ClassPropertySources(Layers);
    const auto& Class = Layers.back();
    auto Scalars = Detail::FindPackageArrayScalars(Sources, Catalog, {Class.Archive, Class.ClassExport, false},
        Tags, Path);
    if (!Scalars)
        return std::nullopt;
    std::vector<std::optional<PackageDefaultScalar>> Result;
    Result.reserve(Scalars->size());
    for (auto& Scalar : *Scalars)
    {
        if (Scalar)
            Result.push_back(PackageDefaultScalar{Scalar->Archive, Scalar->Export,
                Scalar->SerialOffset - sizeof(std::int32_t), std::move(Scalar->Value)});
        else
            Result.push_back(std::nullopt);
    }
    return Result;
}
}
