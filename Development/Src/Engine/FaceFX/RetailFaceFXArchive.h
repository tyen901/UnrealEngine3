#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace UE3::FaceFX
{
struct FKey { float Time, Value, ArriveSlope, LeaveSlope; };
enum class EInterpolation : std::int32_t { Hermite, Linear };
struct FCurve
{
	std::string Node;
	EInterpolation Interpolation;
	std::vector<FKey> Keys;
};
struct FBoneWeight { std::string Bone; float Weight; };
struct FAnim
{
	std::string Name;
	std::vector<FCurve> Curves;
	float FadeIn, FadeOut;
	std::vector<FBoneWeight> BoneWeights;
	std::string CuePath, CueId;
	std::int32_t CueIndex;

	void GetTimeRange(float& Start, float& End) const;
};
struct FAnimGroup
{
	std::string Name;
	std::vector<FAnim> Anims;
	const FAnim* FindAnim(std::string_view AnimName) const;
};
struct FAnimSet { std::string Name, Actor; FAnimGroup Group; };
struct FBoneTransform
{
	std::array<float, 3> Position;
	std::array<float, 4> Rotation;
	std::array<float, 3> Scale;
};
struct FBonePose { std::int32_t Node; std::string Bone; FBoneTransform Transform; };
struct FBone
{
	std::string Name;
	FBoneTransform Reference;
	std::array<float, 4> InverseRotation;
	std::int32_t ClientIndex;
	float Weight;
	std::vector<FBonePose> Poses;
};
struct FLink { std::int32_t Source, Function; std::vector<float> Parameters; };
struct FParameter
{
	std::string Name;
	std::int32_t Type, Integer;
	float Number;
	std::int32_t Flag;
	std::string Text;
};
struct FNode
{
	std::int32_t Type;
	std::string Name;
	float Min, MinInverse, Max, MaxInverse;
	std::int32_t Operation;
	std::vector<FLink> Links;
	std::vector<FParameter> Parameters;
};
struct FActor
{
	std::string Name;
	std::vector<FBone> Bones;
	std::vector<FNode> Nodes;
	FAnimGroup Group;
	std::uint64_t BoneLinkRevision = 0;
};
struct FArchiveError { std::size_t Offset = 0; const char* Message = nullptr; };

bool ReadActor(std::span<const std::uint8_t> Bytes, FActor& Actor, FArchiveError& Error);
bool ReadAnimSet(std::span<const std::uint8_t> Bytes, FAnimSet& AnimSet, FArchiveError& Error);
}
