#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace UE3::Core
{
namespace Detail
{
template <typename Transfer>
void SerializeByteOrder(void* Value, std::size_t Num, bool bSwap, Transfer Serialize)
{
    if (bSwap)
    {
        auto* Bytes = static_cast<std::byte*>(Value);
        while (Num != 0)
            Serialize(Bytes + --Num, 1);
    }
    else
        Serialize(Value, Num);
}

bool CopyMemoryArchive(std::span<const std::byte> Bytes, std::size_t& Offset,
    void* Data, std::size_t Num) noexcept;

template <typename EnsureStorage>
bool WriteMemoryArchive(std::size_t& Offset, const void* Data, std::size_t Num,
    std::size_t MaxSize, EnsureStorage Ensure)
{
    if (Offset > MaxSize || Num > MaxSize - Offset)
        return false;
    const auto End = Offset + Num;
    auto* const Bytes = Ensure(End);
    if (Num != 0)
        std::memcpy(Bytes + Offset, Data, Num);
    Offset = End;
    return true;
}

struct FStringArchiveLayout
{
    std::size_t NumUnits;
    std::size_t UnitSize;
    std::size_t NumBytes() const noexcept { return NumUnits * UnitSize; }
};

std::optional<FStringArchiveLayout> GetFStringArchiveLayout(std::int32_t SignedNum,
    std::size_t MaxBytes, std::size_t MaxUnits = std::numeric_limits<std::size_t>::max()) noexcept;
std::optional<std::u16string> DecodeArchiveString(FStringArchiveLayout Layout, std::span<const std::byte> Bytes);

struct FEncodedArchiveString
{
    std::int32_t SignedNum;
    std::vector<std::byte> Bytes;
};
std::optional<FEncodedArchiveString> EncodeArchiveString(std::u16string_view Text, bool bForceUnicode);
}

template <typename T>
concept ArchiveScalar = (std::is_integral_v<T> && !std::is_same_v<T, bool>) || std::is_floating_point_v<T>;

enum class EArchiveMode { Loading, Saving };

class FArchive
{
public:
    virtual ~FArchive() = default;
    virtual void Serialize(void* Data, std::size_t Num) = 0;
    virtual void Seek(std::size_t Pos) noexcept = 0;
    virtual std::size_t Tell() const noexcept = 0;
    virtual std::size_t TotalSize() const noexcept = 0;

    bool IsLoading() const noexcept { return Mode == EArchiveMode::Loading; }
    bool IsSaving() const noexcept { return Mode == EArchiveMode::Saving; }
    bool IsError() const noexcept { return bIsError; }
    bool ForceByteSwapping() const noexcept { return bSwapBytes; }
    void SetByteSwapping(bool bSwap) noexcept { bSwapBytes = bSwap; }
    bool IsPersistent() const noexcept { return bIsPersistent; }
    bool IsForcingUnicode() const noexcept { return bForceUnicode; }
    void SetForceUnicode(bool bForce) noexcept { bForceUnicode = bForce; }
    std::size_t Remaining() const noexcept { return Tell() <= TotalSize() ? TotalSize() - Tell() : 0; }
    std::size_t ReadArrayCount(std::size_t MinElementBytes);
    FArchive& ByteOrderSerialize(void* Data, std::size_t Num);
    std::u16string ReadString();
    void WriteString(std::u16string_view Text);
    friend FArchive& operator<<(FArchive& Ar, std::u16string& Value);

    template <ArchiveScalar T>
    friend FArchive& operator<<(FArchive& Ar, T& Out)
    {
        if constexpr (sizeof(T) == 1)
            Ar.Serialize(&Out, 1);
        else
            Ar.ByteOrderSerialize(&Out, sizeof(T));
        return Ar;
    }

    template <ArchiveScalar T>
    T Read()
    {
        if (!IsLoading())
            RefuseRead();
        T Result{};
        *this << Result;
        ThrowIfError();
        return Result;
    }

protected:
    FArchive(EArchiveMode InMode, bool bInPersistent) noexcept;
    virtual std::span<const std::byte> ReadStringPayload(std::size_t Num, std::vector<std::byte>& Buffer);
    void MarkError() noexcept { bIsError = true; }
    void ThrowIfError() const;

private:
    [[noreturn]] static void RefuseRead();
    EArchiveMode Mode;
    bool bIsPersistent;
    bool bSwapBytes;
    bool bForceUnicode = false;
    bool bIsError = false;
};

class FMemoryReader final : public FArchive
{
public:
    explicit FMemoryReader(std::span<const std::byte> InBytes, bool bInPersistent = false) noexcept;
    void Serialize(void* Data, std::size_t Num) override;
    void Seek(std::size_t Pos) noexcept override;
    std::size_t Tell() const noexcept override { return Offset; }
    std::size_t TotalSize() const noexcept override { return Bytes.size(); }
    std::span<const std::byte> UnreadBytes() const noexcept { return Bytes.subspan(Offset); }
    std::span<const std::byte> TakeBytes(std::size_t Num);
private:
    std::span<const std::byte> ReadStringPayload(std::size_t Num, std::vector<std::byte>& Buffer) override;
    std::span<const std::byte> Bytes;
    std::size_t Offset = 0;
};

class FMemoryWriter final : public FArchive
{
public:
    explicit FMemoryWriter(std::vector<std::byte>& InBytes, bool bInPersistent = false) noexcept;
    void Serialize(void* Data, std::size_t Num) override;
    void Seek(std::size_t Pos) noexcept override { Offset = Pos; }
    std::size_t Tell() const noexcept override { return Offset; }
    std::size_t TotalSize() const noexcept override { return Bytes.size(); }

private:
    std::vector<std::byte>& Bytes;
    std::size_t Offset = 0;
};
}
