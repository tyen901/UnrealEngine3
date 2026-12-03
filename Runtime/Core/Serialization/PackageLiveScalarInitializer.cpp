#include "PackageLiveScalarInitializer.h"

#include "PackageNameComparison.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace UE3::Core
{
namespace
{
constexpr std::uint64_t NetProperty = 0x20;
constexpr std::uint64_t ExportObjectProperty = 0x8;
constexpr std::uint64_t ComponentProperty = 0x80000;

std::u16string_view NameSpelling(const RetailPackage& Package, PackageNameRef Name)
{
    return Package.ObjectTables().Names.at(static_cast<std::size_t>(Name.Index)).Text;
}

bool MatchesName(const RetailPackage& Package, PackageNameRef Name, PackagePropertyMember Member)
{
    return Name.Number == Member.NameNumber &&
        std::ranges::equal(NameSpelling(Package, Name), Member.Name, {}, Detail::FoldPackageNameCharacter,
            Detail::FoldPackageNameCharacter);
}

const PackagePropertyDeclaration* AsProperty(const PackageScriptField* Field)
{
    const auto* Declaration = Field ? std::get_if<PackageScriptDeclaration>(Field) : nullptr;
    return Declaration ? std::get_if<PackagePropertyDeclaration>(&Declaration->Type) : nullptr;
}

ScriptPropertyType StorageType(const PackagePropertyDeclaration& Property)
{
    if (Property.ArrayDimension == 1)
    {
        const auto& Type = Property.Type;
        if (std::holds_alternative<PackageByteDeclaration>(Type))
            return ScriptPropertyType::Byte;
        if (std::holds_alternative<PackageObjectDeclaration>(Type) ||
            std::holds_alternative<PackageComponentDeclaration>(Type) ||
            std::holds_alternative<PackageClassDeclaration>(Type))
            return ScriptPropertyType::Object;
        if (const auto* Primitive = std::get_if<PackagePrimitiveProperty>(&Type))
        {
            switch (*Primitive)
            {
            case PackagePrimitiveProperty::Bool: return ScriptPropertyType::Bool;
            case PackagePrimitiveProperty::Float: return ScriptPropertyType::Float;
            case PackagePrimitiveProperty::Int: return ScriptPropertyType::Int;
            case PackagePrimitiveProperty::String:
            case PackagePrimitiveProperty::Name: break;
            }
        }
    }
    throw std::runtime_error("Retail property cannot be stored in a scalar script binding");
}

template <typename T>
const T& ReadAs(const PackageScalarProperty& Value)
{
    if (const auto* Expected = std::get_if<T>(&Value))
        return *Expected;
    throw std::runtime_error("Retail scalar value does not match its reflected declaration");
}

bool DerivesFrom(const UClass& Class, const UClass& Base)
{
    for (auto* Current = &Class; Current; Current = Current->GetSuperClass())
        if (Current == &Base)
            return true;
    return false;
}
}

const PackageScriptIndex& PackageLiveScalarInitializer::Fields(std::size_t Archive)
{
    return FieldIndexes.try_emplace(Archive, Sources[Archive].Package).first->second;
}

PackageLiveScalarInitializer::LinkedMember PackageLiveScalarInitializer::ResolveMember(
    std::span<const PackageClassDefaultLayer> Layers, const ScriptPropertyBinding& Binding)
{
    const auto Key = Binding.Member;
    constexpr auto MaxRef = static_cast<std::uint32_t>(std::numeric_limits<PackageExportRef>::max());
    if (Key.DeclaringClass == 0 || Key.DeclaringClass > MaxRef || Key.Property == 0 || Key.Property > MaxRef)
        throw std::runtime_error("Retail scalar binding does not identify a reflected field");

    const auto Class = std::ranges::find_if(Layers, [&](const PackageClassDefaultLayer& Layer)
    {
        return Layer.ClassExport + 1 == Key.DeclaringClass && Sources[Layer.Archive].Name == Key.Package;
    });
    if (Class == Layers.end())
        throw std::runtime_error("Retail script member owner is not in the receiver hierarchy");

    const auto& Owner = Sources[Class->Archive].Package;
    const auto& Index = Fields(Class->Archive);
    const auto Ref = static_cast<PackageExportRef>(Key.Property);
    const auto Children = Index.Children(static_cast<PackageExportRef>(Key.DeclaringClass));
    const auto* Property = AsProperty(Index.FindField(Ref));
    if (!Property || std::ranges::find(Children, Ref) == Children.end())
        throw std::runtime_error("Retail scalar binding does not belong to its declaring class");
    if (StorageType(*Property) != Binding.Type || ((Property->Flags & NetProperty) != 0) != Binding.Networked)
        throw std::runtime_error("Retail scalar binding does not match its reflected type or flags");

    const auto Name = Owner.ObjectName(Ref);
    const PackagePropertyMember Member{NameSpelling(Owner, Name), Name.Number};
    for (auto Layer = Layers.rbegin(); Layer != Layers.rend(); ++Layer)
    {
        const auto& Package = Sources[Layer->Archive].Package;
        const auto& FieldsHere = Fields(Layer->Archive);
        for (const auto Candidate : FieldsHere.Children(static_cast<PackageExportRef>(Layer->ClassExport + 1)))
            if (MatchesName(Package, Package.ObjectName(Candidate), Member) &&
                AsProperty(FieldsHere.FindField(Candidate)))
            {
                if (Layer->Archive == Class->Archive && Candidate == Ref)
                    return {Class->Archive, Member, *Property};
                throw std::runtime_error("Retail property tag identifies a different receiver declaration");
            }
    }
    throw std::runtime_error("Retail scalar field was not found in its linked receiver class");
}

const UClass* PackageLiveScalarInitializer::ResolveClass(std::size_t Archive, std::int32_t Reference) const
{
    const auto Target = Catalog.ResolveExport(Sources[Archive].Package, Archive, Reference);
    const auto* Class = Classes.GetExport(Target.Archive, Target.Export);
    if (!Class)
        throw std::runtime_error("Retail scalar property class is not linked");
    return Class;
}

UObject* PackageLiveScalarInitializer::RelocateObject(std::size_t Archive, std::int32_t Reference) const
{
    if (Reference == 0)
        return nullptr;

    const auto& Package = Sources[Archive].Package;
    if (Reference < 0)
    {
        const auto Import = static_cast<std::size_t>(-std::int64_t(Reference) - 1);
        const auto Candidates = Catalog.FindImportCandidates(Package, Import);
        if (Candidates.RefersToPackage)
        {
            if (Candidates.RootArchive)
                if (auto* Object = LoadedObjects.FindPackage(*Candidates.RootArchive))
                    return Object;
            throw std::runtime_error("Retail scalar property package root is not loaded");
        }
    }

    const auto Target = Catalog.ResolveExport(Package, Archive, Reference);
    if (const auto* Class = Classes.GetExport(Target.Archive, Target.Export))
        return const_cast<UClass*>(Class);
    if (auto* Object = LoadedObjects.FindExport(Target))
        return Object;
    throw std::runtime_error("Retail scalar property object export is not loaded");
}

ScriptScalarValue PackageLiveScalarInitializer::Decode(const LinkedMember& Member, std::size_t Archive,
    const PackageScalarProperty& Value, bool OnReceiverLayer)
{
    const auto& Type = Member.Declaration.Type;
    if (const auto* Primitive = std::get_if<PackagePrimitiveProperty>(&Type))
    {
        switch (*Primitive)
        {
        case PackagePrimitiveProperty::Bool: return ReadAs<bool>(Value);
        case PackagePrimitiveProperty::Int: return ReadAs<std::int32_t>(Value);
        case PackagePrimitiveProperty::Float: return ReadAs<float>(Value);
        case PackagePrimitiveProperty::String:
        case PackagePrimitiveProperty::Name:
            throw std::runtime_error("Retail scalar storage does not hold strings or names");
        }
    }
    if (const auto* Byte = std::get_if<PackageByteDeclaration>(&Type))
    {
        if (Byte->Enum == 0)
            return ReadAs<std::uint8_t>(Value);
        const auto Enum = Catalog.ResolveExport(Sources[Member.Archive].Package, Member.Archive, Byte->Enum);
        const auto* Field = Fields(Enum.Archive).FindField(static_cast<PackageExportRef>(Enum.Export + 1));
        const auto* Declaration = Field ? std::get_if<PackageScriptDeclaration>(Field) : nullptr;
        const auto* Choices = Declaration ? std::get_if<PackageEnumDeclaration>(&Declaration->Type) : nullptr;
        if (!Choices || Choices->Values.empty() ||
            Choices->Values.size() > std::size_t(std::numeric_limits<std::uint8_t>::max()) + 1)
            throw std::runtime_error("Retail byte binding has no valid enum declaration");
        const auto& EnumPackage = Sources[Enum.Archive].Package;
        const auto& DataPackage = Sources[Archive].Package;
        const auto Name = ReadAs<PackageNameRef>(Value);
        const PackagePropertyMember Match{NameSpelling(DataPackage, Name), Name.Number};
        const auto Found = std::ranges::find_if(Choices->Values,
            [&](PackageNameRef ValueName) { return MatchesName(EnumPackage, ValueName, Match); });
        if (Found != Choices->Values.end())
            return static_cast<std::uint8_t>(Found - Choices->Values.begin());
        if (Match.Name == u"None" && Match.NameNumber == 0)
            return static_cast<std::uint8_t>(Choices->Values.size() - 1);
        throw std::runtime_error("Retail scalar property enum name is not in its declaration");
    }

    const auto Reference = ReadAs<PackageObjectReference>(Value).Index;
    if (Reference == 0)
        return static_cast<UObject*>(nullptr);
    if (!OnReceiverLayer &&
        ((Member.Declaration.Flags & (ExportObjectProperty | ComponentProperty)) ||
            std::holds_alternative<PackageComponentDeclaration>(Type)))
        throw std::runtime_error("Inherited retail object property needs template instancing");

    auto* Object = RelocateObject(Archive, Reference);
    if (const auto* Class = std::get_if<PackageClassDeclaration>(&Type))
    {
        const auto* ValueClass = dynamic_cast<const UClass*>(Object);
        if (!ValueClass || !DerivesFrom(*ValueClass, *ResolveClass(Member.Archive, Class->MetaClass)))
            throw std::runtime_error("Retail scalar class value does not derive from its meta-class");
        return Object;
    }
    const auto* ObjectType = std::get_if<PackageObjectDeclaration>(&Type);
    const auto* Component = std::get_if<PackageComponentDeclaration>(&Type);
    const auto Class = ObjectType ? ObjectType->Class : Component->Class;
    if (!Object->IsA(ResolveClass(Member.Archive, Class)))
        throw std::runtime_error("Retail scalar object value does not match its declared class");
    return Object;
}

template <typename ReadScalar, typename OnReceiverLayer>
std::size_t PackageLiveScalarInitializer::Apply(UObject& Receiver, ScriptScalarStorage& Storage,
    std::span<const ScriptMemberKey> Members, std::span<const PackageClassDefaultLayer> Layers,
    ReadScalar Read, OnReceiverLayer IsReceiverLayer)
{
    const auto& Class = Layers.back();
    const auto* LinkedClass = Classes.GetExport(Class.Archive, Class.ClassExport);
    if (!LinkedClass || Receiver.GetClass() != LinkedClass)
        throw std::runtime_error("Retail property stream does not belong to the live receiver class");

    struct Write
    {
        const ScriptPropertyBinding& Destination;
        ScriptScalarValue Value;
    };
    std::vector<Write> Writes;
    Writes.reserve(Members.size());
    for (const auto Key : Members)
    {
        const auto& Binding = Storage.Resolve(Key);
        const auto Member = ResolveMember(Layers, Binding);
        if (const auto Scalar = Read(Member.Name))
            Writes.push_back({Binding, Decode(Member, Scalar->Archive, Scalar->Value, IsReceiverLayer(*Scalar))});
    }
    for (const auto& Entry : Writes)
        Storage.Write(Entry.Destination, Entry.Value);
    return Writes.size();
}

std::size_t PackageLiveScalarInitializer::ApplyClassDefaults(UObject& Receiver, ScriptScalarStorage& Storage,
    std::span<const ScriptMemberKey> Members, std::size_t Archive, std::size_t ClassExport)
{
    const PackageClassDefaults Defaults(Sources, Catalog);
    const auto Layers = Defaults.Read(Archive, ClassExport);
    return Apply(Receiver, Storage, Members, Layers,
        [&](PackagePropertyMember Member)
        {
            return Defaults.FindScalar(Layers, Member.Name, Member.NameNumber);
        },
        [&](const PackageDefaultScalar& Scalar)
        {
            return Scalar.Archive == Layers.back().Archive &&
                Scalar.DefaultObjectExport == Layers.back().DefaultObjectExport;
        });
}

std::size_t PackageLiveScalarInitializer::ApplyObject(UObject& Receiver, ScriptScalarStorage& Storage,
    std::span<const ScriptMemberKey> Members, std::size_t Archive, std::size_t Export)
{
    const PackageObjectProperties Properties(Sources, Catalog);
    const auto Layers = Properties.Read(Archive, Export);
    return Apply(Receiver, Storage, Members, Layers.ClassDefaults,
        [&](PackagePropertyMember Member)
        {
            return Properties.FindScalar(Layers, Member.Name, Member.NameNumber);
        },
        [=](const PackageObjectScalar& Scalar)
        {
            return Scalar.Archive == Archive && Scalar.Export == Export;
        });
}
}
