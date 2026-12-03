#pragma once

#include "UnFbxAnimationSampling.h"

namespace UnFbx
{
struct FSourceMorphCurve
{
	const ufbx_blend_channel* Channel;
	FName Name;
};

struct FSourceAnimationTake
{
	FSourceFrameClock Clock;
	TArray<FSourceMorphCurve> MorphCurves;

	bool Prepare(const ufbx_anim_stack& Stack, const ufbx_node& Root, const TArray<const ufbx_node*>& Meshes,
		bool bImportMorphTracks, int SampleRate);
};

struct FImportedAnimationTracks
{
	TArray<FRawAnimSequenceTrack> Tracks;
	TArray<FCurveTrack> Curves;
	UBOOL bFoundScaledBone = FALSE;
	UBOOL bCompressedCurves = FALSE;

	UBOOL Sample(const ufbx_scene& Scene, const ufbx_anim_stack& Stack, const FSourceAnimationTake& Take,
		const TArray<const ufbx_node*>& Bones, const UAnimSet& Set, const USkeletalMesh& Mesh,
		const TArray<INT>& TrackMap, FFeedbackContext& Warn);
	void Store(UAnimSequence& Sequence, const FSourceFrameClock& Clock);
};
}
