#include "RetailFaceFXArchive.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <map>
#include <utility>

namespace UE3::FaceFX
{
namespace
{
constexpr std::int32_t ArchiveVersion = 1710;

class FReader
{
public:
	explicit FReader(std::span<const std::uint8_t> InBytes) : Bytes(InBytes) {}

	void ReadDirectory()
	{
		const auto Signature = Consume(4);
		if (Error.Message) return;
		const std::string_view Magic(reinterpret_cast<const char*>(Signature.data()), Signature.size());
		BigEndian = Magic == "ECAF";
		if ((!BigEndian && Magic != "FACE") || Int() != ArchiveVersion)
		{
			Fail("unsupported FaceFX signature or archive version");
			return;
		}
		Text();
		Text();
		Int();
		Unsigned(2);
		std::map<std::string, std::uint32_t> Classes;
		const auto DirectoryCount = Count(8);
		for (std::size_t Section = 0; Section < DirectoryCount && !Error.Message; ++Section)
		{
			Int();
			const auto ClassCount = Count(6);
			for (std::size_t Class = 0; Class < ClassCount && !Error.Message; ++Class)
			{
				auto ClassName = Text();
				if (!Classes.emplace(std::move(ClassName), Unsigned(2)).second) Fail("duplicate FaceFX class name");
			}
		}
		if (!Classes.contains("FxName") || Classes.at("FxName") != 1 ||
			(Classes.contains("FxAnim") && Classes.at("FxAnim") != 6) ||
			(Classes.contains("FxAnimCurve") && Classes.at("FxAnimCurve") != 1))
		{
			Fail("unsupported FaceFX class versions");
		}
		Names = Array<std::string>(4, [&] { return Text(); });
		if (Int() != 0) Fail("unsupported nonempty FaceFX archive object table");
	}

	FAnimSet AnimSet() { return {Name(), Name(), AnimGroup()}; }

	FActor Actor()
	{
		FActor Result;
		Result.Name = Name();
		Result.Bones = Array<FBone>(72, [&]
		{
			FBone Bone{Name(), Transform(), Floats<4>(), Int(), Float(), {}};
			Bone.Poses = Array<FBonePose>(48, [&] { return FBonePose{Int(), Name(), Transform()}; });
			return Bone;
		});
		Result.Nodes = Array<FNode>(36, [&] { return Node(); });
		// Grouped editor descriptors cover the compiled graph in node order.
		for (std::size_t NodeIndex = 0; NodeIndex < Result.Nodes.size() && !Error.Message;)
		{
			Int();
			Int();
			const auto Span = Count(4);
			if (Span > Result.Nodes.size() - NodeIndex)
			{
				Fail("FaceFX editor node span exceeds compiled graph");
				break;
			}
			for (std::size_t Entry = 0; Entry < Span && !Error.Message; ++Entry)
			{
				if (Entry) Int();
				Text();
			}
			NodeIndex += std::max<std::size_t>(1, Span);
		}
		Int();
		Result.Group = AnimGroup();
		Int();
		const auto Mappings = Count(12);
		for (std::size_t Index = 0; Index < Mappings && !Error.Message; ++Index)
		{
			Name();
			Name();
			Float();
		}
		const auto Phonemes = Count(4);
		for (std::size_t Index = 0; Index < Phonemes && !Error.Message; ++Index) Name();
		return Result;
	}

	FArchiveError Finish()
	{
		if (Offset != Bytes.size()) Fail("unconsumed FaceFX archive data");
		return Error;
	}

private:
	void Fail(const char* Message) { if (!Error.Message) Error = {Offset, Message}; }

	std::span<const std::uint8_t> Consume(std::size_t Size)
	{
		if (Error.Message) return {};
		if (Size > Bytes.size() - Offset)
		{
			Fail("truncated FaceFX archive");
			return {};
		}
		const auto Data = Bytes.subspan(Offset, Size);
		Offset += Size;
		return Data;
	}

	std::uint32_t Unsigned(std::size_t Width)
	{
		const auto Data = Consume(Width);
		std::uint32_t Value = 0;
		for (std::size_t Index = 0; Index < Data.size(); ++Index)
			Value = (Value << 8) | Data[BigEndian ? Index : Data.size() - 1 - Index];
		return Value;
	}

	std::int32_t Int() { return std::bit_cast<std::int32_t>(Unsigned(4)); }

	float Float()
	{
		const auto Value = std::bit_cast<float>(Unsigned(4));
		if (!std::isfinite(Value)) Fail("nonfinite FaceFX float");
		return Value;
	}

	std::size_t Count(std::size_t MinimumSize)
	{
		const auto Size = Int();
		if (Size < 0 || static_cast<std::size_t>(Size) > (Bytes.size() - Offset) / MinimumSize)
		{
			Fail("invalid FaceFX array extent");
			return 0;
		}
		return static_cast<std::size_t>(Size);
	}

