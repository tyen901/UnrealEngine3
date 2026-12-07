// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
#include "EnginePrivate.h"
#include "UnSkeletalMesh.h"
#include "EngineAnimClasses.h"
#include "SkelImport.h"
#include "UnFbxAssetExport.h"
#include "UnFbxMorphShape.h"
#include "UnFbxSkeletalImport.h"
#include "UnFbxSkeletalSource.h"
#include "UnFbxSourceData.h"
#include "UnSkeletalMeshImport.h"

#if UE3_RETAIL_TD
namespace UnFbx
{
namespace
{
const TCHAR* const SourcePathKey = TEXT("SkeletalMeshSourceFile");

const ufbx_node* LoadSkin(FSourceScene& Source, const FString& Filename, FFeedbackContext& Warn)
{
	ufbx_error Error;
	if (!Source.Load(TCHAR_TO_UTF8(*Filename), ESceneContent::Full, &Error))
	{
		char Message[512];
		ufbx_format_error(Message, sizeof(Message), &Error);
		Warn.Logf(NAME_Error, TEXT("%s: %s"), *Filename, UTF8_TO_TCHAR(Message));
		return NULL;
	}
	const ufbx_scene& Scene = *Source.Get();
	if (Scene.meshes.count != 1 || Scene.meshes.data[0]->instances.count != 1 ||
		Scene.meshes.data[0]->skin_deformers.count != 1)
	{
		Warn.Logf(NAME_Error, TEXT("Expected one skinned mesh in %s"), *Filename);
		return NULL;
	}
	return Scene.meshes.data[0]->instances.data[0];
}

FVector UnrealDelta(const ufbx_vec3& V) { return FVector(FLOAT(V.x), FLOAT(-V.y), FLOAT(V.z)); }
}

USkeletalMesh* ImportAuthoredSkeletalMesh(UObject* Outer, FName Name, EObjectFlags Flags,
	const FString& Filename, INT LODCount, FFeedbackContext& Warn)
{
	USkeletalMesh* Mesh = NULL;
	for (INT L = 0; L < LODCount; ++L)
	{
		FSourceScene Source;
		const FString File = SkeletalLODFile(Filename, L);
		const ufbx_node* Node = LoadSkin(Source, File, Warn);
		if (!Node) return NULL;
		FSkeletalMeshBinaryImport Data;
		FSourceSkeleton Skeleton;
		UBOOL ChangedReferencePose = FALSE;
		TArray<const ufbx_node*> Meshes;
		Meshes.AddItem(Node);
		TArray<INT> Slots;
		TArray<UMaterialInterface*> Materials;
		if (!Node->materials.count || Node->materials.count > MAXBYTE + 1) return NULL;
		Materials.AddZeroed(INT(Node->materials.count));
		for (INT I = 0; I < Materials.Num(); ++I) Slots.AddItem(I);
		if (!Skeleton.Build(*Source.Get(), Meshes, FALSE, FALSE, Data, ChangedReferencePose, FALSE) ||
			!AppendSkeletalGeometry(*Node, NULL, Slots, TRUE, FALSE, Data) ||
			!Skeleton.AppendInfluences(*Node, 0, Data) || !Data.Influences.Num()) return NULL;
		TArray<FName> BoneNames;
		for (INT B = 0; B < Skeleton.OrderedBones().Num(); ++B)
			BoneNames.AddItem(FName(UTF8_TO_TCHAR(Skeleton.OrderedBones()(B)->name.data)));
		USkeletalMesh* Lod = ConstructObject<USkeletalMesh>(USkeletalMesh::StaticClass(),
			L ? UObject::GetTransientPackage() : Outer, L ? FName(NAME_None) : Name, L ? RF_Transient : Flags);
		if (!Lod) return NULL;
		Lod->PreEditChange(NULL);
		if (!BuildSkeletalMeshFromImportData(Lod, Data, NULL, FALSE, &Materials, &BoneNames, 0)) return NULL;
		for (INT B = 0; B < Lod->RefSkeleton.Num(); ++B)
		{
			FMeshBone& Bone = Lod->RefSkeleton(B);
			const ufbx_props& Props = Skeleton.OrderedBones()(B)->props;
			Bone.Flags = DWORD(ufbx_find_int(&Props, "UE3_BoneFlags", Bone.Flags));
			Bone.BoneColor.DWColor() = DWORD(ufbx_find_int(&Props, "UE3_BoneColor", Bone.BoneColor.DWColor()));
		}
		if (!Mesh) Mesh = Lod;
		else if (!UE3::RetailEditor::AppendSkeletalMeshLOD(*Mesh, *Lod, Slots)) return NULL;
	}
	if (Mesh)
	{
		Mesh->CalculateInvRefMatrices();
		Mesh->GetOutermost()->GetMetaData()->SetValue(Mesh, SourcePathKey, *GFileManager->ConvertToRelativePath(*Filename));
	}
	return Mesh;
}

UBOOL ImportAuthoredMorphTargets(UMorphTargetSet& Set, FFeedbackContext& Warn)
{
	if (!Set.Targets.Num()) return TRUE;
	USkeletalMesh* Base = Set.BaseSkelMesh;
	if (!Base) return FALSE;
	const FString Filename = Base->GetOutermost()->GetMetaData()->GetValue(Base, SourcePathKey);
	if (!Filename.Len()) return FALSE;
	TMap<FName, UMorphTarget*> ByName;
	for (INT I = 0; I < Set.Targets.Num(); ++I)
	{
		UMorphTarget* T = Set.Targets(I);
		if (!T || ByName.Find(T->GetFName())) return FALSE;
		ByName.Set(T->GetFName(), T);
		T->MorphLODModels.Empty();
	}
	for (INT L = 0; L < Base->LODModels.Num(); ++L)
	{
		FSourceScene Scene;
		const ufbx_node* Node = LoadSkin(Scene, SkeletalLODFile(Filename, L), Warn);
		if (!Node) return FALSE;
		const ufbx_blend_deformer* Deformer = NULL;
		for (size_t D = 0; D < Node->mesh->blend_deformers.count; ++D)
		{
			const ufbx_blend_deformer* Candidate = Node->mesh->blend_deformers.data[D];
			if (Set.GetPathName() == UTF8_TO_TCHAR(Candidate->name.data))
			{
				if (Deformer) return FALSE;
				Deformer = Candidate;
			}
		}
		if (!Deformer)
		{
			if (L) continue;
			Warn.Logf(NAME_Error, TEXT("FBX has no morph set %s in %s"), *Set.GetPathName(), *Filename);
			return FALSE;
		}
		FStaticLODModel& Lod = Base->LODModels(L);
		if ((UINT)Lod.LegacyRawPointIndices.GetElementCount() != Lod.NumVertices || Lod.NumVertices > MAXWORD + 1) return FALSE;
		// FBX control points keep the cooked render vertex order. UE3 may reorder or split
		// them when building editor geometry. Remap both position and normal deltas.
		TMultiMap<INT, INT> PointToVertices;
		const WORD* Points = (const WORD*)Lod.LegacyRawPointIndices.Lock(LOCK_READ_ONLY);
		for (UINT V = 0; V < Lod.NumVertices; ++V) PointToVertices.Add(Points[V], INT(V));
		Lod.LegacyRawPointIndices.Unlock();
		for (size_t C = 0; C < Deformer->channels.count; ++C)
		{
			const ufbx_blend_channel* Channel = Deformer->channels.data[C];
			UMorphTarget** Found = ByName.Find(FName(UTF8_TO_TCHAR(Channel->name.data)));
			if (!Found || !Channel->target_shape || (*Found)->MorphLODModels.Num() != L) return FALSE;
			const ufbx_blend_shape& Shape = *Channel->target_shape;
			FMorphTargetLODModel& Model = *new((*Found)->MorphLODModels) FMorphTargetLODModel;
			const UINT BasePoints = UINT(Node->mesh->num_vertices);
			const UINT OriginalBase = UINT(ufbx_find_int(&Channel->props, SourceBaseCountProperty, BasePoints));
			Model.NumBaseMeshVerts = OriginalBase == BasePoints ? Lod.NumVertices : OriginalBase;
			TArray<INT> Mapped;
			for (size_t K = 0; K < Shape.num_offsets; ++K)
			{
				Mapped.Empty();
				PointToVertices.MultiFind(Shape.offset_vertices.data[K], Mapped);
				if (!Mapped.Num()) return FALSE;
				for (INT J = 0; J < Mapped.Num(); ++J)
				{
					FMorphTargetVertex& V = *new(Model.Vertices) FMorphTargetVertex;
					V.PositionDelta = UnrealDelta(Shape.position_offsets.data[K]);
					V.TangentZDelta = Shape.normal_offsets.count ? UnrealDelta(Shape.normal_offsets.data[K]) : FVector(0,0,0);
					V.SourceIdx = WORD(Mapped(J));
				}
			}
			const ufbx_blend_shape* Unbound = ufbx_as_blend_shape(ufbx_find_prop_element(
				&Channel->element, UnboundShapeProperty, UFBX_ELEMENT_BLEND_SHAPE));
			if (Unbound)
			{
				for (size_t K = 0; K < Unbound->num_offsets; ++K)
				{
					const UINT SourceId = Unbound->offset_vertices.data[K];
					if (SourceId < BasePoints) return FALSE;
					// Preserve the shipped ID unless a changed editor topology now uses it.
					const UINT Id = SourceId < Lod.NumVertices ? Lod.NumVertices + (SourceId - BasePoints) : SourceId;
					if (Id > MAXWORD) return FALSE;
					FMorphTargetVertex& V = *new(Model.Vertices) FMorphTargetVertex;
					V.SourceIdx = WORD(Id);
					V.PositionDelta = UnrealDelta(Unbound->position_offsets.data[K]);
					V.TangentZDelta = Unbound->normal_offsets.count ? UnrealDelta(Unbound->normal_offsets.data[K]) : FVector(0,0,0);
				}
			}
			struct FByVertex { static INT Compare(const FMorphTargetVertex& A, const FMorphTargetVertex& B) { return INT(A.SourceIdx) - INT(B.SourceIdx); } };
			Sort<FMorphTargetVertex, FByVertex>(Model.Vertices.GetData(), Model.Vertices.Num());
		}
	}
	for (INT I = 0; I < Set.Targets.Num(); ++I)
		if (!Set.Targets(I)->MorphLODModels.Num()) return FALSE;
	return TRUE;
}
}
#endif
