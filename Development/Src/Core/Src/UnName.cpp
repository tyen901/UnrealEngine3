/*=============================================================================
	UnName.cpp: Unreal global name code.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "UnName.h"
#include "UnCrcTable.h"

#ifdef _WIN32
#include "WindowsNameText.h"
#include <atomic>
#endif

#include <algorithm>
#include <bit>
#include <charconv>
#include <cstddef>
#include <limits>
#include <new>
#include <stdexcept>

namespace
{
constexpr std::array<std::uint32_t, 256> MakeCRCTable()
{
	constexpr std::uint32_t Polynomial = 0x04c11db7u;
	std::array<std::uint32_t, 256> Table{};
	for (std::uint32_t Index = 0; Index < Table.size(); ++Index)
	{
		std::uint32_t CRC = Index << 24;
		for (unsigned Bit = 0; Bit < 8; ++Bit)
		{
			CRC = (CRC << 1) ^ ((CRC & 0x80000000u) != 0 ? Polynomial : 0);
		}
		Table[Index] = CRC;
	}
	return Table;
}
}

constinit const std::array<std::uint32_t, 256> GCRCTable = MakeCRCTable();

namespace UE3::Core
{
namespace
{

constexpr std::size_t SplitNameBufferSize = 128;

constexpr char16_t appToUpper(char16_t C) noexcept
{
	switch (C)
	{
	case 255: return 159;
	case 156: return 140;
	case 240:
	case 247:
		return C;
	default:
		break;
	}

	if ((C >= u'a' && C <= u'z') || (C > 223 && C < 255))
	{
		return static_cast<char16_t>(C - 32);
	}
	return C;
}

std::uint32_t appStrihash(std::u16string_view Data) noexcept
{
	std::uint32_t Hash = 0;
	for (const auto C : Data)
	{
		const std::uint32_t Ch = appToUpper(C);
		Hash = (Hash >> 8) ^ GCRCTable[(Hash ^ Ch) & 0xff];
		Hash = (Hash >> 8) ^ GCRCTable[(Hash ^ (Ch >> 8)) & 0xff];
	}
	return Hash;
}

std::u16string_view NameUntilTerminator(std::u16string_view Name)
{
	return Name.substr(0, Name.find(u'\0'));
}

std::int32_t AddNumber(std::int32_t Number, std::uint32_t Offset) noexcept
{
	return std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(Number) + Offset);
}

}

struct FNameEntry
{
	NAME_INDEX Index;
	std::uint32_t FlagsLow;
	std::uint32_t FlagsHigh;
	FNameEntry* HashNext;

	static std::size_t AllocationSize(std::size_t CodeUnits) noexcept
	{
		return sizeof(FNameEntry) + (CodeUnits + 1) * sizeof(char16_t);
	}

	// In the PC build, the variable-sized UTF-16 name immediately follows the header.
	char16_t* GetUniName() noexcept { return reinterpret_cast<char16_t*>(this + 1); }
	const char16_t* GetUniName() const noexcept { return reinterpret_cast<const char16_t*>(this + 1); }

	std::u16string_view GetNameString() const noexcept { return GetUniName(); }
	std::uint32_t GetNameHash() const noexcept { return appStrihash(GetNameString()); }
};

#if INTPTR_MAX == INT32_MAX
static_assert(sizeof(FNameEntry) == 0x10);
static_assert(offsetof(FNameEntry, HashNext) == 0x0c);
#endif

std::span<const HardcodedName> EngineHardcodedNames() noexcept
{
	static constexpr HardcodedName HardcodedNames[]{
		#define REGISTER_NAME(num,name) {num, u"" #name},
		#include "UnNames.h"
		#undef REGISTER_NAME
	};
	return HardcodedNames;
}

#ifndef UE3_GENERIC_EDITOR
std::span<const HardcodedName> RetailHardcodedNames() noexcept
{
	return EngineHardcodedNames();
}
#endif

void NamePool::FreeNameEntry::operator()(FNameEntry* Entry) const noexcept
{
	std::destroy_at(Entry);
	::operator delete(Entry);
}

NamePool::NamePool(const NameText& InText, std::span<const HardcodedName> HardcodedNames)
	: Text(InText)
{
	for (const auto& Name : HardcodedNames)
	{
		Hardcode(Name);
	}
	if (Names.empty() || !Names[NAME_None] || Names[NAME_None]->GetNameString() != u"None")
	{
		throw std::runtime_error("Retail hardcoded name slot zero must be None");
	}
}

NamePool::~NamePool() = default;

void NamePool::Hardcode(HardcodedName Name)
{
	const auto Spelling = NameUntilTerminator(Name.Spelling);
	if (Name.Index < 0 || Spelling.empty())
	{
		throw std::runtime_error("Invalid retail hardcoded name");
	}
	auto& Hash = NameHash[appStrihash(Spelling) & (NameHash.size() - 1)];
	AddNameEntry(Spelling, Name.Index, Hash);
}

NAME_INDEX NamePool::AddNameEntry(std::u16string_view Spelling, NAME_INDEX Index, FNameEntry*& Hash)
{
	const auto Slot = static_cast<std::size_t>(Index);
	if (Names.size() <= Slot)
	{
		Names.resize(Slot + 1);
	}
	if (Names[Slot])
	{
		throw std::runtime_error("Duplicate retail hardcoded name index");
	}

	const auto AllocationBytes = FNameEntry::AllocationSize(Spelling.size());
	void* Allocation = ::operator new(AllocationBytes);
	auto* Entry = ::new (Allocation) FNameEntry{Index, 0, 0, Hash};
	auto* Terminator = std::uninitialized_copy(Spelling.begin(), Spelling.end(), Entry->GetUniName());
	std::construct_at(Terminator, u'\0');
	Names[Slot].reset(Entry);
	NameEntryBytes += AllocationBytes;
	Hash = Entry;
	return Entry->Index;
}

bool NamePool::SplitNameWithCheck(std::u16string_view& InName, std::int32_t& NewNumber) const
{
	const auto IsDigit = [](char16_t C) { return C >= u'0' && C <= u'9'; };
	auto FirstDigit = InName.size();
	while (FirstDigit > 0 && IsDigit(InName[FirstDigit - 1]))
	{
		--FirstDigit;
	}
	if (FirstDigit == 0 || FirstDigit == InName.size() || InName[FirstDigit - 1] != u'_')
	{
		return false;
	}
	if (InName[FirstDigit] == u'0' && FirstDigit + 1 != InName.size())
	{
		return false;
	}

	NewNumber = Text.Decimal(InName.substr(FirstDigit));
	InName = InName.substr(0, std::min(FirstDigit - 1, SplitNameBufferSize - 1));
	return true;
}

FName NamePool::Make(std::u16string_view InName, std::int32_t InNumber, FindName FindType, bool Split)
{
	InName = NameUntilTerminator(InName);
	std::int32_t TempNumber;
	if (InNumber == NAME_NO_NUMBER_INTERNAL && Split && SplitNameWithCheck(InName, TempNumber))
	{
		InNumber = AddNumber(TempNumber, 1);
	}
	if (InName.empty())
	{
		return {};
	}

	const auto iHash = appStrihash(InName) & (NameHash.size() - 1);
	for (auto* Hash = NameHash[iHash]; Hash; Hash = Hash->HashNext)
	{
		const auto EntryName = Hash->GetNameString();
		if (Text.EqualInsensitive(InName, EntryName))
		{
			if (FindType == FindName::Replace)
			{
				const auto Count = std::min(InName.size(), EntryName.size());
				auto* Out = std::copy_n(InName.data(), Count, Hash->GetUniName());
				*Out = u'\0';
			}
			return {Hash->Index, InNumber};
		}
	}

	if (FindType == FindName::Find)
	{
		return {};
	}
	if (Names.size() > static_cast<std::size_t>(std::numeric_limits<NAME_INDEX>::max()))
	{
		throw std::runtime_error("Retail name table exhausted");
	}
	const auto Index = static_cast<NAME_INDEX>(Names.size());
	return {AddNameEntry(InName, Index, NameHash[iHash]), InNumber};
}

FNameEntry& NamePool::RequireEntry(NAME_INDEX Index) const
{
	const auto& Entry = Names.at(static_cast<std::size_t>(Index));
	if (!Entry)
	{
		throw std::runtime_error("Missing retail name entry");
	}
	return *Entry;
}

std::optional<NameEntryView> NamePool::GetEntry(NAME_INDEX Index) const noexcept
{
	const auto Slot = static_cast<std::size_t>(Index);
	if (Slot >= Names.size() || !Names[Slot])
		return std::nullopt;
	return NameEntryView{Names[Slot]->GetNameString(), GetEntryFlags(Index)};
}

std::size_t NamePool::MaxEntryAllocationSize() noexcept
{
	return FNameEntry::AllocationSize(NAME_SIZE);
}

std::size_t NamePool::EntryAllocationSize(NAME_INDEX Index) const
{
	return FNameEntry::AllocationSize(RequireEntry(Index).GetNameString().size());
}

std::size_t NamePool::GetNameTableMemorySize() const noexcept
{
	return NameEntryBytes + Names.capacity() * sizeof(FNameEntryPtr) + sizeof(NameHash);
}

NameHashStatistics NamePool::GetHashStatistics() const noexcept
{
	// The Win32 HASH command uses its retail entry-size accounting, not allocator overhead.
	constexpr std::size_t ReportedEntryHeaderBytes = 14;
	NameHashStatistics Stats{};
	for (const auto* Bucket : NameHash)
	{
		if (Bucket)
			++Stats.OccupiedBuckets;
		for (const auto* Entry = Bucket; Entry; Entry = Entry->HashNext)
		{
			++Stats.Names;
			Stats.ReportedBytes += ReportedEntryHeaderBytes + Entry->GetNameString().size() * sizeof(char16_t);
		}
	}
	return Stats;
}

std::uint64_t NamePool::GetEntryFlags(NAME_INDEX Index) const
{
	const auto& Entry = RequireEntry(Index);
	return (std::uint64_t{Entry.FlagsHigh} << 32) | Entry.FlagsLow;
}

void NamePool::SetEntryFlags(NAME_INDEX Index, std::uint64_t Flags)
{
	auto& Entry = RequireEntry(Index);
	Entry.FlagsLow |= static_cast<std::uint32_t>(Flags);
	Entry.FlagsHigh |= static_cast<std::uint32_t>(Flags >> 32);
}

void NamePool::ClearEntryFlags(NAME_INDEX Index, std::uint64_t Flags)
{
	auto& Entry = RequireEntry(Index);
	Entry.FlagsLow &= ~static_cast<std::uint32_t>(Flags);
	Entry.FlagsHigh &= ~static_cast<std::uint32_t>(Flags >> 32);
}

bool NamePool::MatchesText(FName Name, std::u16string_view Spelling) const
{
	const auto& Entry = RequireEntry(Name.Index);
	Spelling = NameUntilTerminator(Spelling);
	std::int32_t Number = NAME_NO_NUMBER_INTERNAL;
	std::int32_t Suffix;
	if (SplitNameWithCheck(Spelling, Suffix))
	{
		Number = AddNumber(Suffix, 1u);
	}
	return Name.Number == Number && Text.EqualInsensitive(Spelling, Entry.GetNameString());
}

#ifdef _WIN32
namespace
{
constexpr std::uint64_t LogSuppressionFlag = 0x0000100000000000ull;
constinit std::atomic<const NamePool*> InitializedProcessNames{nullptr};

struct FWindowsProcessNames
{
	WindowsNameText Text;
	NamePool Names{Text};
};

std::u16string FromWindowsName(const wchar_t* Name)
{
	static_assert(sizeof(wchar_t) == sizeof(char16_t));
	const std::wstring_view Spelling(Name);
	return {Spelling.begin(), Spelling.end()};
}
}

NamePool& GetWindowsProcessNamePool()
{
	// Static objects can still use names during shutdown.
	static auto& Names = []() -> NamePool&
	{
		auto& Registry = *new FWindowsProcessNames;
		InitializedProcessNames.store(&Registry.Names, std::memory_order_release);
		return Registry.Names;
	}();
	return Names;
}

const NamePool* Detail::GetInitializedWindowsProcessNamePool() noexcept
{
	return InitializedProcessNames.load(std::memory_order_acquire);
}

bool FName::SafeSuppressed(EName Index)
{
	const auto* Names = Detail::GetInitializedWindowsProcessNamePool();
	return Names && (Names->GetEntryFlags(static_cast<NAME_INDEX>(Index)) & LogSuppressionFlag) != 0;
}

FName::FName(const char* Name, EFindName FindType)
	: FName(WindowsNameText::WidenAnsi(Name).c_str(), FindType)
{
}

FName::FName(const wchar_t* Name, EFindName FindType, bool)
	: FName(GetWindowsProcessNamePool().Make(FromWindowsName(Name), NAME_NO_NUMBER_INTERNAL, FindType))
{
}

FName::FName(const wchar_t* Name, std::int32_t InNumber, EFindName FindType)
	: FName(GetWindowsProcessNamePool().Make(FromWindowsName(Name), InNumber, FindType))
{
}

bool FName::operator==(const wchar_t* Name) const
{
	return GetWindowsProcessNamePool().MatchesText(*this, FromWindowsName(Name));
}

bool FName::IsValid() const noexcept
{
	const auto* Names = Detail::GetInitializedWindowsProcessNamePool();
	return Names && Names->GetEntry(Index).has_value();
}

bool FName::HasAnyFlags(std::uint64_t Flags) const
{
	return (GetWindowsProcessNamePool().GetEntryFlags(Index) & Flags) != 0;
}

void FName::SetFlags(std::uint64_t Flags) const
{
	GetWindowsProcessNamePool().SetEntryFlags(Index, Flags);
}

void FName::ClearFlags(std::uint64_t Flags) const
{
	GetWindowsProcessNamePool().ClearEntryFlags(Index, Flags);
}
#endif

std::u16string NamePool::ToString(FName Name) const
{
	const auto& Entry = RequireEntry(Name.Index);
	std::u16string Out(Entry.GetNameString());
	if (Name.Number != NAME_NO_NUMBER_INTERNAL)
	{
		const auto External = AddNumber(Name.Number, static_cast<std::uint32_t>(-1));
		char Buffer[12];
		const auto End = std::to_chars(Buffer, Buffer + sizeof(Buffer), External).ptr;
		Out.push_back(u'_');
		Out.append(Buffer, End);
	}
	return Out;
}

}
