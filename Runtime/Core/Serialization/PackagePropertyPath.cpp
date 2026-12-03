#include "PackagePropertyPath.h"

#include "UnArcMemory.h"
#include "PackageNameComparison.h"
#include "PackageScriptDeclaration.h"
#include "PackageScriptMetadata.h"

#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>

namespace UE3::Core::Detail
{
namespace
{
constexpr std::uint32_t ImmutableStruct = 0x20;
constexpr std::uint64_t NativeProperty = 0x1000;
constexpr std::uint64_t TransientProperty = 0x2000;

bool SameName(const RetailPackage& Package, PackageNameRef Ref, const PackagePropertyMember& Member)
{
    const auto& Spelling = Package.ObjectTables().Names.at(static_cast<std::size_t>(Ref.Index)).Text;
    return Ref.Number == Member.NameNumber &&
        std::ranges::equal(Spelling, Member.Name, {}, FoldPackageNameCharacter, FoldPackageNameCharacter);
}

bool SameExport(PackageCatalogExport A, PackageCatalogExport B)
{
    return A.Archive == B.Archive && A.Export == B.Export;
}

struct ReflectedProperty
{
    PackageCatalogExport Field;
    PackagePropertyDeclaration Declaration;
};

struct ReflectedStruct
{
    PackageCatalogExport Field;
    PackageNameRef Name;
    bool Binary;
};

struct PathStep
{
    PackagePropertyMember Member;
    ReflectedProperty Property;
    std::optional<ReflectedProperty> ArrayInner;
    std::optional<ReflectedStruct> Struct;
    bool WholeArray = false;
};

struct Lookup
{
    std::optional<PackageScalarAtValue> Value;
    bool ReplacesArray = false;
    std::optional<std::vector<std::optional<PackageScalarAtValue>>> ArrayScalars = std::nullopt;
};

struct Source
{
    const RetailPackage& Package;
    std::size_t Archive;
    std::size_t Export;
    bool SerializingDefaults;
};

class PropertyPathReader
{
public:
    PropertyPathReader(std::span<const PackageCatalogSource> Sources, const PackageExportCatalog& Catalog)
        : Sources(Sources), Catalog(Catalog) {}

    std::optional<std::vector<PathStep>> Resolve(PackageCatalogExport Owner,
        std::span<const PackagePropertyMember> Path, bool WholeArray) const;

    Lookup ReadTagged(const Source& Origin, const PackagePropertyList& List, std::size_t SerialOffset,
        std::span<const PathStep> Steps) const;

private:
    template <typename Visitor>
    void VisitFields(PackageCatalogExport Owner, Visitor Visit) const;

    ReflectedProperty ReadDeclaration(PackageCatalogExport Property) const;
    ReflectedProperty ReadArrayInner(const ReflectedProperty& Property, PackageArrayDeclaration Array) const;
    ReflectedStruct ReadStruct(const ReflectedProperty& Property, PackageStructDeclaration Struct) const;
    std::u16string_view TagType(const ReflectedProperty& Property) const;
    std::span<const ReflectedProperty> PackedFields(PackageCatalogExport Struct) const;
    Lookup ReadValue(const Source& Origin, const ReflectedProperty& Property, FMemoryReader& Reader,
        std::size_t SerialEnd, std::span<const PathStep> Steps, bool Select) const;
    Lookup ReadStructMembers(const Source& Origin, ReflectedStruct Struct,
        FMemoryReader& Reader, std::size_t SerialEnd, std::span<const PathStep> Steps) const;
    Lookup ReadArray(const Source& Origin, const ReflectedProperty& Inner, FMemoryReader& Reader,
        std::size_t SerialEnd, std::span<const PathStep> Steps, bool Select) const;

