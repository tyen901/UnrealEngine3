#pragma once

#include "PackageArchive.h"

namespace UE3::Core
{
struct PackageNameRef
{
    std::int32_t Index;
    std::int32_t Number;
};

struct PackageNameEntry
{
    std::u16string Text;
    std::uint64_t Flags;
};

struct PackageObjectImport
{
    PackageNameRef ClassPackage;
    PackageNameRef ClassName;
    std::int32_t OuterIndex;
    PackageNameRef ObjectName;
};

struct PackageComponentMapEntry
{
    PackageNameRef Name;
    std::int32_t ComponentIndex;
};

struct PackageObjectExport
{
    std::int32_t ClassIndex;
    std::int32_t SuperIndex;
    std::int32_t OuterIndex;
    PackageNameRef ObjectName;
    std::int32_t ArchetypeIndex;
    std::uint64_t ObjectFlags;
    std::int32_t SerialSize;
    std::int32_t SerialOffset;
    std::vector<PackageComponentMapEntry> ComponentMap;
    std::uint32_t ExportFlags;
    std::vector<std::int32_t> GenerationNetObjectCounts;
    std::array<std::uint32_t, 4> PackageGuid;
    std::uint32_t PackageFlags;
};

struct PackageObjectTables
{
    std::vector<PackageNameEntry> Names;
    std::vector<PackageObjectImport> Imports;
    std::vector<PackageObjectExport> Exports;
    std::size_t ExportEnd;
};

PackageObjectTables ReadRetailPackageObjectTables(const PackageArchive& Archive);
}
