#include "UnArcMemory.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace UE3::Core
{
namespace Detail
{
namespace
{
bool TakeMemoryRange(std::span<const std::byte> Bytes, std::size_t& Offset, std::size_t Num,
    std::span<const std::byte>& Range) noexcept
{
    if (Offset > Bytes.size() || Num > Bytes.size() - Offset)
        return false;
    Range = Bytes.subspan(Offset, Num);
    Offset += Num;
    return true;
}
}

bool CopyMemoryArchive(std::span<const std::byte> Bytes, std::size_t& Offset,
    void* Data, std::size_t Num) noexcept
{
    std::span<const std::byte> Range;
    if (!TakeMemoryRange(Bytes, Offset, Num, Range))
        return false;
    if (Num != 0)
        std::memcpy(Data, Range.data(), Num);
    return true;
}

std::optional<FStringArchiveLayout> GetFStringArchiveLayout(std::int32_t SignedNum,
    std::size_t MaxBytes, std::size_t MaxUnits) noexcept
{
    const bool bWide = SignedNum < 0;
    const auto NumUnits = static_cast<std::size_t>(bWide ? -std::int64_t(SignedNum) : SignedNum);
    const std::size_t UnitSize = bWide ? sizeof(char16_t) : 1;
    if (NumUnits > MaxUnits || NumUnits > MaxBytes / UnitSize)
        return std::nullopt;
    return FStringArchiveLayout{NumUnits, UnitSize};
}

std::optional<std::u16string> DecodeArchiveString(FStringArchiveLayout Layout, std::span<const std::byte> Bytes)
{
    if (Bytes.size() != Layout.NumBytes())
        return std::nullopt;
    if (Layout.NumUnits == 0)
        return std::u16string{};
    const auto ReadUnit = [&](std::size_t Index)
    {
        const auto Byte = Index * Layout.UnitSize;
        const auto Low = std::to_integer<unsigned>(Bytes[Byte]);
        const auto High = Layout.UnitSize == 2 ? std::to_integer<unsigned>(Bytes[Byte + 1]) : 0u;
        return static_cast<char16_t>(Low | (High << 8));
    };
    if (ReadUnit(Layout.NumUnits - 1) != 0)
        return std::nullopt;
    std::u16string Result(Layout.NumUnits - 1, u'\0');
    for (std::size_t Index = 0; Index < Result.size(); ++Index)
        Result[Index] = ReadUnit(Index);
    return Result;
}

std::optional<FEncodedArchiveString> EncodeArchiveString(std::u16string_view Text, bool bForceUnicode)
{
    if (Text.empty())
        return FEncodedArchiveString{0, {}};
    if (Text.size() >= static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()))
        return std::nullopt;
    const bool bWide = bForceUnicode || std::ranges::any_of(Text, [](char16_t Unit) { return Unit > 0xff; });
    const auto NumUnits = static_cast<std::int32_t>(Text.size() + 1);
    const std::size_t UnitSize = bWide ? 2 : 1;
    const auto NumBytes = static_cast<std::size_t>(NumUnits) * UnitSize;
    if (NumBytes > static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()))
        return std::nullopt;
    FEncodedArchiveString Result{bWide ? -NumUnits : NumUnits, std::vector<std::byte>(NumBytes)};
    for (std::size_t Index = 0; Index < Text.size(); ++Index)
    {
        const auto Unit = Text[Index];
        Result.Bytes[Index * UnitSize] = static_cast<std::byte>(Unit & 0xff);
        if (bWide)
            Result.Bytes[Index * UnitSize + 1] = static_cast<std::byte>(Unit >> 8);
    }
    return Result;
}
}

FArchive::FArchive(EArchiveMode InMode, bool bInPersistent) noexcept
    : Mode(InMode), bIsPersistent(bInPersistent), bSwapBytes(bInPersistent && std::endian::native == std::endian::big) {}

FArchive& FArchive::ByteOrderSerialize(void* Data, std::size_t Num)
{
    Detail::SerializeByteOrder(Data, Num, bSwapBytes,
        [this](void* Value, std::size_t Length) { Serialize(Value, Length); });
    return *this;
}

