#include "PackageFileSummary.h"

#include "UnArcMemory.h"

#include <stdexcept>

namespace UE3::Core
{
namespace
{
constexpr std::uint32_t PackageFileTag = 0x9E2A83C1;
constexpr std::uint32_t RetailPCVersion = 536u | (43u << 16);

}

PackageFileSummary ReadRetailPackageFileSummary(std::span<const std::byte> PackageBytes)
{
    FMemoryReader Reader(PackageBytes, true);
    if (Reader.Read<std::uint32_t>() != PackageFileTag)
        throw std::runtime_error("Invalid Steam PC retail package tag");
    const auto Version = Reader.Read<std::uint32_t>();
    if (Version != RetailPCVersion)
        throw std::runtime_error("Unsupported Steam PC retail package version");

    PackageFileSummary Result{};
    Result.FileVersion = static_cast<std::uint16_t>(Version);
    Result.LicenseeVersion = static_cast<std::uint16_t>(Version >> 16);
    Result.TotalHeaderSize = Reader.Read<std::int32_t>();
    Result.FolderName = Reader.ReadString();
    Result.PackageFlags = Reader.Read<std::uint32_t>();
    Result.Names = {Reader.Read<std::int32_t>(), Reader.Read<std::int32_t>()};
    Result.Exports = {Reader.Read<std::int32_t>(), Reader.Read<std::int32_t>()};
    Result.Imports = {Reader.Read<std::int32_t>(), Reader.Read<std::int32_t>()};
    Result.DependsOffset = Reader.Read<std::int32_t>();
    for (auto& Word : Result.Guid)
        Word = Reader.Read<std::uint32_t>();

    Result.Generations.resize(Reader.ReadArrayCount(12));
    for (auto& Generation : Result.Generations)
        Generation = {Reader.Read<std::int32_t>(), Reader.Read<std::int32_t>(), Reader.Read<std::int32_t>()};

    Result.EngineVersion = Reader.Read<std::int32_t>();
    Result.CookedContentVersion = Reader.Read<std::int32_t>();
    Result.CompressionFlags = Reader.Read<std::uint32_t>();
    Result.CompressedChunks.resize(Reader.ReadArrayCount(16));
    for (auto& Chunk : Result.CompressedChunks)
        Chunk = {Reader.Read<std::int32_t>(), Reader.Read<std::int32_t>(), Reader.Read<std::int32_t>(), Reader.Read<std::int32_t>()};

    Result.PackageSource = Reader.Read<std::uint32_t>();
    Result.AdditionalPackagesToCook.resize(Reader.ReadArrayCount(4));
    for (auto& Package : Result.AdditionalPackagesToCook)
        Package = Reader.ReadString();
    Result.SerializedSize = PackageBytes.size() - Reader.Remaining();
    return Result;
}
}
