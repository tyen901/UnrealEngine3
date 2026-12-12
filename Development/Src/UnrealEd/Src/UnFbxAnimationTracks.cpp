#include "Engine.h"
#include "EngineAnimClasses.h"

#if WITH_FBX

#include "UnFbxAnimationTracks.h"
#include "UnFbxMorphTargets.h"
#include "UnFbxRotationCurves.h"

namespace UnFbx
{
bool FSourceAnimationTake::Prepare(const ufbx_anim_stack& Stack, const ufbx_node& Root,
	const TArray<const ufbx_node*>& Meshes, bool bImportMorphTracks, int SampleRate)
{
	FSourceTimeSpan Span = GetSkeletonTimeSpan(Stack, Root);
	if (bImportMorphTracks)
	{
		for (int Index = 0; Index < Meshes.Num(); ++Index)
		{
			const ufbx_mesh* Mesh = Meshes(Index)->mesh;
			if (!Mesh) continue;
			for (size_t D = 0; D < Mesh->blend_deformers.count; ++D)
			{
				const ufbx_blend_deformer& Deformer = *Mesh->blend_deformers.data[D];
				for (size_t C = 0; C < Deformer.channels.count; ++C)
				{
					const ufbx_blend_channel& Channel = *Deformer.channels.data[C];
					const FSourceTimeSpan WeightSpan = GetBlendTimeSpan(Stack, Channel);
					if (!WeightSpan.HasKeys) continue;
					Span.Intersect(WeightSpan);
					FSourceMorphCurve Curve = { &Channel, GetMorphChannelName(Deformer, Channel) };
					MorphCurves.AddItem(Curve);
				}
			}
		}
	}
	if (!Span.HasKeys) Span.Start = Span.Stop = Stack.time_begin;
	return Clock.Set(Span, SampleRate);
}

UBOOL FImportedAnimationTracks::Sample(const ufbx_scene& Scene, const ufbx_anim_stack& Stack,
	const FSourceAnimationTake& Take, const TArray<const ufbx_node*>& Bones, const UAnimSet& Set,
	const USkeletalMesh& Mesh, const TArray<INT>& TrackMap, FFeedbackContext& Warn)
{
	Tracks.AddZeroed(TrackMap.Num());
	for (INT Index = 0; Index < TrackMap.Num(); ++Index)
	{
		FRawAnimSequenceTrack& Track = Tracks(Index);
		if (TrackMap(Index) == INDEX_NONE)
		{
			const INT Bone = Mesh.MatchRefBone(Set.TrackBoneNames(Index));
			if (Bone == INDEX_NONE)
			{
				Warn.Logf(NAME_Error, TEXT("No reference pose for missing FBX track %s."), *Set.TrackBoneNames(Index).ToString());
				return FALSE;
			}
			const VJointPos& Pose = Mesh.RefSkeleton(Bone).BonePos;
			Track.PosKeys.AddItem(Pose.Position);
			FQuat Orientation = Pose.Orientation;
			if (Bone == 0) Orientation.W = -Orientation.W;
			Track.RotKeys.AddItem(Orientation);
		}
		else
		{
			Track.PosKeys.Reserve(Take.Clock.Frames);
			Track.RotKeys.Reserve(Take.Clock.Frames);
		}
	}

	FSourceRotationCurves RotationCurves(Scene, Stack);
	for (INT Frame = 0; Frame < Take.Clock.Frames; ++Frame)
	{
		const double Time = Take.Clock.At(Frame);
		ufbx_error Error;
		ufbx_scene* Sample = RotationCurves.Evaluate(Time, Error);
		if (!Sample)
		{
			char Message[512];
			ufbx_format_error(Message, sizeof(Message), &Error);
			Warn.Logf(NAME_Error, TEXT("FBX animation at %.6f seconds: %s"), Time, UTF8_TO_TCHAR(Message));
			return FALSE;
		}
		for (INT Track = 0; Track < TrackMap.Num(); ++Track)
		{
			const INT Source = TrackMap(Track);
			if (Source == INDEX_NONE) continue;
			const ufbx_node& Node = *Sample->nodes.data[Bones(Source)->typed_id];
			const FSourceAnimationKey Key = GetAnimationKey(Node, Track != 0, Source == 0);
			bFoundScaledBone |= Key.Scaled;
			const ufbx_vec3& T = Key.Position;
			const ufbx_quat& Q = Key.Rotation;
			Tracks(Track).PosKeys.AddItem(FVector(T.x, T.y, T.z));
			FQuat Rotation(Q.x, Q.y, Q.z, Q.w);
			if (Frame) Rotation.EnforceShortestArcWith(Tracks(Track).RotKeys.Last());
			Tracks(Track).RotKeys.AddItem(Rotation);
		}
		ufbx_free_scene(Sample);
	}

	for (INT Index = 0; Index < Take.MorphCurves.Num(); ++Index)
	{
		const FSourceMorphCurve& Source = Take.MorphCurves(Index);
		FCurveTrack& Curve = Curves(Curves.AddZeroed());
		Curve.CurveName = Source.Name;
		Curve.CurveWeights.Reserve(Take.Clock.Frames);
		for (INT Frame = 0; Frame < Take.Clock.Frames; ++Frame)
			Curve.CurveWeights.AddItem(ufbx_evaluate_blend_weight(Stack.anim, Source.Channel, Take.Clock.At(Frame)));
		if (Curve.IsValidCurveTrack())
			bCompressedCurves |= Curve.CompressCurveWeights();
		else
			Curves.Remove(Curves.Num()-1);
	}
	return TRUE;
}

void FImportedAnimationTracks::Store(UAnimSequence& Sequence, const FSourceFrameClock& Clock)
{
	Exchange<FRawAnimSequenceTrack>(Sequence.RawAnimationData, Tracks);
	Exchange<FCurveTrack>(Sequence.CurveData, Curves);
	Sequence.NumFrames = Clock.Frames;
	Sequence.SequenceLength = Clock.Length;
	Sequence.MarkPackageDirty(bCompressedCurves);
}
}

#endif
