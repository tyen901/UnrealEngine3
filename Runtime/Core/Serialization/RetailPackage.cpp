#include "RetailPackage.h"

#include "UnArcMemory.h"

#include <stdexcept>

#include <algorithm>
#include <charconv>
#include <unordered_set>

namespace UE3::Core
{
namespace
{
std::size_t TableIndex(std::int32_t Index)
{
    return static_cast<std::size_t>(Index > 0 ? std::int64_t(Index) - 1 : -std::int64_t(Index) - 1);
}

std::span<const std::byte> Range(const PackageArchive& Archive, std::int32_t Offset, std::int32_t Size)
{
    if (Offset < 0 || Size < 0 || static_cast<std::uint64_t>(Offset) + static_cast<std::uint64_t>(Size) > Archive.Data.size())
        throw std::runtime_error("Retail package object range exceeds archive");
    return std::span<const std::byte>(Archive.Data).subspan(
        static_cast<std::size_t>(Offset), static_cast<std::size_t>(Size));
}
}

RetailPackage::RetailPackage(std::span<const std::byte> File, LzoBlockDecoder Decode)
    : Archive(OpenRetailPackageArchive(File, Decode)), Tables(ReadRetailPackageObjectTables(Archive))
{
    const auto& S = Archive.Summary;
    if (S.DependsOffset < 0 || S.TotalHeaderSize < S.DependsOffset ||
        static_cast<std::size_t>(S.DependsOffset) != Tables.ExportEnd)
        throw std::runtime_error("Retail package dependency table boundary is invalid");
    FMemoryReader Reader(Range(Archive, S.DependsOffset, S.TotalHeaderSize - S.DependsOffset), true);
    ExportDependencies.resize(Tables.Exports.size());
    for (auto& Row : ExportDependencies)
    {
        Row.resize(Reader.ReadArrayCount(4));
        for (auto& Index : Row)
        {
            Index = Reader.Read<std::int32_t>();
            if ((Index > 0 && TableIndex(Index) >= Tables.Exports.size()) ||
                (Index < 0 && TableIndex(Index) >= Tables.Imports.size()))
                throw std::runtime_error("Retail package dependency references a missing object");
        }
    }
    if (Reader.Remaining() != 0)
        throw std::runtime_error("Retail package has unaccounted dependency table data");
}

PackageNameRef RetailPackage::ObjectName(std::int32_t PackageIndex) const
{
    if (PackageIndex == 0)
        throw std::runtime_error("Null retail package object has no name");
    const auto Index = TableIndex(PackageIndex);
    return PackageIndex < 0 ? Tables.Imports.at(Index).ObjectName : Tables.Exports.at(Index).ObjectName;
}

std::u16string_view RetailPackage::ExportClassName(std::size_t ExportIndex) const
{
    const auto ClassIndex = Tables.Exports.at(ExportIndex).ClassIndex;
    if (ClassIndex == 0)
        return u"Class";
    const auto Name = ObjectName(ClassIndex);
    if (Name.Number != 0)
        throw std::runtime_error("Unexpected numbered retail class name");
    return Tables.Names.at(static_cast<std::size_t>(Name.Index)).Text;
}

std::u16string RetailPackage::DisplayName(PackageNameRef Name) const
{
    if (Name.Index < 0 || Name.Number < 0)
        throw std::runtime_error("Invalid retail package name");
    auto Text = Tables.Names.at(static_cast<std::size_t>(Name.Index)).Text;
    if (Name.Number != 0)
    {
        char Buffer[10];
        const auto End = std::to_chars(Buffer, Buffer + sizeof Buffer, Name.Number - 1).ptr;
        Text.push_back(u'_');
        for (const char* P = Buffer; P != End; ++P)
            Text.push_back(static_cast<char16_t>(*P));
    }
    return Text;
}

std::vector<PackageNameRef> RetailPackage::ObjectNamePath(std::int32_t PackageIndex) const
{
    std::unordered_set<std::int32_t> Visited;
    std::vector<PackageNameRef> Path;
    while (PackageIndex != 0)
    {
        if (!Visited.insert(PackageIndex).second)
            throw std::runtime_error("Retail package contains a cyclic outer chain");
        const auto Index = TableIndex(PackageIndex);
        if (PackageIndex > 0)
        {
            const auto& Object = Tables.Exports.at(Index);
            Path.push_back(Object.ObjectName);
            PackageIndex = Object.OuterIndex;
        }
        else
        {
            const auto& Object = Tables.Imports.at(Index);
            Path.push_back(Object.ObjectName);
            PackageIndex = Object.OuterIndex;
        }
    }

    std::reverse(Path.begin(), Path.end());
    return Path;
}

std::u16string RetailPackage::ObjectPath(std::int32_t PackageIndex) const
{
    std::u16string Result;
    for (const auto Name : ObjectNamePath(PackageIndex))
    {
        if (!Result.empty())
            Result.push_back(u'.');
        Result += DisplayName(Name);
    }
    return Result;
}

std::span<const std::byte> RetailPackage::SerialData(std::size_t ExportIndex) const
{
    const auto& Object = Tables.Exports.at(ExportIndex);
    return Object.SerialSize == 0 ? std::span<const std::byte>() :
        Range(Archive, Object.SerialOffset, Object.SerialSize);
}

std::span<const std::int32_t> RetailPackage::Dependencies(std::size_t ExportIndex) const
{
    return ExportDependencies.at(ExportIndex);
}
}
