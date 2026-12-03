#include "PackageArchive.h"

#include "UnArcMemory.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace UE3::Core
{
namespace
{
constexpr std::uint32_t PackageTag = 0x9e2a83c1u;
constexpr std::uint32_t LzoCompression = 2u;
constexpr std::size_t BlockRecordBytes = 8;

std::size_t Offset(std::int32_t Value)
{
    if (Value < 0)
        throw std::runtime_error("Negative retail package offset or size");
    return static_cast<std::size_t>(Value);
}

template <typename T>
std::span<T> Region(std::span<T> Data, std::size_t Start, std::size_t Size)
{
    if (Start > Data.size() || Size > Data.size() - Start)
        throw std::runtime_error("Retail package range exceeds archive");
    return Data.subspan(Start, Size);
}

void DecodeChunk(std::span<const std::byte> Packed, std::span<std::byte> Raw, LzoBlockDecoder Decode)
{
    FMemoryReader Header(Packed, true);
    if (Header.Read<std::uint32_t>() != PackageTag)
        throw std::runtime_error("Invalid compressed retail package chunk tag");
    const std::size_t BlockSize = Header.Read<std::uint32_t>();
    const std::size_t PayloadSize = Header.Read<std::uint32_t>();
    const std::size_t RawSize = Header.Read<std::uint32_t>();
    if (!BlockSize || !RawSize || RawSize != Raw.size())
        throw std::runtime_error("Invalid compressed retail package chunk size");

    const auto BlockCount = (RawSize - 1) / BlockSize + 1;
    if (BlockCount > Header.Remaining() / BlockRecordBytes)
        throw std::runtime_error("Truncated retail package block table");

    const auto PayloadStart = Header.Tell() + BlockCount * BlockRecordBytes;
    if (PayloadSize != Packed.size() - PayloadStart)
        throw std::runtime_error("Retail package chunk payload size does not match table");

    std::size_t ReadAt = PayloadStart;
    std::size_t WriteAt = 0;
    for (std::size_t I = 0; I != BlockCount; ++I)
    {
        const std::size_t InputSize = Header.Read<std::uint32_t>();
        const std::size_t OutputSize = Header.Read<std::uint32_t>();
        if (InputSize == 0 || OutputSize != std::min(BlockSize, Raw.size() - WriteAt))
            throw std::runtime_error("Invalid retail package block lengths");
        if (!Decode(Region(Packed, ReadAt, InputSize), Region(Raw, WriteAt, OutputSize)))
            throw std::runtime_error("LZO could not decode a retail package block");
        ReadAt += InputSize;
        WriteAt += OutputSize;
    }
    if (ReadAt != Packed.size() || WriteAt != Raw.size())
        throw std::runtime_error("Retail package chunk has unaccounted bytes");
}
}

PackageArchive OpenRetailPackageArchive(std::span<const std::byte> File, LzoBlockDecoder Decode)
{
    auto Summary = ReadRetailPackageFileSummary(File);
    const auto& Chunks = Summary.CompressedChunks;
    if (Summary.CompressionFlags == 0 && Chunks.empty())
        return {std::move(Summary), {File.begin(), File.end()}};
    if (Summary.CompressionFlags != LzoCompression || Chunks.empty() || !Decode)
        throw std::runtime_error("Missing decoder for retail package compression");

    const auto PrefixSize = Offset(Chunks.front().UncompressedOffset);
    std::size_t RawEnd = PrefixSize;
    for (const auto& Chunk : Chunks)
    {
        if (Offset(Chunk.UncompressedOffset) != RawEnd)
            throw std::runtime_error("Non-contiguous retail package compression table");
        const auto UncompressedSize = Offset(Chunk.UncompressedSize);
        if (RawEnd > std::vector<std::byte>().max_size() ||
            UncompressedSize > std::vector<std::byte>().max_size() - RawEnd)
            throw std::runtime_error("Retail package uncompressed size exceeds address space");
        RawEnd += UncompressedSize;
    }
    std::vector<std::byte> Raw(RawEnd);
    std::ranges::copy(Region(File, 0, PrefixSize), Raw.begin());
    for (const auto& Chunk : Chunks)
    {
        DecodeChunk(
            Region(File, Offset(Chunk.CompressedOffset), Offset(Chunk.CompressedSize)),
            Region(std::span(Raw), Offset(Chunk.UncompressedOffset), Offset(Chunk.UncompressedSize)),
            Decode);
    }
    return {std::move(Summary), std::move(Raw)};
}
}
