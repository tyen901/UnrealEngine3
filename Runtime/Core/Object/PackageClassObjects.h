#pragma once

#include "LinkerNameMap.h"
#include "PackageExportCatalog.h"
#include "ObjectHash.h"

#include <memory>

namespace UE3::Core
{
class PackageClassObjects
{
public:
    PackageClassObjects(NamePool& Names, NameLoadContext Context, std::span<const PackageCatalogSource> Sources,
        const PackageExportCatalog& Catalog);

    const UClass* GetExport(std::size_t Archive, std::size_t Export) const;
    const UClass* FindTopLevelClass(FName Package, FName Class) const;
    UObject& GetPackageRoot(std::size_t Archive) const { return *Archives.at(Archive).Root; }
    ObjectHash& GetObjectHash() noexcept { return Objects; }

private:
    struct Archive
    {
        std::unique_ptr<UObject> Root;
        std::vector<std::unique_ptr<UClass>> Classes;
        std::vector<std::unique_ptr<UClass>> NativeClasses;
    };

    std::vector<Archive> Archives;
    ObjectHash Objects;
    const UClass* ClassType = nullptr;
    const UClass* PackageType = nullptr;
};
}