    std::span<const PackageCatalogSource> Sources;
    const PackageExportCatalog& Catalog;
    mutable std::map<std::pair<std::size_t, std::size_t>, std::vector<ReflectedProperty>> PackedStructFields;
};

template <typename Visitor>
void PropertyPathReader::VisitFields(PackageCatalogExport Owner, Visitor Visit) const
{
    std::set<std::pair<std::size_t, std::size_t>> Inheritance;
    for (;;)
    {
        if (!Inheritance.emplace(Owner.Archive, Owner.Export).second)
            throw std::runtime_error("Cyclic retail property declaration inheritance");
        const auto& Package = Sources[Owner.Archive].Package;
        const auto Metadata = ReadRetailScriptMetadata(Package, Owner.Export);
        if (!Metadata)
            throw std::runtime_error("Retail property owner is not a struct");
        const auto& Exports = Package.ObjectTables().Exports;
        std::size_t Remaining = Exports.size();
        for (auto Child = Metadata->Struct.Children; Child != 0;)
        {
            if (Child < 0 || Remaining-- == 0)
                throw std::runtime_error("Invalid retail property owner field chain");
            const auto Export = static_cast<std::size_t>(Child - 1);
            const auto& Row = Exports.at(Export);
            if (Row.OuterIndex != static_cast<std::int32_t>(Owner.Export + 1))
                throw std::runtime_error("Retail property field has the wrong outer");
            const auto Field = ReadRetailScriptDeclaration(Package, Export);
            if (Field)
            {
                if (const auto* Property = std::get_if<PackagePropertyDeclaration>(&Field->Type);
                    Property && Visit(ReflectedProperty{{Owner.Archive, Export, Owner.Forced}, *Property},
                        Package, Row.ObjectName))
                    return;
                Child = Field->Field.Next;
            }
            else
            {
                const auto Struct = ReadRetailScriptMetadata(Package, Export);
                if (!Struct)
                    throw std::runtime_error("Unrecognized retail property owner field");
                Child = Struct->Struct.Field.Next;
            }
        }
        const auto Super = Metadata->Struct.Field.Super;
        if (Super == 0)
            return;
        Owner = Catalog.ResolveExport(Package, Owner.Archive, Super);
    }
}

std::span<const ReflectedProperty> PropertyPathReader::PackedFields(PackageCatalogExport Struct) const
{
    auto [Fields, New] = PackedStructFields.try_emplace({Struct.Archive, Struct.Export});
    if (New)
        VisitFields(Struct, [&](const ReflectedProperty& Field, const RetailPackage&, PackageNameRef)
        {
            Fields->second.push_back(Field);
            return false;
        });
    return Fields->second;
}

ReflectedProperty PropertyPathReader::ReadDeclaration(PackageCatalogExport Property) const
{
    const auto& Package = Sources[Property.Archive].Package;
    const auto Field = ReadRetailScriptDeclaration(Package, Property.Export);
    const auto* Declaration = Field ? std::get_if<PackagePropertyDeclaration>(&Field->Type) : nullptr;
    if (!Declaration)
        throw std::runtime_error("Retail property reference is not a reflected property");
    return {Property, *Declaration};
}

ReflectedProperty PropertyPathReader::ReadArrayInner(const ReflectedProperty& Property,
    PackageArrayDeclaration Array) const
{
    const auto& Package = Sources[Property.Field.Archive].Package;
    return ReadDeclaration(Catalog.ResolveExport(Package, Property.Field.Archive, Array.Inner));
}

ReflectedStruct PropertyPathReader::ReadStruct(const ReflectedProperty& Property,
    PackageStructDeclaration Struct) const
{
    const auto& FieldPackage = Sources[Property.Field.Archive].Package;
    const auto Owner = Catalog.ResolveExport(FieldPackage, Property.Field.Archive, Struct.Struct);
    const auto& Package = Sources[Owner.Archive].Package;
    const auto Metadata = ReadRetailScriptMetadata(Package, Owner.Export);
    const auto* ScriptStruct = Metadata ? std::get_if<PackageScriptStruct>(&Metadata->Type) : nullptr;
    if (!ScriptStruct)
        throw std::runtime_error("Retail struct property does not reference a script struct");
    return {Owner, Package.ObjectTables().Exports.at(Owner.Export).ObjectName,
        (ScriptStruct->StructFlags & ImmutableStruct) != 0};
}

std::u16string_view PropertyPathReader::TagType(const ReflectedProperty& Property) const
{
    const auto& Type = Property.Declaration.Type;
    if (std::holds_alternative<PackageComponentDeclaration>(Type) ||
        std::holds_alternative<PackageClassDeclaration>(Type))
        return u"ObjectProperty";
    return Sources[Property.Field.Archive].Package.ExportClassName(Property.Field.Export);
}

std::optional<std::vector<PathStep>> PropertyPathReader::Resolve(PackageCatalogExport Owner,
    std::span<const PackagePropertyMember> Path, bool WholeArray) const
{
    bool FoundWholeArray = false;
    std::vector<PathStep> Steps;
    Steps.reserve(Path.size());
    for (std::size_t Index = 0; Index < Path.size(); ++Index)
    {
        const auto& Member = Path[Index];
        std::optional<ReflectedProperty> Property;
        VisitFields(Owner, [&](const ReflectedProperty& Field, const RetailPackage& Package, PackageNameRef Name)
        {
            if (!SameName(Package, Name, Member))
                return false;
            Property = Field;
            return true;
        });
        if (!Property || Member.ArrayIndex < 0 || Member.ArrayIndex >= Property->Declaration.ArrayDimension)
            return std::nullopt;

        PathStep Step{Member, *Property, std::nullopt, std::nullopt};
        const auto* Array = std::get_if<PackageArrayDeclaration>(&Property->Declaration.Type);
        if (Array)
        {
            if (!Member.DynamicIndex)
            {
                if (!WholeArray || FoundWholeArray)
                    throw std::runtime_error("Retail property path needs a dynamic array element");
                Step.WholeArray = FoundWholeArray = true;
            }
            Step.ArrayInner = ReadArrayInner(*Property, *Array);
        }
        else if (Member.DynamicIndex)
            throw std::runtime_error("Retail property path indexes a non-array property");

        const auto& Element = Step.ArrayInner ? *Step.ArrayInner : *Property;
        const auto* Struct = std::get_if<PackageStructDeclaration>(&Element.Declaration.Type);
        const bool Last = Index + 1 == Path.size();
        if (std::holds_alternative<PackageArrayDeclaration>(Element.Declaration.Type))
            throw std::runtime_error("Retail scalar path does not select an inner array element");
        if (Last && Struct)
            throw std::runtime_error("Retail scalar path ends at a struct");
        if (!Last)
        {
            if (!Struct)
                throw std::runtime_error("Retail scalar path traverses a non-struct property");
            Step.Struct = ReadStruct(Element, *Struct);
            Owner = Step.Struct->Field;
        }
        Steps.push_back(std::move(Step));
    }
    if (WholeArray && !FoundWholeArray)
        throw std::runtime_error("Retail array path does not select an array");
    return Steps;
}

Lookup PropertyPathReader::ReadStructMembers(const Source& Origin, ReflectedStruct Struct,
    FMemoryReader& Reader, std::size_t SerialEnd, std::span<const PathStep> Steps) const
{
    if (!Struct.Binary)
    {
        const auto Offset = SerialEnd - Reader.Remaining();
        const auto Nested = ReadRetailPropertyList(Origin.Package, Reader.UnreadBytes());
        Reader.TakeBytes(Nested.SerializedSize);
        if (!Steps.empty())
            return ReadTagged(Origin, Nested, Offset, Steps);
        return {};
    }

    Lookup Result;
    for (const auto& Field : PackedFields(Struct.Field))
    {
        const auto Flags = Field.Declaration.Flags;
        if ((Flags & NativeProperty) || ((Flags & TransientProperty) && !Origin.SerializingDefaults))
            continue;
        for (std::int32_t Index = 0; Index < Field.Declaration.ArrayDimension; ++Index)
        {
            const bool Select = !Steps.empty() && SameExport(Field.Field, Steps.front().Property.Field) &&
                Index == Steps.front().Member.ArrayIndex;
            auto Value = ReadValue(Origin, Field, Reader, SerialEnd, Select ? Steps : std::span<const PathStep>(),
                Select);
            if (Select)
                Result = std::move(Value);
        }
    }
    return Result;
}

Lookup PropertyPathReader::ReadArray(const Source& Origin, const ReflectedProperty& Inner,
    FMemoryReader& Reader, std::size_t SerialEnd, std::span<const PathStep> Steps, bool Select) const
{
    const auto Count = Reader.Read<std::int32_t>();
    if (Count < 0)
        throw std::runtime_error("Negative retail dynamic array count");
    Lookup Result{std::nullopt, true};
    const bool Collect = Select && Steps.front().WholeArray;
    if (Collect)
    {
        Result.ArrayScalars.emplace();
        Result.ArrayScalars->reserve(std::min(static_cast<std::size_t>(Count), Reader.Remaining()));
    }
    const auto* Struct = std::get_if<PackageStructDeclaration>(&Inner.Declaration.Type);
    const auto StructType = Struct ? std::optional(ReadStruct(Inner, *Struct)) : std::nullopt;
    for (std::size_t Index = 0; Index < static_cast<std::size_t>(Count); ++Index)
    {
        const bool Selected = Collect || (Select && Index == *Steps.front().Member.DynamicIndex);
        const auto ChildSteps = Selected ? Steps.subspan(1) : std::span<const PathStep>();
        const auto Before = Reader.Remaining();
        Lookup Element;
        if (StructType)
            Element = ReadStructMembers(Origin, *StructType, Reader, SerialEnd, ChildSteps);
        else
            Element = ReadValue(Origin, Inner, Reader, SerialEnd, {}, Selected);
        if (Collect)
            Result.ArrayScalars->push_back(std::move(Element.Value));
        else if (Selected)
        {
            Result.Value = std::move(Element.Value);
            Result.ArrayScalars = std::move(Element.ArrayScalars);
        }
        if (Reader.Remaining() == Before)
        {
            if (Collect && Index + 1 < static_cast<std::size_t>(Count))
                throw std::runtime_error("Retail dynamic array contains elements with no serialized fields");
            break;
        }
    }
    return Result;
}

Lookup PropertyPathReader::ReadValue(const Source& Origin, const ReflectedProperty& Property,
    FMemoryReader& Reader, std::size_t SerialEnd, std::span<const PathStep> Steps, bool Select) const
{
    const auto& Type = Property.Declaration.Type;
    if (const auto* Array = std::get_if<PackageArrayDeclaration>(&Type))
        return ReadArray(Origin, Select ? *Steps.front().ArrayInner : ReadArrayInner(Property, *Array),
            Reader, SerialEnd, Steps, Select);
    if (const auto* Struct = std::get_if<PackageStructDeclaration>(&Type))
        return ReadStructMembers(Origin, Select ? *Steps.front().Struct : ReadStruct(Property, *Struct),
            Reader, SerialEnd,
            Select ? Steps.subspan(1) : std::span<const PathStep>());

    const auto SerialOffset = SerialEnd - Reader.Remaining();
    const auto* Byte = std::get_if<PackageByteDeclaration>(&Type);
    auto Value = ReadRetailScalarItem(Origin.Package, TagType(Property), Reader, Byte && Byte->Enum != 0);
    if (!Select)
        return {};
    return {PackageScalarAtValue{Origin.Archive, Origin.Export, SerialOffset, std::move(Value)}};
}

Lookup PropertyPathReader::ReadTagged(const Source& Origin, const PackagePropertyList& List,
    std::size_t SerialOffset, std::span<const PathStep> Steps) const
{
    const auto& Step = Steps.front();
    const auto ExpectedType = TagType(Step.Property);
    for (auto Tag = List.Tags.rbegin(); Tag != List.Tags.rend(); ++Tag)
    {
        if (Tag->ArrayIndex != Step.Member.ArrayIndex || !SameName(Origin.Package, Tag->Name, Step.Member))
            continue;
        if (!SameName(Origin.Package, Tag->Type, {ExpectedType}))
            throw std::runtime_error("Retail property tag type differs from its declaration");

        if (!Step.ArrayInner && !Step.Struct)
            return {PackageScalarAtValue{Origin.Archive, Origin.Export, SerialOffset + Tag->TagOffset,
                ReadRetailScalarProperty(Origin.Package, *Tag)}};
        if (!Step.ArrayInner)
        {
            const auto& TypePackage = Sources[Step.Struct->Field.Archive].Package;
            const auto Name = Step.Struct->Name;
            if (!Tag->StructType || !SameName(Origin.Package, *Tag->StructType,
                {TypePackage.ObjectTables().Names.at(static_cast<std::size_t>(Name.Index)).Text, Name.Number}))
                throw std::runtime_error("Retail struct property tag type differs from its declaration");
        }

        FMemoryReader Reader(Tag->Payload, true);
        const auto SerialEnd = SerialOffset + Tag->PayloadOffset + Tag->Payload.size();
        auto Value = ReadValue(Origin, Step.Property, Reader, SerialEnd, Steps, true);
        if (Reader.Remaining() != 0)
            throw std::runtime_error("Trailing bytes in retail aggregate");
        if (Value.Value || Value.ReplacesArray)
            return Value;
        // A missing member in a struct delta leaves that member at its inherited value.
    }
    return {};
}

Lookup FindValue(std::span<const PackageCatalogSource> Sources, const PackageExportCatalog& Catalog,
    PackageCatalogExport Class, std::span<const PackagePropertyListSource> Layers,
    std::span<const PackagePropertyMember> Path, bool WholeArray)
{
    if (Path.empty())
        return {};
    const PropertyPathReader Reader(Sources, Catalog);
    const auto Steps = Reader.Resolve(Class, Path, WholeArray);
    if (!Steps)
        return {};

    for (auto Layer = Layers.rbegin(); Layer != Layers.rend(); ++Layer)
    {
        const Source Origin{Sources[Layer->Archive].Package, Layer->Archive, Layer->Export,
            Layer->SerializingDefaults};
        auto Value = Reader.ReadTagged(Origin, Layer->Properties, Layer->SerialOffset, *Steps);
        if (Value.Value || Value.ReplacesArray)
            return Value;
    }
    return {};
}
}

std::optional<PackageScalarAtValue> FindPackageScalar(std::span<const PackageCatalogSource> Sources,
    const PackageExportCatalog& Catalog, PackageCatalogExport Class,
    std::span<const PackagePropertyListSource> Layers, std::span<const PackagePropertyMember> Path)
{
    return FindValue(Sources, Catalog, Class, Layers, Path, false).Value;
}

std::optional<std::vector<std::optional<PackageScalarAtValue>>> FindPackageArrayScalars(
    std::span<const PackageCatalogSource> Sources, const PackageExportCatalog& Catalog,
    PackageCatalogExport Class, std::span<const PackagePropertyListSource> Layers,
    std::span<const PackagePropertyMember> Path)
{
    return FindValue(Sources, Catalog, Class, Layers, Path, true).ArrayScalars;
}
}
