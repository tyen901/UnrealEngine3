#pragma once

#include "RetailFaceFXArchive.h"

namespace UE3::FaceFX
{
struct FPlaybackError
{
	const char* Reason = nullptr;
	std::string Name;
	std::int32_t Type = 0;
};

class FPlayer
{
public:
	bool Play(const FActor& InActor, const FAnim& InAnim, FPlaybackError& Error);
	void Stop();
	bool IsPlaying() const { return Anim != nullptr; }
	const FActor* GetActor() const { return Actor; }
	const FAnim* GetAnimation() const { return Anim; }
	float GetAnimStart() const { return AnimStart; }
	float GetAnimEnd() const { return AnimEnd; }
	void Sample(float Time);
	FBoneTransform GetBone(std::size_t Index) const;

private:
	struct FTrack { const FCurve* Curve; std::size_t NodeIndex; };
	const FActor* Actor = nullptr;
	const FAnim* Anim = nullptr;
	float AnimStart = 0.f;
	float AnimEnd = 0.f;
	std::vector<FTrack> Tracks;
	std::vector<float> Weights;
};
}
