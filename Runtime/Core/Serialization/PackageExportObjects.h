#pragma once

#include "PackageClassConfig.h"
#include "PackageLiveScalarInitializer.h"

#include <exception>

namespace UE3::Core
{
struct PackageNetInfo
{
    std::array<std::uint32_t, 4> Guid{};
    std::uint32_t Flags = 0;
    FName ForcedBasePackage{};
    std::vector<std::int32_t> GenerationCounts;
    std::vector<UObject*> NetObjects;
};

class PackageExportObjects final : public PackageLoadedObjects
{
public:
    // Config families and their files remain owned by the caller.
    PackageExportObjects(NamePool& Names, NameLoadContext Context,
        std::span<const PackageCatalogSource> Sources, const PackageExportCatalog& Catalog,
        PackageClassObjects& Classes, std::span<const PackageClassConfigSource> Configs = {});
    ~PackageExportObjects() override;
    PackageExportObjects(const PackageExportObjects&) = delete;
    PackageExportObjects& operator=(const PackageExportObjects&) = delete;

    UObject* CreateExport(std::size_t Archive, std::size_t Export);
    UObject* LoadExport(std::size_t Archive, std::size_t Export);
    UObject* FindExport(PackageCatalogExport Export) const override;
    UObject* FindPackage(std::size_t Archive) const override;

    const UObject* ArchetypeOf(const UObject& Object) const;
    const PackageNetInfo* NetInfo(const UObject& Package) const;
    ScriptScalarStorage ScalarStorage(UObject& Object);

private:
    struct ExportId { std::size_t Archive; std::size_t Index; };
    enum class PreloadState { Pending, Loading, Loaded, Failed };
    struct Record
    {
        UObject* Object = nullptr;
        UObject* Archetype = nullptr;
        PreloadState State = PreloadState::Pending;
        std::exception_ptr Failure;
        bool Creating = false;
    };
    struct Archive
    {
        LinkerNameMap Names;
        std::vector<Record> Records;
    };
    struct ScriptLayout
    {
        std::vector<ScriptPropertyBinding> Fields;
        std::vector<ScriptMemberKey> Members;
        std::vector<FName> Names;
        std::size_t Size = 0;
    };
    class LoadReferences final : public PackageLoadedObjects
    {
    public:
        explicit LoadReferences(PackageExportObjects& Owner) : Owner(Owner) {}
        UObject* FindExport(PackageCatalogExport Export) const override;
        UObject* FindPackage(std::size_t Archive) const override;
    private:
        PackageExportObjects& Owner;
    };

    const UClass* ResolveClass(std::size_t Archive, std::int32_t Index) const;
    UObject* IndexToObject(std::size_t Archive, std::int32_t Index);
    UObject* CreatePackageExport(ExportId Id, FName Name);
    UObject* PackageDefaults();
    UObject* LoadTemplate(ExportId Id, const UClass& Class, PackageCatalogExport ClassId);
    void Preload(UObject& Object);
    void SerializePackage(UObject& Object, ExportId Id);
    void SerializeScriptObject(UObject& Object, ExportId Id);
    void LoadClassConfig(ScriptScalarStorage& Storage, std::span<const PackageClassDefaultLayer> Layers);
    void SetNetIndex(UObject& Object, std::int32_t Index);

    UObject* Own(std::unique_ptr<UObject> Object, std::optional<ExportId> Export = std::nullopt);
    void InitFromTemplate(UObject& Object, UObject* Template);
    const ScriptLayout& Layout(PackageCatalogExport Class);
    void LinkProperties(ScriptLayout& Result, const PackageClassDefaultLayer& Layer);
    Record& Entry(ExportId Id) { return Archives[Id.Archive].Records[Id.Index]; }
    const PackageObjectExport& Table(ExportId Id) const;

    NamePool& Names;
    std::span<const PackageCatalogSource> Sources;
    const PackageExportCatalog& Catalog;
    PackageClassObjects& Classes;
    std::span<const PackageClassConfigSource> Configs;
    const UClass* ObjectClass;
    const UClass* PackageClass;
    std::uint64_t ContextFlags;
    std::vector<Archive> Archives;
    std::vector<std::unique_ptr<UObject>> Owned;
    std::map<const UObject*, ExportId> ExportForObject;
    std::map<const UObject*, PackageNetInfo> PackageNetwork;
    std::map<std::pair<std::size_t, std::size_t>, ScriptLayout> Layouts;
    std::map<std::size_t, PackageScriptIndex> ScriptIndexes;
    LoadReferences References;
    PackageLiveScalarInitializer Scalars;
    UObject* DefaultPackage = nullptr;
};
}
