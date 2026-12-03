#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace UE3::Core
{
struct PackageTable
{
    std::int32_t Count;
    std::int32_t Offset;
};

struct PackageGeneration
{
    std::int32_t ExportCount;
    std::int32_t NameCount;
    std::int32_t NetObjectCount;
};

struct CompressedPackageChunk
{
    std::int32_t UncompressedOffset;
    std::int32_t UncompressedSize;
    std::int32_t CompressedOffset;
    std::int32_t CompressedSize;
};

struct PackageFileSummary
{
    std::uint16_t FileVersion;
    std::uint16_t LicenseeVersion;
    std::int32_t TotalHeaderSize;
    std::u16string FolderName;
    std::uint32_t PackageFlags;
    PackageTable Names;
    PackageTable Exports;
    PackageTable Imports;
    std::int32_t DependsOffset;
    std::array<std::uint32_t, 4> Guid;
    std::vector<PackageGeneration> Generations;
    std::int32_t EngineVersion;
    std::int32_t CookedContentVersion;
    std::uint32_t CompressionFlags;
    std::vector<CompressedPackageChunk> CompressedChunks;
    std::uint32_t PackageSource;
    std::vector<std::u16string> AdditionalPackagesToCook;
    std::size_t SerializedSize;
};

PackageFileSummary ReadRetailPackageFileSummary(std::span<const std::byte> PackageBytes);
}
