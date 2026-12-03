#include "PackageObjectProperties.h"

#include "UnArcMemory.h"

#include <algorithm>
#include <set>
#include <stdexcept>

namespace UE3::Core
{
namespace
{
constexpr std::uint64_t ClassDefaultObjectFlag = 0x200;
constexpr std::uint64_t ArchetypeObjectFlag = 0x400;
constexpr std::uint64_t HasExecutionStack = 0x0200000000000000;

std::int32_t ReadReference(const RetailPackage& Package, FMemoryReader& Reader)
{
    const auto Reference = Reader.Read<std::int32_t>();
    const auto& Tables = Package.ObjectTables();
    if ((Reference < 0 && -std::int64_t(Reference) > std::int64_t(Tables.Imports.size())) ||
        (Reference > 0 && std::size_t(Reference) > Tables.Exports.size()))
        throw std::runtime_error("Retail object prefix references a missing package object");
    return Reference;
}

PackageObjectStateFrame ReadState(const RetailPackage& Package, FMemoryReader& Reader)
{
    PackageObjectStateFrame State{};
    State.Node = ReadReference(Package, Reader);
    State.StateNode = ReadReference(Package, Reader);
    State.ProbeMask = Reader.Read<std::uint64_t>();
    State.LatentAction = Reader.Read<std::uint32_t>();
    const auto Count = Reader.ReadArrayCount(12);
    State.Stack.reserve(Count);
    for (std::size_t Index = 0; Index < Count; ++Index)
        State.Stack.push_back({ReadReference(Package, Reader), ReadReference(Package, Reader),
            Reader.Read<std::int32_t>()});
    if (State.Node != 0)
        State.CodeOffset = Reader.Read<std::int32_t>();
    return State;
}

PackageComponentPrefix ReadComponent(const RetailPackage& Package, FMemoryReader& Reader,
    bool HasTemplateName)
{
    PackageComponentPrefix Prefix{ReadReference(Package, Reader), std::nullopt};
    if (HasTemplateName)
    {
        Prefix.TemplateName = PackageNameRef{Reader.Read<std::int32_t>(), Reader.Read<std::int32_t>()};
        if (Prefix.TemplateName->Index < 0 || Prefix.TemplateName->Number < 0 ||
            std::size_t(Prefix.TemplateName->Index) >= Package.ObjectTables().Names.size())
            throw std::runtime_error("Invalid retail component template name");
    }
    return Prefix;
}

bool SameExport(PackageCatalogExport A, PackageCatalogExport B)
{
    return A.Archive == B.Archive && A.Export == B.Export;
}

std::vector<Detail::PackagePropertyListSource> ObjectPropertySources(const PackageObjectPropertyLayers& Layers)
{
    auto Tags = Detail::ClassPropertySources(Layers.ClassDefaults, Layers.Objects.size());
    for (const auto& Layer : Layers.Objects)
        Tags.push_back({Layer.Object.Archive, Layer.Object.Export, Layer.TagListOffset, Layer.Properties});
    return Tags;
}
}

bool PackageObjectProperties::IsOwnedByTemplate(PackageCatalogExport Object, std::uint64_t Flags) const
{
    std::set<std::pair<std::size_t, std::size_t>> Visited;
    for (;;)
    {
        if (!Visited.emplace(Object.Archive, Object.Export).second)
            throw std::runtime_error("Cyclic retail template owner");
        const auto& Package = Sources[Object.Archive].Package;
        const auto& Row = Package.ObjectTables().Exports.at(Object.Export);
        if (Row.ObjectFlags & Flags)
            return true;
        if (Row.OuterIndex == 0)
            return false;
        if (Row.OuterIndex < 0 &&
            Catalog.FindImportCandidates(Package, std::size_t(-std::int64_t(Row.OuterIndex) - 1)).RefersToPackage)
            return false;
        Object = Catalog.ResolveExport(Package, Object.Archive, Row.OuterIndex);
    }
}

PackageObjectPropertyLayers PackageObjectProperties::Read(std::size_t Archive, std::size_t Export) const
{
    if (Archive >= Sources.size())
        throw std::runtime_error("Invalid retail archive for placed object");
    const PackageClassDefaults Defaults(Sources, Catalog);
    const auto& Source = Sources[Archive].Package;
    const auto& Row = Source.ObjectTables().Exports.at(Export);
    const auto Class = Catalog.ResolveExport(Source, Archive, Row.ClassIndex);
    PackageObjectPropertyLayers Layers{Defaults.Read(Class.Archive, Class.Export), {}};

    const bool IsComponent = std::ranges::any_of(Layers.ClassDefaults,
        [&](const PackageClassDefaultLayer& Layer)
        {
            const auto& Owner = Sources[Layer.Archive];
            return Owner.Name == u"Core" &&
                Owner.Package.ObjectPath(static_cast<std::int32_t>(Layer.ClassExport + 1)) == u"Component";
        });

    auto Current = Catalog.ResolveExport(Source, Archive, static_cast<std::int32_t>(Export + 1));
    std::set<std::pair<std::size_t, std::size_t>> Visited;
    for (;;)
    {
        if (!Visited.emplace(Current.Archive, Current.Export).second)
            throw std::runtime_error("Cyclic retail object archetype");
        const auto& Package = Sources[Current.Archive].Package;
        const auto& Object = Package.ObjectTables().Exports.at(Current.Export);
        if (!SameExport(Catalog.ResolveExport(Package, Current.Archive, Object.ClassIndex), Class))
            throw std::runtime_error("Retail object archetype uses a different class");

        if (Object.ObjectFlags & ClassDefaultObjectFlag)
        {
            const auto& Cdo = Layers.ClassDefaults.back();
            if (Layers.Objects.empty() || Current.Archive != Cdo.Archive ||
                Current.Export != Cdo.DefaultObjectExport)
                throw std::runtime_error("Unexpected class default object in retail instance chain");
            break;
        }

        const auto Bytes = Package.SerialData(Current.Export);
        FMemoryReader Reader(Bytes, true);
        PackageObjectPropertyLayer Layer{};
        Layer.Object = Current;
        if (Object.ObjectFlags & HasExecutionStack)
            Layer.State = ReadState(Package, Reader);
        if (IsComponent)
        {
            Layer.Component = ReadComponent(Package, Reader,
                IsOwnedByTemplate(Current, ClassDefaultObjectFlag));
            const auto& Component = *Layer.Component;
            const bool NamedTemplate = Component.TemplateName &&
                Package.DisplayName(*Component.TemplateName) != u"None";
            if (Component.TemplateOwnerClass != 0 ||
                (!NamedTemplate && IsOwnedByTemplate(Current, ClassDefaultObjectFlag | ArchetypeObjectFlag)))
                throw std::runtime_error("Retail component requires archetype repair before property restoration");
        }
        Layer.NetIndex = Reader.Read<std::int32_t>();
        Layer.TagListOffset = Bytes.size() - Reader.Remaining();
        const auto TaggedAndNative = Reader.TakeBytes(Reader.Remaining());
        Layer.Properties = ReadRetailPropertyList(Package, TaggedAndNative);
        Layer.NativeTail = TaggedAndNative.subspan(Layer.Properties.SerializedSize);
        Layers.Objects.push_back(std::move(Layer));

        if (Object.ArchetypeIndex == 0)
            break;
        Current = Catalog.ResolveExport(Package, Current.Archive, Object.ArchetypeIndex);
    }
    std::ranges::reverse(Layers.Objects);
    return Layers;
}

std::optional<PackageObjectScalar> PackageObjectProperties::FindScalar(
    const PackageObjectPropertyLayers& Layers, std::u16string_view Name, std::int32_t NameNumber,
    std::int32_t ArrayIndex) const
{
    const PackagePropertyMember Member{Name, NameNumber, ArrayIndex};
    return FindScalar(Layers, std::span(&Member, 1));
}

std::optional<PackageObjectScalar> PackageObjectProperties::FindScalar(
    const PackageObjectPropertyLayers& Layers, std::span<const PackagePropertyMember> Path) const
{
    if (Layers.ClassDefaults.empty())
        return std::nullopt;
    const auto Tags = ObjectPropertySources(Layers);
    const auto& Class = Layers.ClassDefaults.back();
    auto Value = Detail::FindPackageScalar(Sources, Catalog, {Class.Archive, Class.ClassExport, false},
        Tags, Path);
    if (!Value)
        return std::nullopt;
    return PackageObjectScalar{Value->Archive, Value->Export, Value->SerialOffset, std::move(Value->Value)};
}

std::optional<std::vector<std::optional<PackageObjectScalar>>> PackageObjectProperties::FindArrayScalars(
    const PackageObjectPropertyLayers& Layers, std::span<const PackagePropertyMember> Path) const
{
    if (Layers.ClassDefaults.empty())
        return std::nullopt;
    const auto Tags = ObjectPropertySources(Layers);
    const auto& Class = Layers.ClassDefaults.back();
    auto Scalars = Detail::FindPackageArrayScalars(Sources, Catalog, {Class.Archive, Class.ClassExport, false},
        Tags, Path);
    if (!Scalars)
        return std::nullopt;
    std::vector<std::optional<PackageObjectScalar>> Result;
    Result.reserve(Scalars->size());
    for (auto& Scalar : *Scalars)
    {
        if (Scalar)
            Result.push_back(PackageObjectScalar{Scalar->Archive, Scalar->Export, Scalar->SerialOffset,
                std::move(Scalar->Value)});
        else
            Result.push_back(std::nullopt);
    }
    return Result;
}
}
