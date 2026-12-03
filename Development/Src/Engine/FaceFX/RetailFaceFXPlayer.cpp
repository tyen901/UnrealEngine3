#include "RetailFaceFXPlayer.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <unordered_map>

namespace UE3::FaceFX
{
namespace
{
enum ENodeType : std::int32_t { Combiner = 0, BonePose = 4 };
enum EInputOperation : std::int32_t { Sum = 0, Multiply = 1 };
enum ELinkFunction : std::int32_t { LinearLink = 1, Negate = 5 };
constexpr float SphericalBlendDot = 0.55f;

float EvalCurve(const FCurve& Curve, float Time)
{
	const auto& Keys = Curve.Keys;
	if (Keys.empty()) return 0.f;
	if (Time <= Keys.front().Time) return Keys.front().Value;
	const auto Next = std::upper_bound(Keys.begin(), Keys.end(), Time,
		[](float Position, const FKey& Key) { return Position < Key.Time; });
	if (Next == Keys.end()) return Keys.back().Value;
	const FKey& A = *(Next - 1);
	const FKey& B = *Next;
	const float Duration = B.Time - A.Time;
	const float Alpha = (Time - A.Time) / Duration;
	if (Curve.Interpolation == EInterpolation::Linear) return A.Value + (B.Value - A.Value) * Alpha;
	const float Leave = A.LeaveSlope * Duration;
	const float Arrive = B.ArriveSlope * Duration;
	const float Alpha2 = Alpha * Alpha;
	const float Alpha3 = Alpha2 * Alpha;
	return (2.f * Alpha3 - 3.f * Alpha2 + 1.f) * A.Value
		+ (Alpha3 - 2.f * Alpha2 + Alpha) * Leave
		+ (Alpha3 - Alpha2) * Arrive + (3.f * Alpha2 - 2.f * Alpha3) * B.Value;
}

float EvalLink(const FLink& Link, float Input)
{
	if (Link.Function == Negate) return -Input;
	if (Link.Parameters.size() == 2) return Input * Link.Parameters[0] + Link.Parameters[1];
	if (Link.Parameters.size() == 1) return Input * Link.Parameters[0];
	return Input;
}

using FQuat = std::array<float, 4>;

FQuat Product(const FQuat& A, const FQuat& B)
{
	return {
		A[3] * B[0] + A[0] * B[3] + A[1] * B[2] - A[2] * B[1],
		A[3] * B[1] - A[0] * B[2] + A[1] * B[3] + A[2] * B[0],
		A[3] * B[2] + A[0] * B[1] - A[1] * B[0] + A[2] * B[3],
		A[3] * B[3] - A[0] * B[0] - A[1] * B[1] - A[2] * B[2]
	};
}

float Dot(const FQuat& A, const FQuat& B)
{
	return A[0] * B[0] + A[1] * B[1] + A[2] * B[2] + A[3] * B[3];
}

FQuat Blend(FQuat& Reference, const FQuat& Pose, float Weight)
{
	float AngleDot = Dot(Reference, Pose);
	if (AngleDot < 0.f)
	{
		for (float& Component : Reference) Component = -Component;
		AngleDot = -AngleDot;
	}
	float RefWeight = 1.f - Weight;
	float PoseWeight = Weight;
	if (AngleDot <= SphericalBlendDot)
	{
		const float Angle = std::acos(AngleDot);
		const float Reciprocal = 1.f / std::sin(Angle);
		RefWeight = std::sin(RefWeight * Angle) * Reciprocal;
		PoseWeight = std::sin(PoseWeight * Angle) * Reciprocal;
	}
	FQuat Result;
	for (std::size_t Axis = 0; Axis < Result.size(); ++Axis)
		Result[Axis] = RefWeight * Reference[Axis] + PoseWeight * Pose[Axis];
	return Result;
}
}

bool FPlayer::Play(const FActor& InActor, const FAnim& InAnim, FPlaybackError& Error)
{
	Stop();
	std::unordered_map<std::string_view, std::size_t> NodeIndices;
	for (std::size_t Index = 0; Index < InActor.Nodes.size(); ++Index)
	{
		const FNode& Node = InActor.Nodes[Index];
		if ((Node.Type != Combiner && Node.Type != BonePose) || Node.Min > Node.Max)
		{
			Error = {"unsupported compiled node", Node.Name, Node.Type};
			return false;
		}
		if (Node.Operation != Sum && Node.Operation != Multiply)
		{
			Error = {"unsupported input operation", Node.Name, Node.Operation};
			return false;
		}
		for (const FLink& Link : Node.Links)
		{
			if ((Link.Function != LinearLink && Link.Function != Negate) || Link.Source < 0 ||
				static_cast<std::size_t>(Link.Source) >= Index)
			{
				Error = {"unsupported or out-of-order compiled link", Node.Name, Link.Function};
				return false;
			}
		}
		NodeIndices.emplace(Node.Name, Index);
	}
	for (const FBone& Bone : InActor.Bones)
	{
		for (const FBonePose& Pose : Bone.Poses)
		{
			if (Pose.Node < 0 || static_cast<std::size_t>(Pose.Node) >= InActor.Nodes.size())
			{
				Error = {"bone pose has no compiled node", Bone.Name, Pose.Node};
				return false;
			}
		}
	}
	for (const FCurve& Curve : InAnim.Curves)
	{
		if (Curve.Interpolation != EInterpolation::Hermite && Curve.Interpolation != EInterpolation::Linear)
		{
			Error = {"unsupported curve interpolation", Curve.Node, static_cast<std::int32_t>(Curve.Interpolation)};
			return false;
		}
		if (!std::is_sorted(Curve.Keys.begin(), Curve.Keys.end(), [](const FKey& A, const FKey& B) { return A.Time < B.Time; }))
		{
			Error = {"out-of-order keys", Curve.Node, 0};
			return false;
		}
		if (!Curve.Keys.empty())
		{
			AnimStart = std::min(AnimStart, Curve.Keys.front().Time);
			AnimEnd = std::max(AnimEnd, Curve.Keys.back().Time);
		}
		if (const auto Node = NodeIndices.find(Curve.Node); Node != NodeIndices.end())
			Tracks.push_back({&Curve, Node->second});
	}
	Actor = &InActor;
	Anim = &InAnim;
	Weights.resize(Actor->Nodes.size());
	Error = {};
	return true;
}

void FPlayer::Stop()
{
	Anim = nullptr;
	Actor = nullptr;
	AnimStart = 0.f;
	AnimEnd = 0.f;
	Tracks.clear();
}

void FPlayer::Sample(float Time)
{
	std::fill(Weights.begin(), Weights.end(), 0.f);
	for (const FTrack& Track : Tracks)
		Weights[Track.NodeIndex] = EvalCurve(*Track.Curve, Time);
	for (std::size_t Index = 0; Index < Actor->Nodes.size(); ++Index)
	{
		const FNode& Node = Actor->Nodes[Index];
		const bool bMultiply = Node.Operation == Multiply;
		float Input = bMultiply && !Node.Links.empty() ? 1.f : 0.f;
		for (const FLink& Link : Node.Links)
		{
			const float Linked = EvalLink(Link, Weights[Link.Source]);
			Input = bMultiply ? Input * Linked : Input + Linked;
		}
		Weights[Index] = std::clamp(Weights[Index] + Input, Node.Min, Node.Max);
	}
}

FBoneTransform FPlayer::GetBone(std::size_t Index) const
{
	const FBone& Bone = Actor->Bones[Index];
	FBoneTransform Output = Bone.Reference;
	FQuat Reference = Bone.Reference.Rotation;
	for (const FBonePose& Pose : Bone.Poses)
	{
		const float Weight = Weights[Pose.Node];
		if (std::abs(Weight) < std::numeric_limits<float>::epsilon()) continue;
		for (std::size_t Axis = 0; Axis < Output.Position.size(); ++Axis)
			Output.Position[Axis] += Weight * Pose.Transform.Position[Axis];
		const FQuat Weighted = Blend(Reference, Pose.Transform.Rotation, Weight);
		Output.Rotation = Product(Product(Weighted, Bone.InverseRotation), Output.Rotation);
	}
	const float Reciprocal = 1.f / std::sqrt(Dot(Output.Rotation, Output.Rotation));
	for (float& Component : Output.Rotation) Component *= Reciprocal;
	return Output;
}
}
