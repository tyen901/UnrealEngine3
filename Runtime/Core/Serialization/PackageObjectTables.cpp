#include "PackageObjectTables.h"

#include "UnArcMemory.h"

#include <stdexcept>

namespace UE3::Core
{
namespace
{
std::span<const std::byte> TableBytes(const PackageArchive& Archive, PackageTable Table,
    std::size_t MinimumRecordSize)
{
    if (Table.Count < 0 || Table.Offset < 0)
        throw std::runtime_error("Negative retail package table count or offset");
    const auto Offset = static_cast<std::size_t>(Table.Offset);
    if (Offset > Archive.Data.size() ||
        static_cast<std::size_t>(Table.Count) > (Archive.Data.size() - Offset) / MinimumRecordSize)
        throw std::runtime_error("Retail package table exceeds archive");
    return std::span<const std::byte>(Archive.Data).subspan(Offset);
}

PackageNameRef ReadName(FMemoryReader& Reader, std::size_t NameCount)
{
    const PackageNameRef Ref{Reader.Read<std::int32_t>(), Reader.Read<std::int32_t>()};
    if (Ref.Index < 0 || static_cast<std::size_t>(Ref.Index) >= NameCount || Ref.Number < 0)
        throw std::runtime_error("Invalid retail package name reference");
    return Ref;
}
}

PackageObjectTables ReadRetailPackageObjectTables(const PackageArchive& Archive)
{
    const auto& Summary = Archive.Summary;
    PackageObjectTables Tables{};

    FMemoryReader Names(TableBytes(Archive, Summary.Names, 12), true);
    Tables.Names.reserve(Summary.Names.Count);
    for (std::int32_t I = 0; I < Summary.Names.Count; ++I)
        Tables.Names.push_back({Names.ReadString(), Names.Read<std::uint64_t>()});

    const auto NameCount = Tables.Names.size();
    FMemoryReader Imports(TableBytes(Archive, Summary.Imports, 28), true);
    Tables.Imports.reserve(Summary.Imports.Count);
    for (std::int32_t I = 0; I < Summary.Imports.Count; ++I)
        Tables.Imports.push_back({ReadName(Imports, NameCount), ReadName(Imports, NameCount),
            Imports.Read<std::int32_t>(), ReadName(Imports, NameCount)});

    FMemoryReader Exports(TableBytes(Archive, Summary.Exports, 72), true);
    Tables.Exports.resize(Summary.Exports.Count);
    for (auto& Export : Tables.Exports)
    {
        Export.ClassIndex = Exports.Read<std::int32_t>();
        Export.SuperIndex = Exports.Read<std::int32_t>();
        Export.OuterIndex = Exports.Read<std::int32_t>();
        Export.ObjectName = ReadName(Exports, NameCount);
        Export.ArchetypeIndex = Exports.Read<std::int32_t>();
        Export.ObjectFlags = Exports.Read<std::uint64_t>();
        Export.SerialSize = Exports.Read<std::int32_t>();
        Export.SerialOffset = Exports.Read<std::int32_t>();

        Export.ComponentMap.resize(Exports.ReadArrayCount(12));
        for (auto& Component : Export.ComponentMap)
            Component = {ReadName(Exports, NameCount), Exports.Read<std::int32_t>()};
        Export.ExportFlags = Exports.Read<std::uint32_t>();
        Export.GenerationNetObjectCounts.resize(Exports.ReadArrayCount(4));
        for (auto& Count : Export.GenerationNetObjectCounts)
            Count = Exports.Read<std::int32_t>();
        for (auto& Word : Export.PackageGuid)
            Word = Exports.Read<std::uint32_t>();
        Export.PackageFlags = Exports.Read<std::uint32_t>();
    }
    Tables.ExportEnd = Archive.Data.size() - Exports.Remaining();
    return Tables;
}
}