	std::string Text()
	{
		const auto Data = Consume(Count(1));
		return Data.empty() ? std::string{} : std::string(reinterpret_cast<const char*>(Data.data()), Data.size());
	}

	std::string Name()
	{
		const auto Index = Int();
		if (Index < 0 || static_cast<std::size_t>(Index) >= Names.size())
		{
			Fail("invalid FaceFX name index");
			return {};
		}
		return Names[Index];
	}

	template<typename T, typename Read>
	std::vector<T> Array(std::size_t MinimumSize, Read ReadOne)
	{
		const auto Size = Count(MinimumSize);
		std::vector<T> Items;
		Items.reserve(Size);
		for (std::size_t Index = 0; Index < Size && !Error.Message; ++Index) Items.push_back(ReadOne());
		return Items;
	}

	template<std::size_t N>
	std::array<float, N> Floats()
	{
		std::array<float, N> Result;
		for (auto& Value : Result) Value = Float();
		return Result;
	}

	FBoneTransform Transform() { return {Floats<3>(), Floats<4>(), Floats<3>()}; }

	FNode Node()
	{
		FNode Result{Int(), Name(), Float(), Float(), Float(), Float(), Int(), {}, {}};
		Result.Links = Array<FLink>(12, [&] { return FLink{Int(), Int(), Array<float>(4, [&] { return Float(); })}; });
		Result.Parameters = Array<FParameter>(20, [&]
		{
			FParameter Param{Name(), Int(), Int(), Float(), Int(), {}};
			if (Param.Type == 3) Param.Text = Text();
			return Param;
		});
		return Result;
	}

	FAnimGroup AnimGroup() { return {Name(), Array<FAnim>(28, [&] { return Anim(); })}; }

	FAnim Anim()
	{
		FAnim Result;
		Result.Name = Name();
		Result.Curves = Array<FCurve>(8, [&] { return FCurve{Name(), static_cast<EInterpolation>(Int()), {}}; });
		auto PackedKeys = Array<FKey>(16, [&] { return FKey{Float(), Float(), Float(), Float()}; });
		if (!PackedKeys.empty() && !Error.Message)
		{
			if (Count(4) != Result.Curves.size()) Fail("incomplete FaceFX curve key table");
			auto Next = PackedKeys.begin();
			for (auto& Curve : Result.Curves)
			{
				if (Error.Message) break;
				const auto Size = Int();
				if (Size < 0 || Size > PackedKeys.end() - Next)
				{
					Fail("invalid FaceFX curve key range");
					break;
				}
				Curve.Keys.assign(Next, Next + Size);
				Next += Size;
			}
			if (Next != PackedKeys.end()) Fail("unassigned FaceFX curve keys");
		}
		Result.FadeIn = Float();
		Result.FadeOut = Float();
		Result.BoneWeights = Array<FBoneWeight>(8, [&] { return FBoneWeight{Name(), Float()}; });
		Result.CuePath = Text();
		Result.CueId = Text();
		Result.CueIndex = Int();
		return Result;
	}

	std::span<const std::uint8_t> Bytes;
	std::size_t Offset = 0;
	bool BigEndian = false;
	FArchiveError Error;
	std::vector<std::string> Names;
};

template<typename T, typename Read>
bool ReadArchive(std::span<const std::uint8_t> Bytes, T& Result, FArchiveError& Error, Read ReadBody)
{
	FReader Reader(Bytes);
	Reader.ReadDirectory();
	T Body = (Reader.*ReadBody)();
	Error = Reader.Finish();
	if (Error.Message) return false;
	Result = std::move(Body);
	return true;
}
}

void FAnim::GetTimeRange(float& Start, float& End) const
{
	Start = 0.f;
	End = 0.f;
	for (const FCurve& Curve : Curves)
	{
		if (!Curve.Keys.empty())
		{
			Start = std::min(Start, Curve.Keys.front().Time);
			End = std::max(End, Curve.Keys.back().Time);
		}
	}
}

const FAnim* FAnimGroup::FindAnim(std::string_view AnimName) const
{
	const auto Match = std::find_if(Anims.begin(), Anims.end(), [&](const FAnim& Anim) { return Anim.Name == AnimName; });
	return Match == Anims.end() ? nullptr : &*Match;
}

bool ReadActor(std::span<const std::uint8_t> Bytes, FActor& Actor, FArchiveError& Error)
{
	return ReadArchive(Bytes, Actor, Error, &FReader::Actor);
}

bool ReadAnimSet(std::span<const std::uint8_t> Bytes, FAnimSet& AnimSet, FArchiveError& Error)
{
	return ReadArchive(Bytes, AnimSet, Error, &FReader::AnimSet);
}
}
