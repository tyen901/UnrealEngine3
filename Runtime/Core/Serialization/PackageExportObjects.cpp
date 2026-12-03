#include "PackageExportObjects.h"

#include "UnArcMemory.h"
#include "UnConfig.h"

#include <algorithm>
#include <stdexcept>

namespace UE3::Core
{
namespace
{
constexpr std::uint64_t ClassDefaultFlag = 0x200;
constexpr std::uint64_t HasStackFlag = 0x0200000000000000ull;
constexpr std::uint64_t LoadFlags = 0x067f012500080700ull;
constexpr std::uint64_t LoadForClient = 0x0001000000000000ull;
constexpr std::uint64_t LoadForServer = 0x0002000000000000ull;
constexpr std::uint64_t LoadForEditor = 0x0004000000000000ull;
constexpr std::uint64_t NativeDefaultFlags = 0x0000020400000200ull;
constexpr std::uint32_t ForcedExportFlag = 1;
constexpr std::uint32_t ServerSideOnlyPackage = 4;
constexpr std::uint32_t NativeClassFlag = 0x80;
constexpr std::uint64_t NativeProperty = 0x1000;
constexpr std::uint32_t ConfigClass = 0x4;
constexpr std::uint64_t ConfigProperty = 0x4000;
constexpr std::uint64_t GlobalConfigProperty = 0x40000;
constexpr std::uint64_t ExportObjectProperty = 0x8;
constexpr std::uint64_t ComponentProperty = 0x80000;
constexpr std::uint64_t NetProperty = 0x20;
constexpr std::int32_t NoNetIndex = -1;

class LinkedPackage final : public UObject
{
public:
    LinkedPackage(FName Name, UObject* Outer, const UClass& Class, std::uint64_t Flags)
        : UObject(Name, Outer, &Class, Flags) {}
};

class LinkedScriptObject final : public UObject
{
public:
    LinkedScriptObject(FName Name, UObject* Outer, const UClass& Class, std::uint64_t Flags,
        std::size_t Bytes, std::span<const ScriptPropertyBinding> Fields)
        : UObject(Name, Outer, &Class, Flags), Data(Bytes), Fields(Fields) {}
    ScriptScalarStorage Storage() { return {Data, Fields}; }
    std::span<const ScriptPropertyBinding> Bindings() const { return Fields; }

private:
    std::vector<std::byte> Data;
    std::span<const ScriptPropertyBinding> Fields;
};

ScriptPropertyType ScalarType(const PackagePropertyDeclaration& Declaration)
{
    if (Declaration.ArrayDimension == 1)
    {
        const auto& Type = Declaration.Type;
        if (std::holds_alternative<PackageByteDeclaration>(Type))
            return ScriptPropertyType::Byte;
        if (std::holds_alternative<PackageClassDeclaration>(Type) ||
            std::holds_alternative<PackageObjectDeclaration>(Type) ||
            std::holds_alternative<PackageComponentDeclaration>(Type))
            return ScriptPropertyType::Object;
        if (const auto* Primitive = std::get_if<PackagePrimitiveProperty>(&Type))
        {
            switch (*Primitive)
            {
            case PackagePrimitiveProperty::Bool: return ScriptPropertyType::Bool;
            case PackagePrimitiveProperty::Int: return ScriptPropertyType::Int;
            case PackagePrimitiveProperty::Float: return ScriptPropertyType::Float;
            case PackagePrimitiveProperty::Name:
            case PackagePrimitiveProperty::String: break;
            }
        }
    }
    throw std::runtime_error("Retail script export requires an unimplemented property layout");
}

std::size_t FieldWidth(ScriptPropertyType Type)
{
    switch (Type)
    {
    case ScriptPropertyType::Object: return sizeof(UObject*);
    case ScriptPropertyType::Byte: return sizeof(std::uint8_t);
    case ScriptPropertyType::Bool:
    case ScriptPropertyType::Float:
    case ScriptPropertyType::Int: return sizeof(std::uint32_t);
    }
    throw std::runtime_error("Invalid script property storage type");
}

void SetGenerations(PackageNetInfo& Info, std::span<const std::int32_t> Counts, bool Replace)
{
    if (Info.Flags & ServerSideOnlyPackage)
        return;
    if (Counts.empty())
    {
        if (!Replace)
            Info.Flags |= ServerSideOnlyPackage;
        return;
    }
    if (std::ranges::any_of(Counts, [](std::int32_t Count) { return Count < 0; }))
        throw std::runtime_error("Invalid retail package net generations");
    if (Replace || Info.GenerationCounts.empty())
        Info.GenerationCounts.assign(Counts.begin(), Counts.end());
    const auto Capacity = static_cast<std::size_t>(Counts.back());
    if (Info.NetObjects.size() < Capacity)
        Info.NetObjects.resize(Capacity);
}

const PackagePropertyDeclaration* AsProperty(const PackageScriptField* Field)
{
    const auto* Decl = Field ? std::get_if<PackageScriptDeclaration>(Field) : nullptr;
    return Decl ? std::get_if<PackagePropertyDeclaration>(&Decl->Type) : nullptr;
}

class CreateScope
{
public:
    explicit CreateScope(bool& Active) : Active(Active)
    {
        if (Active)
            throw std::runtime_error("Cyclic retail export construction before identity publication");
        Active = true;
    }
    ~CreateScope() { Active = false; }

private:
    bool& Active;
};
}

PackageExportObjects::PackageExportObjects(NamePool& Names, NameLoadContext Context,
    std::span<const PackageCatalogSource> Sources, const PackageExportCatalog& Catalog,
    PackageClassObjects& Classes, std::span<const PackageClassConfigSource> Configs)
    : Names(Names), Sources(Sources), Catalog(Catalog), Classes(Classes), Configs(Configs),
      ObjectClass(Classes.FindTopLevelClass(Names.Make(u"Core"), Names.Make(u"Object"))),
      PackageClass(Classes.FindTopLevelClass(Names.Make(u"Core"), Names.Make(u"Package"))),
      ContextFlags((Context.Client ? LoadForClient : 0) | (Context.Server ? LoadForServer : 0) |
          (Context.Editor ? LoadForEditor : 0)),
      References(*this), Scalars(Sources, Catalog, Classes, References)
{
    if (!ObjectClass || !PackageClass)
        throw std::runtime_error("Retail export construction requires Core.Object and Core.Package");

    Archives.reserve(Sources.size());
    for (std::size_t Index = 0; Index < Sources.size(); ++Index)
    {
        const auto& Package = Sources[Index].Package;
        const auto& Tables = Package.ObjectTables();
        Archives.push_back({LinkerNameMap(Names, Tables.Names, Context),
            std::vector<Record>(Tables.Exports.size())});
        auto& Info = PackageNetwork[&Classes.GetPackageRoot(Index)];
        Info.Guid = Package.Summary().Guid;
        Info.Flags = Package.Summary().PackageFlags;
        std::vector<std::int32_t> Rows;
        Rows.reserve(Package.Summary().Generations.size());
        for (const auto& Generation : Package.Summary().Generations)
            Rows.push_back(Generation.NetObjectCount);
        SetGenerations(Info, Rows, true);
    }
}

PackageExportObjects::~PackageExportObjects()
{
    while (!Owned.empty())
    {
        Classes.GetObjectHash().UnhashObject(*Owned.back());
        Owned.pop_back();
    }
}

UObject* PackageExportObjects::Own(std::unique_ptr<UObject> Object, std::optional<ExportId> Export)
{
    auto* Result = Object.get();
    Owned.push_back(std::move(Object));
    try
    {
        if (Export)
            ExportForObject.emplace(Result, *Export);
    }
    catch (...)
    {
        Owned.pop_back();
        throw;
    }
    Classes.GetObjectHash().HashObject(*Result);
    return Result;
}

const PackageObjectExport& PackageExportObjects::Table(ExportId Id) const
{
    return Sources[Id.Archive].Package.ObjectTables().Exports.at(Id.Index);
}

UObject* PackageExportObjects::FindPackage(std::size_t Archive) const
{
    return &Classes.GetPackageRoot(Archive);
}

UObject* PackageExportObjects::LoadReferences::FindPackage(std::size_t Archive) const
{
    return Owner.FindPackage(Archive);
}

UObject* PackageExportObjects::LoadReferences::FindExport(PackageCatalogExport Export) const
{
    return Owner.CreateExport(Export.Archive, Export.Export);
}

UObject* PackageExportObjects::FindExport(PackageCatalogExport Export) const
{
    if (const auto* Class = Classes.GetExport(Export.Archive, Export.Export))
        return const_cast<UClass*>(Class);
    return Archives.at(Export.Archive).Records.at(Export.Export).Object;
}

const UClass* PackageExportObjects::ResolveClass(std::size_t Archive, std::int32_t Index) const
{
    if (Index < 0)
    {
        const auto& Package = Sources[Archive].Package;
        const auto Import = static_cast<std::size_t>(-std::int64_t(Index) - 1);
        const auto Candidates = Catalog.FindImportCandidates(Package, Import);
        if (Candidates.Exports.empty() && !Candidates.RefersToPackage)
        {
            const auto Path = Package.ObjectNamePath(Index);
            if (Path.size() == 2)
                return Classes.FindTopLevelClass(Archives[Archive].Names.Resolve(Path[0]),
                    Archives[Archive].Names.Resolve(Path[1]));
        }
    }
    const auto Id = Catalog.ResolveExport(Sources[Archive].Package, Archive, Index);
    return Classes.GetExport(Id.Archive, Id.Export);
}

UObject* PackageExportObjects::IndexToObject(std::size_t Archive, std::int32_t Index)
{
    if (Index == 0)
        return nullptr;
    const auto& Package = Sources[Archive].Package;
    if (Index < 0)
    {
        const auto Import = static_cast<std::size_t>(-std::int64_t(Index) - 1);
        const auto Candidates = Catalog.FindImportCandidates(Package, Import);
        if (Candidates.RefersToPackage && Candidates.RootArchive)
            return FindPackage(*Candidates.RootArchive);
    }
    const auto Id = Catalog.ResolveExport(Package, Archive, Index);
    return CreateExport(Id.Archive, Id.Export);
}

UObject* PackageExportObjects::CreatePackageExport(ExportId Id, FName Name)
{
    auto& Hash = Classes.GetObjectHash();
    auto* Package = Hash.StaticFindObjectFastInternal(PackageClass, nullptr, Name, true, false, 0);
    if (!Package)
        Package = Own(std::make_unique<LinkedPackage>(Name, nullptr, *PackageClass, 0));
    auto& Info = PackageNetwork[Package];
    const auto& Export = Table(Id);
    Info.Guid = Export.PackageGuid;
    auto* Root = FindPackage(Id.Archive);
    if (Root != Package)
    {
        Info.ForcedBasePackage = Root->GetFName();
        Info.Flags = Export.PackageFlags;
    }
    SetGenerations(Info, Export.GenerationNetObjectCounts, false);
    auto& Record = Entry(Id);
    Record.Object = Package;
    Record.State = PreloadState::Loaded;
    return Package;
}

UObject* PackageExportObjects::PackageDefaults()
{
    if (DefaultPackage)
        return DefaultPackage;
    auto* Root = PackageClass->GetOuter();
    const auto* CoreObjectPackage = ObjectClass->GetOuter();
    for (std::size_t Archive = 0; Archive < Sources.size(); ++Archive)
        if (FindPackage(Archive) == CoreObjectPackage)
        {
            const auto& Package = Sources[Archive].Package;
            for (std::size_t Export = 0; Export < Package.ObjectTables().Exports.size(); ++Export)
                if (Classes.GetExport(Archive, Export) == ObjectClass)
                {
                    const auto Class = ReadRetailScriptMetadata(Package, Export);
                    const auto Cdo = std::get<UE3::Core::PackageClass>(Class->Type).ClassDefaultObject;
                    auto* Base = IndexToObject(Archive, Cdo);
                    if (!Base)
                        throw std::runtime_error("Retail Core.Object default object is unavailable");
                    Preload(*Base);
                    const auto Name = Names.Make(u"Default__Package");
                    DefaultPackage = Own(std::make_unique<LinkedPackage>(Name, Root, *PackageClass,
                        NativeDefaultFlags));
                    return DefaultPackage;
                }
        }
    throw std::runtime_error("Retail Core.Object class export is unavailable");
}

UObject* PackageExportObjects::LoadTemplate(ExportId Id, const UClass& Class, PackageCatalogExport ClassId)
{
    const auto& Export = Table(Id);
    if (&Class == ObjectClass && (Export.ObjectFlags & ClassDefaultFlag) && Export.ArchetypeIndex == 0)
        return nullptr;

    UObject* Template;
    if (Export.ArchetypeIndex != 0)
        Template = IndexToObject(Id.Archive, Export.ArchetypeIndex);
    else if (&Class == PackageClass)
        Template = PackageDefaults();
    else
    {
        if (Export.ObjectFlags & ClassDefaultFlag)
            throw std::runtime_error("Retail script default object has no superclass template");
        const auto ClassMeta = ReadRetailScriptMetadata(Sources[ClassId.Archive].Package, ClassId.Export);
        const auto Default = std::get<UE3::Core::PackageClass>(ClassMeta->Type).ClassDefaultObject;
        Template = IndexToObject(ClassId.Archive, Default);
    }
    if (!Template || (!(Export.ObjectFlags & ClassDefaultFlag) && !Template->IsA(&Class)))
        throw std::runtime_error("Retail export has no compatible archetype");
    Preload(*Template);
    return Template;
}

UObject* PackageExportObjects::CreateExport(std::size_t Archive, std::size_t Export)
{
    if (const auto* Class = Classes.GetExport(Archive, Export))
        return const_cast<UClass*>(Class);
    const ExportId Id{Archive, Export};
    auto& Record = Archives.at(Archive).Records.at(Export);
    if (Record.State == PreloadState::Failed)
        std::rethrow_exception(Record.Failure);
    if (Record.Object)
        return Record.Object;
    const auto& Row = Table(Id);
    if ((Row.ObjectFlags & ContextFlags) == 0)
        return nullptr;
    const CreateScope Scope(Record.Creating);
    const auto* Class = ResolveClass(Archive, Row.ClassIndex);
    if (!Class)
        throw std::runtime_error("Retail export class is not linked");
    const auto Name = Archives[Archive].Names.Resolve(Row.ObjectName);
    const bool Forced = (Row.ExportFlags & ForcedExportFlag) != 0;
    if (Forced && Row.OuterIndex == 0)
    {
        if (Class != PackageClass)
            throw std::runtime_error("Retail top-level forced export is not a package");
        return CreatePackageExport(Id, Name);
    }

    PackageCatalogExport ClassExport{};
    const ScriptLayout* Script = nullptr;
    if (Class != PackageClass)
    {
        ClassExport = Catalog.ResolveExport(Sources[Archive].Package, Archive, Row.ClassIndex);
        auto* NativeBase = Class;
        while (NativeBase && !(NativeBase->GetClassFlags() & NativeClassFlag))
            NativeBase = NativeBase->GetSuperClass();
        if (NativeBase != ObjectClass)
            throw std::runtime_error("Retail export requires an unrecovered native class constructor");
        if (Row.ObjectFlags & HasStackFlag)
            throw std::runtime_error("Retail script export requires execution state restoration");
        Script = &Layout(ClassExport);
    }

    auto* Outer = Row.OuterIndex == 0 ? FindPackage(Archive) : IndexToObject(Archive, Row.OuterIndex);
    if (Record.Object)
        return Record.Object;
    if (!Outer)
        throw std::runtime_error("Retail export outer is unavailable");
    Record.Archetype = LoadTemplate(Id, *Class, ClassExport);

    auto& Hash = Classes.GetObjectHash();
    if (auto* Existing = Hash.StaticFindObjectFastInternal(Class, Outer, Name, true, false, 0))
    {
        Record.Object = Existing;
        Record.State = PreloadState::Loaded;
        return Existing;
    }

    const auto Flags = Row.ObjectFlags & LoadFlags;
    std::unique_ptr<UObject> Object;
    if (Script)
    {
        Object = std::make_unique<LinkedScriptObject>(Name, Outer, *Class, Flags, Script->Size, Script->Fields);
        if ((Flags & ClassDefaultFlag) == 0)
            InitFromTemplate(*Object, Record.Archetype);
    }
    else
        Object = std::make_unique<LinkedPackage>(Name, Outer, *Class, Flags);

    Record.Object = Own(std::move(Object), Id);
    return Record.Object;
}


void PackageExportObjects::InitFromTemplate(UObject& Object, UObject* Template)
{
    if (!Template)
        return;
    auto* Parent = dynamic_cast<LinkedScriptObject*>(Template);
    if (!Parent)
        throw std::runtime_error("Retail script export has an unlinked template layout");
    auto To = ScalarStorage(Object);
    const auto From = Parent->Storage();
    for (const auto& Field : Parent->Bindings())
        To.Write(To.Resolve(Field.Member), From.Read(Field));
}

void PackageExportObjects::SetNetIndex(UObject& Object, std::int32_t Index)
{
    if (Index == NoNetIndex)
        return;
    const UObject* Root = &Object;
    while (Root->GetOuter())
        Root = Root->GetOuter();
    auto& Info = PackageNetwork.at(Root);
    if (Info.Flags & ServerSideOnlyPackage)
        return;
    if (Index < 0 || static_cast<std::size_t>(Index) >= Info.NetObjects.size())
        throw std::runtime_error("Retail export net index exceeds its package generation");
    auto*& Slot = Info.NetObjects[static_cast<std::size_t>(Index)];
    if (Slot && Slot != &Object)
        throw std::runtime_error("Two retail objects use the same package net slot");
    Slot = &Object;
}

void PackageExportObjects::SerializePackage(UObject& Object, ExportId Id)
{
    const auto& Package = Sources[Id.Archive].Package;
    FMemoryReader Reader(Package.SerialData(Id.Index), true);
    const auto NetIndex = Reader.Read<std::int32_t>();
    const auto Input = Reader.UnreadBytes();
    const auto Tags = ReadRetailPropertyList(Package, Input);
    if (!Tags.Tags.empty() || Tags.SerializedSize != Input.size())
        throw std::runtime_error("Retail package group has unimplemented serialized content");
    SetNetIndex(Object, NetIndex);
}

void PackageExportObjects::Preload(UObject& Object)
{
    const auto Found = ExportForObject.find(&Object);
    if (Found == ExportForObject.end())
        return;
    const auto Id = Found->second;
    auto& Record = Entry(Id);
    if (Record.State == PreloadState::Failed)
        std::rethrow_exception(Record.Failure);
    if (Record.State != PreloadState::Pending)
        return;
    Record.State = PreloadState::Loading;
    try
    {
        if (Object.GetClass() == PackageClass)
            SerializePackage(Object, Id);
        else
            SerializeScriptObject(Object, Id);
        Record.State = PreloadState::Loaded;
    }
    catch (...)
    {
        Record.State = PreloadState::Failed;
        Record.Failure = std::current_exception();
        throw;
    }
}

UObject* PackageExportObjects::LoadExport(std::size_t Archive, std::size_t Export)
{
    auto* Object = CreateExport(Archive, Export);
    if (Object)
        Preload(*Object);
    return Object;
}

const UObject* PackageExportObjects::ArchetypeOf(const UObject& Object) const
{
    const auto Found = ExportForObject.find(&Object);
    if (Found == ExportForObject.end())
        return nullptr;
    const auto Id = Found->second;
    return Archives[Id.Archive].Records[Id.Index].Archetype;
}

const PackageNetInfo* PackageExportObjects::NetInfo(const UObject& Object) const
{
    const auto Found = PackageNetwork.find(&Object);
    return Found == PackageNetwork.end() ? nullptr : &Found->second;
}

ScriptScalarStorage PackageExportObjects::ScalarStorage(UObject& Object)
{
    if (auto* Script = dynamic_cast<LinkedScriptObject*>(&Object))
        return Script->Storage();
    throw std::runtime_error("Retail object has no linked scalar script storage");
}

void PackageExportObjects::LinkProperties(ScriptLayout& Layout, const PackageClassDefaultLayer& Layer)
{
    const auto& Source = Sources[Layer.Archive];
    const auto& Fields = ScriptIndexes.try_emplace(Layer.Archive, Source.Package).first->second;
    const auto Class = static_cast<PackageExportRef>(Layer.ClassExport + 1);
    std::uint32_t NextBool = 0;
    for (const auto Ref : Fields.Children(Class))
    {
        const auto* Property = AsProperty(Fields.FindField(Ref));
        if (!Property || (Property->Flags & NativeProperty))
            continue;
        if ((Property->Flags & (ExportObjectProperty | ComponentProperty)) ||
            std::holds_alternative<PackageComponentDeclaration>(Property->Type))
            throw std::runtime_error("Retail script export requires subobject template instancing");
        const auto Type = ScalarType(*Property);
        const ScriptMemberKey Member{Source.Name, static_cast<std::uint32_t>(Class), static_cast<std::uint32_t>(Ref)};
        std::size_t Offset = Layout.Size;
        std::uint32_t Mask = 0;
        if (Type == ScriptPropertyType::Bool)
        {
            if (NextBool != 0)
                Offset = Layout.Fields.back().Offset;
            else
                Layout.Size += FieldWidth(Type);
            Mask = NextBool == 0 ? 1 : NextBool;
            NextBool = Mask << 1;
        }
        else
        {
            Layout.Size += FieldWidth(Type);
            NextBool = 0;
        }
        Layout.Fields.push_back({static_cast<std::uint32_t>(Ref), Offset, Type, Mask,
            (Property->Flags & NetProperty) != 0, Member});
        Layout.Members.push_back(Member);
        Layout.Names.push_back(Archives[Layer.Archive].Names.Resolve(Source.Package.ObjectName(Ref)));
    }
}

const PackageExportObjects::ScriptLayout& PackageExportObjects::Layout(PackageCatalogExport Class)
{
    const auto Key = std::pair(Class.Archive, Class.Export);
    const auto Found = Layouts.find(Key);
    if (Found != Layouts.end())
        return Found->second;

    const PackageClassDefaults Defaults(Sources, Catalog);
    const auto Layers = Defaults.Read(Class.Archive, Class.Export);
    ScriptLayout Result;
    for (const auto& Layer : Layers)
        LinkProperties(Result, Layer);
    return Layouts.emplace(Key, std::move(Result)).first->second;
}


void PackageExportObjects::LoadClassConfig(ScriptScalarStorage& Storage,
    std::span<const PackageClassDefaultLayer> Layers)
{
    struct ConfigScope
    {
        const FConfigFile* File;
        std::u16string Section;
    };
    const auto Scope = [&](const PackageClassDefaultLayer& Layer) -> ConfigScope
    {
        const auto& Source = Sources[Layer.Archive];
        const auto Class = ReadRetailScriptMetadata(Source.Package, Layer.ClassExport);
        const auto Family = Archives[Layer.Archive].Names.Resolve(std::get<UE3::Core::PackageClass>(Class->Type).ConfigName);
        const auto* Config = Detail::FindClassConfig(Configs, Family);
        if (!Config)
            return ConfigScope{};
        const auto* LinkedClass = Classes.GetExport(Layer.Archive, Layer.ClassExport);
        auto Section = Names.ToString(LinkedClass->GetOuter()->GetFName());
        Section += u'.';
        Section += Names.ToString(LinkedClass->GetFName());
        return ConfigScope{Config, std::move(Section)};
    };

    const auto& Class = Layers.back();
    if (Configs.empty() || !(Classes.GetExport(Class.Archive, Class.ClassExport)->GetClassFlags() & ConfigClass))
        return;
    const auto Active = Scope(Class);
    for (auto Owner = Layers.rbegin(); Owner != Layers.rend(); ++Owner)
    {
        const auto& Source = Sources[Owner->Archive];
        const auto& Fields = ScriptIndexes.at(Owner->Archive);
        const auto ClassReference = static_cast<PackageExportRef>(Owner->ClassExport + 1);
        std::optional<ConfigScope> Global;
        for (const auto Reference : Fields.Children(ClassReference))
        {
            const auto* Property = AsProperty(Fields.FindField(Reference));
            if (!Property || !(Property->Flags & ConfigProperty))
                continue;
            if ((Property->Flags & GlobalConfigProperty) && !Global)
                Global.emplace(Scope(*Owner));
            const auto& Config = (Property->Flags & GlobalConfigProperty) ? *Global : Active;
            if (!Config.File)
                continue;
            const auto Name = Archives[Owner->Archive].Names.Resolve(Source.Package.ObjectName(Reference));
            const auto* Text = Config.File->FindString(Config.Section, Names.ToString(Name));
            if (!Text)
                continue;

            const ScriptMemberKey Key{Source.Name, static_cast<std::uint32_t>(ClassReference),
                static_cast<std::uint32_t>(Reference)};
            const auto& Destination = Storage.Resolve(Key);
            if (auto Value = Detail::ReadClassConfigScalar(Destination.Type, *Text))
                Storage.Write(Destination, *Value);
        }
    }
}

void PackageExportObjects::SerializeScriptObject(UObject& Object, ExportId Id)
{
    const auto& Package = Sources[Id.Archive].Package;
    const auto& Export = Table(Id);
    const auto Class = Catalog.ResolveExport(Package, Id.Archive, Export.ClassIndex);
    const auto& Fields = Layout(Class);
    auto Storage = ScalarStorage(Object);

    const auto MembersForTags = [&](std::size_t Archive, const PackagePropertyList& Tags)
    {
        std::vector<ScriptMemberKey> Members;
        Members.reserve(Tags.Tags.size());
        for (const auto& Tag : Tags.Tags)
        {
            const auto Name = Archives[Archive].Names.Resolve(Tag.Name);
            const auto Found = std::ranges::find(Fields.Names, Name);
            if (Found == Fields.Names.end() || Tag.ArrayIndex != 0)
                throw std::runtime_error("Retail script export includes an unlinked property tag");
            Members.push_back(Fields.Members[static_cast<std::size_t>(Found - Fields.Names.begin())]);
        }
        return Members;
    };

    if (Export.ObjectFlags & ClassDefaultFlag)
    {
        const auto Layers = PackageClassDefaults(Sources, Catalog).Read(Class.Archive, Class.Export);
        const auto& Current = Layers.back();
        const auto Members = MembersForTags(Current.Archive, Current.Properties);
        InitFromTemplate(Object, Entry(Id).Archetype);
        SetNetIndex(Object, Current.NetIndex);
        Scalars.ApplyClassDefaults(Object, Storage, Members, Class.Archive, Class.Export);
        LoadClassConfig(Storage, Layers);
    }
    else
    {
        const auto Layers = PackageObjectProperties(Sources, Catalog).Read(Id.Archive, Id.Index);
        const auto& Current = Layers.Objects.back();
        if (!Current.NativeTail.empty())
            throw std::runtime_error("Retail script export has an unimplemented native serializer");
        const auto Members = MembersForTags(Current.Object.Archive, Current.Properties);
        SetNetIndex(Object, Current.NetIndex);
        Scalars.ApplyObject(Object, Storage, Members, Id.Archive, Id.Index);
    }
}
}
