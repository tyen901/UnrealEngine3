/*=============================================================================
	UnName.h: Unreal global name types.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "UnNames.h"

class FString;

namespace UE3::Core
{

using NAME_INDEX = std::int32_t;
inline constexpr std::size_t NAME_SIZE = 1024;
inline constexpr std::int32_t NAME_NO_NUMBER_INTERNAL = 0;
inline constexpr NAME_INDEX NAME_PROBEMIN = 300;
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
inline constexpr NAME_INDEX NAME_PROBEMAX = NAME_PROBEMIN + 64;
#else
inline constexpr NAME_INDEX NAME_PROBEMAX = NAME_PROBEMIN + 32;
#endif

namespace FNameDefs
{
	inline constexpr std::size_t NameHashBucketCount = 4096;
}

enum class FindName
{
	Find,
	Add,
	Replace
};

using EFindName = FindName;
inline constexpr auto FNAME_Find = FindName::Find;
inline constexpr auto FNAME_Add = FindName::Add;
inline constexpr auto FNAME_Replace = FindName::Replace;

struct FName
{
#ifdef _WIN32
	// Native UObject construction initializes reflected properties before placement construction.
	constexpr FName() noexcept = default;
#else
	constexpr FName() noexcept : Index(NAME_None), Number(NAME_NO_NUMBER_INTERNAL) {}
#endif
	constexpr FName(EName Name) noexcept : Index(static_cast<NAME_INDEX>(Name)), Number(NAME_NO_NUMBER_INTERNAL) {}
	constexpr FName(NAME_INDEX InIndex, std::int32_t InNumber) noexcept : Index(InIndex), Number(InNumber) {}

#ifdef _WIN32
	FName(const char* Name, EFindName FindType = FNAME_Add);
	FName(const wchar_t* Name, EFindName FindType = FNAME_Add, bool = true);
	FName(const wchar_t* Name, std::int32_t InNumber, EFindName FindType = FNAME_Add);
	bool operator==(const wchar_t* Name) const;
	bool IsValid() const noexcept;
	int Compare(const FName& Other) const;
	static NAME_INDEX GetMaxNames();
	::FString ToString() const;
	::FString GetNameString() const;
	static std::size_t GetNameTableMemorySize();
	void ToString(::FString& Out) const;
	void AppendString(::FString& Out) const;
	static ::FString SafeString(EName Index, std::int32_t InstanceNumber = NAME_NO_NUMBER_INTERNAL);
	static bool SafeSuppressed(EName Index);
	bool HasAnyFlags(std::uint64_t Flags) const;
	void SetFlags(std::uint64_t Flags) const;
	void ClearFlags(std::uint64_t Flags) const;
#endif

	NAME_INDEX Index;
	std::int32_t Number;

	NAME_INDEX GetIndex() const noexcept { return Index; }
	std::int32_t GetNumber() const noexcept { return Number; }
	bool operator==(const FName&) const noexcept = default;
};

inline std::uint32_t GetTypeHash(FName Name) noexcept
{
	return static_cast<std::uint32_t>(Name.GetIndex());
}

static_assert(sizeof(FName) == 8);

struct HardcodedName
{
	NAME_INDEX Index;
	std::u16string_view Spelling;
};

class NameText
{
public:
	virtual ~NameText() = default;
	virtual bool EqualInsensitive(std::u16string_view A, std::u16string_view B) const = 0;
	virtual std::int32_t Decimal(std::u16string_view Digits) const = 0;
};

std::span<const HardcodedName> EngineHardcodedNames() noexcept;
#ifndef UE3_GENERIC_EDITOR
std::span<const HardcodedName> RetailHardcodedNames() noexcept;
#endif

struct FNameEntry;

struct NameEntryView
{
	std::u16string_view Text;
	std::uint64_t Flags;
};

struct NameHashStatistics
{
	std::size_t Names;
	std::size_t OccupiedBuckets;
	std::size_t ReportedBytes;
};

class NamePool
{
public:
	explicit NamePool(const NameText& Text) : NamePool(Text, EngineHardcodedNames()) {}
	NamePool(const NameText& Text, std::span<const HardcodedName> HardcodedNames);
	~NamePool();

	NamePool(const NamePool&) = delete;
	NamePool& operator=(const NamePool&) = delete;

	FName Make(std::u16string_view Spelling, std::int32_t Number = NAME_NO_NUMBER_INTERNAL,
		FindName FindType = FindName::Add, bool Split = true);
	std::u16string ToString(FName Name) const;
	bool MatchesText(FName Name, std::u16string_view Spelling) const;

	std::size_t EntryCount() const noexcept { return Names.size(); }
	std::optional<NameEntryView> GetEntry(NAME_INDEX Index) const noexcept;
	std::size_t EntryAllocationSize(NAME_INDEX Index) const;
	static std::size_t MaxEntryAllocationSize() noexcept;
	NameHashStatistics GetHashStatistics() const noexcept;
	std::size_t GetNameTableMemorySize() const noexcept;
	std::uint64_t GetEntryFlags(NAME_INDEX Index) const;
	void SetEntryFlags(NAME_INDEX Index, std::uint64_t Flags);
	void ClearEntryFlags(NAME_INDEX Index, std::uint64_t Flags);

private:
	FNameEntry& RequireEntry(NAME_INDEX Index) const;

	struct FreeNameEntry
	{
		void operator()(FNameEntry* Entry) const noexcept;
	};

	using FNameEntryPtr = std::unique_ptr<FNameEntry, FreeNameEntry>;

	void Hardcode(HardcodedName Name);
	NAME_INDEX AddNameEntry(std::u16string_view Spelling, NAME_INDEX Index, FNameEntry*& Hash);
	bool SplitNameWithCheck(std::u16string_view& InName, std::int32_t& NewNumber) const;

	const NameText& Text;
	std::vector<FNameEntryPtr> Names;
	std::size_t NameEntryBytes = 0;
	std::array<FNameEntry*, FNameDefs::NameHashBucketCount> NameHash{};
};

#ifdef _WIN32
NamePool& GetWindowsProcessNamePool();

namespace Detail
{
const NamePool* GetInitializedWindowsProcessNamePool() noexcept;
}
#endif

}
