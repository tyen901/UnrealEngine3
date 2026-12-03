#include "PackageClassObjects.h"

#include "PackageScriptMetadata.h"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace UE3::Core
{
PackageClassObjects::PackageClassObjects(NamePool& Names, NameLoadContext Context,
    std::span<const PackageCatalogSource> Sources, const PackageExportCatalog& Catalog)
{
    Archives.reserve(Sources.size());
    for (const auto& Source : Sources)
    {
        auto& Archive = Archives.emplace_back();
        const auto& Package = Source.Package;
        const LinkerNameMap NameMap(Names, Package.ObjectTables().Names, Context);
        Archive.Root = std::make_unique<UObject>(Names.Make(Source.Name), nullptr, nullptr);
        Objects.HashObject(*Archive.Root);
        const auto& Exports = Package.ObjectTables().Exports;
        Archive.Classes.resize(Exports.size());
        for (std::size_t Index = 0; Index < Exports.size(); ++Index)
        {
            const auto& Entry = Exports[Index];
            if (Entry.ClassIndex != 0)
                continue;
            if (Entry.OuterIndex != 0)
                throw std::runtime_error("Retail class export has an unlinked non-package outer");

            const auto Name = NameMap.Resolve(Entry.ObjectName);
            if (Name == FName{})
                continue;
            const auto Metadata = ReadRetailScriptMetadata(Package, Index);
            const auto& Class = std::get<PackageClass>(Metadata->Type);
            Archive.Classes[Index].reset(new UClass(Name, Archive.Root.get(), Entry.ObjectFlags, Class.ClassFlags));
            Objects.HashObject(*Archive.Classes[Index]);
        }
    }

    const auto Core = Names.Make(u"Core", 0, FindName::Find);
    const auto CoreArchive = std::ranges::find_if(Archives, [Core](const auto& Archive)
    {
        return Archive.Root->GetFName() == Core;
    });
    const auto* ObjectClass = FindTopLevelClass(Core, Names.Make(u"Object", 0, FindName::Find));
    if (CoreArchive == Archives.end() || !ObjectClass)
        throw std::runtime_error("Retail class registration requires the Core.Object export");

    constexpr std::uint64_t NativeFlags = 0x0408408400004000ull;
    struct Registration
    {
        std::u16string_view Name;
        std::u16string_view Super;
        std::uint32_t Flags;
    };
    constexpr std::array BuiltInClasses{
        Registration{u"Field", u"Object", 0x10000081},
        Registration{u"Struct", u"Field", 0x10000080},
        Registration{u"State", u"Struct", 0x10040080},
        Registration{u"Class", u"State", 0x10000080},
        Registration{u"Package", u"Object", 0x10000080}
    };
    for (const auto& Registration : BuiltInClasses)
    {
        const auto Name = Names.Make(Registration.Name);
        if (FindTopLevelClass(Core, Name))
            continue;
        const auto Super = FindTopLevelClass(Core, Names.Make(Registration.Super, 0, FindName::Find));
        if (!Super)
            throw std::runtime_error("Retail compiled-in class has no registered superclass");
        auto* Entry = new UClass(Name, CoreArchive->Root.get(), NativeFlags, Registration.Flags);
        Entry->SuperClass = Super;
        CoreArchive->NativeClasses.emplace_back(Entry);
        Objects.HashObject(*Entry);
    }

    const auto* MetaClass = FindTopLevelClass(Core, Names.Make(u"Class", 0, FindName::Find));
    const auto* PackageClass = FindTopLevelClass(Core, Names.Make(u"Package", 0, FindName::Find));
    for (const auto& Class : CoreArchive->NativeClasses)
        Class->Class = MetaClass;

    for (std::size_t A = 0; A < Sources.size(); ++A)
    {
        auto& Archive = Archives[A];
        Archive.Root->Class = PackageClass;
        const auto& Package = Sources[A].Package;
        const auto& Exports = Package.ObjectTables().Exports;
        for (std::size_t I = 0; I < Exports.size(); ++I)
        {
            auto* Class = Archive.Classes[I].get();
            if (!Class)
                continue;
            Class->Class = MetaClass;
            const auto Super = Exports[I].SuperIndex;
            if (Super != 0)
            {
                if (Super > 0)
                    Class->SuperClass = GetExport(A, static_cast<std::size_t>(Super - 1));
                else
                {
                    const auto Import = static_cast<std::size_t>(-std::int64_t(Super) - 1);
                    const auto Candidates = Catalog.FindImportCandidates(Package, Import);
                    if (Candidates.Exports.size() == 1 && !Candidates.RefersToPackage)
                    {
                        const auto Linked = Candidates.Exports.front();
                        Class->SuperClass = GetExport(Linked.Archive, Linked.Export);
                    }
                    else if (Candidates.Exports.empty() && !Candidates.RefersToPackage)
                    {
                        const auto Path = Package.ObjectNamePath(Super);
                        if (Path.size() == 2 && Package.DisplayName(Path[0]) == u"Core")
                        {
                            const auto Name = Names.Make(Package.DisplayName(Path[1]), 0, FindName::Find);
                            for (const auto& Registered : CoreArchive->NativeClasses)
                                if (Registered->GetFName() == Name)
                                    Class->SuperClass = Registered.get();
                        }
                    }
                }
                if (!Class->SuperClass)
                    throw std::runtime_error("Retail class has no linked superclass object");
            }
        }
    }
    ClassType = MetaClass;
    PackageType = PackageClass;
}

const UClass* PackageClassObjects::GetExport(std::size_t Archive, std::size_t Export) const
{
    return Archives.at(Archive).Classes.at(Export).get();
}

const UClass* PackageClassObjects::FindTopLevelClass(FName Package, FName Class) const
{
    if (Package == FName{} || Class == FName{})
        return nullptr;
    const auto* Root = Objects.StaticFindObjectFastInternal(PackageType, nullptr, Package, true, false, 0);
    if (!Root)
        return nullptr;
    return static_cast<const UClass*>(Objects.StaticFindObjectFastInternal(ClassType, Root, Class, true, false, 0));
}
}
