/*
* Copyright 2010 Autodesk, Inc.  All Rights Reserved.
*
* Permission to use, copy, modify, and distribute this software in object
* code form for any purpose and without fee is hereby granted, provided
* that the above copyright notice appears in all copies and that both
* that copyright notice and the limited warranty and restricted rights
* notice below appear in all supporting documentation.
*
* AUTODESK PROVIDES THIS PROGRAM "AS IS" AND WITH ALL FAULTS.
* AUTODESK SPECIFICALLY DISCLAIMS ANY AND ALL WARRANTIES, WHETHER EXPRESS
* OR IMPLIED, INCLUDING WITHOUT LIMITATION THE IMPLIED WARRANTY
* OF MERCHANTABILITY OR FITNESS FOR A PARTICULAR USE OR NON-INFRINGEMENT
* OF THIRD PARTY RIGHTS.  AUTODESK DOES NOT WARRANT THAT THE OPERATION
* OF THE PROGRAM WILL BE UNINTERRUPTED OR ERROR FREE.
*
* In no event shall Autodesk, Inc. be liable for any direct, indirect,
* incidental, special, exemplary, or consequential damages (including,
* but not limited to, procurement of substitute goods or services;
* loss of use, data, or profits; or business interruption) however caused
* and on any theory of liability, whether in contract, strict liability,
* or tort (including negligence or otherwise) arising in any way out
* of such code.
*
* This software is provided to the U.S. Government with the same rights
* and restrictions as described herein.
*/

/*=============================================================================
  Implementation of animation export related functionality from FbxExporter
=============================================================================*/

#include "Engine.h"
#if WITH_FBX
#include "EngineAnimClasses.h"
#include "UnFbxExporter.h"
#include "UnFbxExportMaterial.h"
#include "UnFbxRigExport.h"
#include "UnFbxBoneKeys.h"

namespace UnFbx
{
static const DWORD BoneCubic = UFBXW_KEYFRAME_INTERPOLATION_CUBIC | UFBXW_KEYFRAME_TANGENT_AUTO_LEGACY;
static ufbxw_vec3 BonePosition(FVector V) { V.Y = -V.Y; return ToWriteVector(V); }
static ufbxw_vec3 BoneRotation(FVector V) { V.Y = -V.Y; V.Z = -V.Z; return ToWriteVector(V); }

static ufbxw_node SkeletonPlacement(ufbxw_scene* Scene, const char* Name, const AActor* Owner = NULL, const FRotator* Origin = NULL)
{
	const ufbxw_node Node = ufbxw_create_node(Scene);
	ufbxw_set_name(Scene, Node.id, Name);
	if (Owner)
	{
		const FRotator Rot = Origin ? (FRotationMatrix(Owner->Rotation) * FRotationMatrix(*Origin)).Rotator() : Owner->Rotation;
		ufbxw_node_set_translation(Scene, Node, BonePosition(Owner->Location));
		ufbxw_node_set_rotation(Scene, Node, BoneRotation(Rot.Euler()));
		ufbxw_node_set_scaling(Scene, Node, ToWriteVector(Owner->DrawScale3D * Owner->DrawScale));
	}
	return Node;
}

struct FKeyTimeOrder
{
	static INT Compare(SQWORD A, SQWORD B) { return A < B ? -1 : A != B; }
};

class FSequenceKeys
{
	typedef TMap<SQWORD,FBoneKey> FTrack;
	TArray<FTrack> Tracks;
public:
	explicit FSequenceKeys(INT BoneCount)
	{
		Tracks.Reserve(BoneCount);
		for (INT I = 0; I < BoneCount; ++I) new(Tracks) FTrack;
	}

	UBOOL Add(const USkeletalMesh& Mesh, const UAnimSequence& Seq, FLOAT Begin, FLOAT EndOffset, FLOAT Rate,
		FLOAT StartTime, UBOOL Loop)
	{
		const UAnimSet* Set = Seq.GetAnimSet();
		if (!Set || !Seq.NumFrames) return FALSE;
		const FLOAT End = Seq.SequenceLength - EndOffset;
		const FLOAT Step = Seq.SequenceLength / Seq.NumFrames * Rate;
		const ufbxw_ktime Tick = ToKeyTime(Step);
		if (Begin < End && (!(Step > 0) || Tick <= 0)) return FALSE;

		for (INT I = 0; I < Tracks.Num(); ++I)
		{
			const INT TrackIndex = Set->FindTrackWithName(Mesh.RefSkeleton(I).Name);
			if (TrackIndex == INDEX_NONE) continue;
			ufbxw_ktime Time = ToKeyTime(StartTime);
			for (FLOAT Sample = Begin; Sample < End; Time += Tick)
			{
				FBoneAtom Atom;
				Seq.GetBoneAtom(Atom, TrackIndex, Sample, Loop, TRUE);
				FBoneKey Key;
				Key.Position = BonePosition(Atom.GetTranslation());
				const FQuat Q = Atom.GetRotation();
				if (I)
				{
					const ufbxw_quat Converted = { Q.X, -Q.Y, Q.Z, Q.W };
					Key.Rotation = ufbxw_quat_to_euler(Converted, UFBXW_ROTATION_ORDER_XYZ);
				}
				else Key.Rotation = BoneRotation(Q.Euler());
				const FLOAT Next = Sample + Step;
				if (!(Next > Sample)) return FALSE;
				Key.Flags = Next >= End ? (DWORD)UFBXW_KEYFRAME_CONSTANT : BoneCubic;
				Tracks(I).Set(Time, Key);
				Sample = Next;
			}
		}
		return TRUE;
	}

