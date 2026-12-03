#pragma once

#include "PackageClassObjects.h"
#include "PackageObjectProperties.h"
#include "PackageScriptIndex.h"
#include "ScriptScalarLocals.h"

namespace UE3::Core
{
class PackageLoadedObjects
{
public:
    virtual ~PackageLoadedObjects() = default;
    virtual UObject* FindExport(PackageCatalogExport Export) const = 0;
    virtual UObject* FindPackage(std::size_t Archive) const = 0;
};

class PackageLiveScalarInitializer
{
public:
    PackageLiveScalarInitializer(std::span<const PackageCatalogSource> Sources,
        const PackageExportCatalog& Catalog, const PackageClassObjects& Classes,
        const PackageLoadedObjects& LoadedObjects)
        : Sources(Sources), Catalog(Catalog), Classes(Classes), LoadedObjects(LoadedObjects) {}

    std::size_t ApplyClassDefaults(UObject& Receiver, ScriptScalarStorage& Storage,
        std::span<const ScriptMemberKey> Members, std::size_t Archive, std::size_t ClassExport);

    std::size_t ApplyObject(UObject& Receiver, ScriptScalarStorage& Storage,
        std::span<const ScriptMemberKey> Members, std::size_t Archive, std::size_t Export);

private:
    struct LinkedMember
    {
        std::size_t Archive;
        PackagePropertyMember Name;
        const PackagePropertyDeclaration& Declaration;
    };

    const PackageScriptIndex& Fields(std::size_t Archive);
    LinkedMember ResolveMember(std::span<const PackageClassDefaultLayer> Layers,
        const ScriptPropertyBinding& Binding);
    const UClass* ResolveClass(std::size_t Archive, std::int32_t Reference) const;
    UObject* RelocateObject(std::size_t Archive, std::int32_t Reference) const;
    ScriptScalarValue Decode(const LinkedMember& Member, std::size_t Archive,
        const PackageScalarProperty& Value, bool OnReceiverLayer);

    template <typename ReadScalar, typename OnReceiverLayer>
    std::size_t Apply(UObject& Receiver, ScriptScalarStorage& Storage,
        std::span<const ScriptMemberKey> Members, std::span<const PackageClassDefaultLayer> Layers,
        ReadScalar Read, OnReceiverLayer IsReceiverLayer);

    std::span<const PackageCatalogSource> Sources;
    const PackageExportCatalog& Catalog;
    const PackageClassObjects& Classes;
    const PackageLoadedObjects& LoadedObjects;
    std::map<std::size_t, PackageScriptIndex> FieldIndexes;
};
}