void FArchive::ThrowIfError() const
{
    if (IsError())
        throw std::runtime_error("Archive serialization failed");
}

std::size_t FArchive::ReadArrayCount(std::size_t MinElementBytes)
{
    if (MinElementBytes == 0)
        throw std::invalid_argument("Archive array count requires a nonzero minimum element size");
    const auto Count = Read<std::int32_t>();
    if (Count < 0 || static_cast<std::size_t>(Count) > Remaining() / MinElementBytes)
    {
        MarkError();
        throw std::runtime_error("Invalid archive array count");
    }
    return static_cast<std::size_t>(Count);
}

FMemoryReader::FMemoryReader(std::span<const std::byte> InBytes, bool bInPersistent) noexcept
    : FArchive(EArchiveMode::Loading, bInPersistent), Bytes(InBytes) {}

void FMemoryReader::Seek(std::size_t Pos) noexcept
{
    if (Pos <= TotalSize())
        Offset = Pos;
    else
        MarkError();
}

void FMemoryReader::Serialize(void* Data, std::size_t Num)
{
    if (Num != 0 && !IsError() && !Detail::CopyMemoryArchive(Bytes, Offset, Data, Num))
        MarkError();
}

std::span<const std::byte> FMemoryReader::TakeBytes(std::size_t Num)
{
    std::span<const std::byte> Range;
    if (!IsError() && !Detail::TakeMemoryRange(Bytes, Offset, Num, Range))
        MarkError();
    ThrowIfError();
    return Range;
}

std::span<const std::byte> FMemoryReader::ReadStringPayload(std::size_t Num, std::vector<std::byte>&)
{
    return TakeBytes(Num);
}

FMemoryWriter::FMemoryWriter(std::vector<std::byte>& InBytes, bool bInPersistent) noexcept
    : FArchive(EArchiveMode::Saving, bInPersistent), Bytes(InBytes) {}

void FMemoryWriter::Serialize(void* Data, std::size_t Num)
{
    if (IsError())
        return;
    const auto Ensure = [this](std::size_t Size)
    {
        if (Size > Bytes.size())
            Bytes.resize(Size);
        return Bytes.data();
    };
    if (!Detail::WriteMemoryArchive(Offset, Data, Num, Bytes.max_size(), Ensure))
        MarkError();
}

std::span<const std::byte> FArchive::ReadStringPayload(std::size_t Num, std::vector<std::byte>& Buffer)
{
    Buffer.resize(Num);
    Serialize(Buffer.data(), Num);
    ThrowIfError();
    return Buffer;
}

void FArchive::RefuseRead()
{
    throw std::logic_error("Cannot read from a saving archive");
}

std::u16string FArchive::ReadString()
{
    const auto SignedNum = Read<std::int32_t>();
    if (const auto Layout = Detail::GetFStringArchiveLayout(SignedNum, Remaining()))
    {
        std::vector<std::byte> Scratch;
        if (auto Result = Detail::DecodeArchiveString(*Layout, ReadStringPayload(Layout->NumBytes(), Scratch)))
            return std::move(*Result);
    }
    MarkError();
    throw std::runtime_error("Invalid archive string payload");
}

void FArchive::WriteString(std::u16string_view Text)
{
    if (!IsSaving())
        throw std::logic_error("Cannot write an FString to a loading archive");
    auto Encoded = Detail::EncodeArchiveString(Text, IsForcingUnicode());
    if (!Encoded)
        MarkError();
    ThrowIfError();
    *this << Encoded->SignedNum;
    if (!Encoded->Bytes.empty())
        Serialize(Encoded->Bytes.data(), Encoded->Bytes.size());
    ThrowIfError();
}

FArchive& operator<<(FArchive& Ar, std::u16string& Value)
{
    if (Ar.IsLoading())
        Value = Ar.ReadString();
    else
        Ar.WriteString(Value);
    return Ar;
}
}