	void Write(FMeshDocument& Doc, const TArray<ufbxw_node>& Bones)
	{
		for (INT I = 0; I < Tracks.Num(); ++I)
		{
			FTrack& Track = Tracks(I);
			if (!Track.Num()) continue;
			Track.KeySort<FKeyTimeOrder>();
			FBoneCurveWriter Writer(Doc, Bones(I));
			for (FTrack::TConstIterator It(Track); It; ++It) Writer.Add(It.Key(), It.Value());
		}
	}
};

static bool CanExportSequence(const UAnimSequence& Seq)
{
#if UDK
	if ((Seq.GetOutermost()->PackageFlags & PKG_NoExportAllowed) || !Seq.RawAnimationData.Num())
	{
		warnf(NAME_Warning, TEXT("Source data missing for '%s'"), *Seq.GetName());
		return false;
	}
#endif
	return true;
}

void CFbxExporter::ExportAnimSequence(const UAnimSequence* Seq, USkeletalMesh* Mesh, UBOOL ExportMesh)
{
	if (!Document || !Seq || !Mesh) return;
	if (!CanExportSequence(*Seq))
	{
		appMsgf(AMT_OK, *LocalizeUnrealEd("Exporter_Error_SourceDataUnavailable"));
		bFailed = TRUE;
		return;
	}
	const ufbxw_node Base = SkeletonPlacement(Document->Scene, "BaseNode");
	TArray<ufbxw_node> Bones;
	if (!AddSkeleton(*Document, *Mesh, Base, Bones)) { bFailed = TRUE; return; }
	FSequenceKeys Keys(Bones.Num());
	if (!Keys.Add(*Mesh, *Seq, 0, 0, 1, 0, FALSE)) { bFailed = TRUE; return; }
	Keys.Write(*Document, Bones);
	if (ExportMesh) bFailed |= !AddSkinnedGeometry(*Document, *Mesh, Base, Bones);
}

void CFbxExporter::ExportAnimSequencesAsSingle(USkeletalMesh* Mesh, const ASkeletalMeshActor* Actor,
	const FString& Name, const TArray<UAnimSequence*>& Sequences, const TArray<FAnimControlTrackKey>& Controls)
{
	if (!Document || !Mesh || !Sequences.Num() || Sequences.Num() != Controls.Num()) return;
	const ufbxw_node Base = SkeletonPlacement(Document->Scene, TCHAR_TO_UTF8(*Name), Actor);
	TArray<ufbxw_node> Bones;
	if (!AddSkeleton(*Document, *Mesh, Base, Bones)) { bFailed = TRUE; return; }
	FSequenceKeys Keys(Bones.Num());
	bool Missing = false;
	for (INT I = 0; I < Sequences.Num(); ++I)
	{
		const FAnimControlTrackKey& Control = Controls(I);
		if (!Sequences(I)) { bFailed = TRUE; return; }
		if (!CanExportSequence(*Sequences(I))) { Missing = true; continue; }
		if (!Keys.Add(*Mesh, *Sequences(I), Control.AnimStartOffset,
			Control.AnimEndOffset, Control.AnimPlayRate, Control.StartTime, Control.bLooping))
			{ bFailed = TRUE; return; }
	}
	Keys.Write(*Document, Bones);
	if (Missing) appMsgf(AMT_OK, *LocalizeUnrealEd("Exporter_Error_SourceDataUnavailable"));
}

void CFbxExporter::ExportMatineeGroup(USeqAct_Interp* Matinee, USkeletalMeshComponent* Component)
{
	if (!Document || !Matinee || !Matinee->InterpData || !Component || !Component->SkeletalMesh || Matinee->InterpData->InterpLength <= 0) return;
	USkeletalMesh& Mesh = *Component->SkeletalMesh;
	const ufbxw_node Base = SkeletonPlacement(Document->Scene, "MatineeSequence", Component->GetOwner(), &Mesh.RotOrigin);
	TArray<ufbxw_node> Bones;
	if (!AddSkeleton(*Document, Mesh, Base, Bones)) { bFailed = TRUE; return; }
	TArray<FBoneCurveWriter> Writers;
	for (INT I = 0; I < Bones.Num(); ++I) new(Writers) FBoneCurveWriter(*Document, Bones(I));
	for (FLOAT Time = 0; Time <= Matinee->InterpData->InterpLength; Time += 1.f/30.f)
	{
		Matinee->UpdateInterp(Time, TRUE);
		if (Component->LocalAtoms.Num() < Bones.Num()) { bFailed = TRUE; return; }
		for (INT I = 0; I < Bones.Num(); ++I)
		{
			const FBoneAtom& Atom = Component->LocalAtoms(I);
			const FBoneKey Key = { BonePosition(Atom.GetOrigin()), BoneRotation(Atom.GetRotation().Euler()), BoneCubic };
			Writers(I).Add(ToKeyTime(Time), Key);
		}
	}
}
}
#endif
