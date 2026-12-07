#include "EnginePrivate.h"
#include "UnSkeletalMesh.h"
#include "EngineSkeletalMeshClasses.h"
#include "../../UnrealEd/Inc/UnSkeletalMeshImport.h"
#include "SkeletalMeshReimport.h"
#if UE3_RETAIL_OPEN_FACEFX
#include "UnRetailFaceFX.h"
#elif WITH_FACEFX_SDK
#include "UnFaceFXSupport.h"
#endif

namespace
{
FStaticLODModel* TakeLOD(TIndirectArray<FStaticLODModel>& Models, INT Index)
{
	FStaticLODModel* LOD = &Models(Index);
	Models.Super::Remove(Index);
	return LOD;
}

UBOOL BuildBoneMap(USkeletalMesh& Mesh, const TArray<FMeshBone>& OldBones, TArray<INT>& Map)
{
	if (!OldBones.Num() || !Mesh.RefSkeleton.Num() || Mesh.RefSkeleton(0).Name != OldBones(0).Name)
		return FALSE;
	for (INT I = 0; I < OldBones.Num(); ++I)
	{
		const INT J = Mesh.MatchRefBone(OldBones(I).Name);
		if (I && J != INDEX_NONE &&
			OldBones(OldBones(I).ParentIndex).Name != Mesh.RefSkeleton(Mesh.RefSkeleton(J).ParentIndex).Name)
			return FALSE;
		Map.AddItem(J);
	}
	return TRUE;
}

template<class T>
UBOOL RemapBones(TArray<T>& Bones, const TArray<INT>& Map)
{
	for (INT I = 0; I < Bones.Num(); ++I)
	{
		const INT Old = Bones(I);
		if (!Map.IsValidIndex(Old) || Map(Old) == INDEX_NONE || INT(T(Map(Old))) != Map(Old))
			return FALSE;
		Bones(I) = T(Map(Old));
	}
	return TRUE;
}
IMPLEMENT_COMPARE_CONSTREF(BYTE, SkeletalMeshReimport, { return INT(A) - INT(B); })

UBOOL RemapLODBones(FStaticLODModel& LOD, const TArray<INT>& Map)
{
	if (!RemapBones(LOD.ActiveBoneIndices, Map) || !RemapBones(LOD.RequiredBones, Map))
		return FALSE;
	for (INT I = 0; I < LOD.Chunks.Num(); ++I)
		if (!RemapBones(LOD.Chunks(I).BoneMap, Map))
			return FALSE;
	Sort<USE_COMPARE_CONSTREF(BYTE, SkeletalMeshReimport)>(LOD.RequiredBones.GetData(), LOD.RequiredBones.Num());
	return TRUE;
}
}

UBOOL UE3::RetailEditor::AppendSkeletalMeshLOD(USkeletalMesh& Mesh, USkeletalMesh& ImportedLOD, const TArray<INT>& MaterialMap)
{
	if (!Mesh.LODModels.Num() || Mesh.LODModels.Num() != Mesh.LODInfo.Num() ||
		ImportedLOD.LODModels.Num() != 1 || ImportedLOD.LODInfo.Num() != 1)
		return FALSE;

	FStaticLODModel& LOD = ImportedLOD.LODModels(0);
	for (INT I = 0; I < LOD.Sections.Num(); ++I)
	{
		const INT Material = LOD.Sections(I).MaterialIndex;
		if (!MaterialMap.IsValidIndex(Material) || !Mesh.Materials.IsValidIndex(MaterialMap(Material)))
			return FALSE;
	}
	TArray<INT> BoneMap;
	if (!BuildBoneMap(Mesh, ImportedLOD.RefSkeleton, BoneMap))
		return FALSE;

	ImportedLOD.PreEditChange(NULL);
	if (!RemapLODBones(LOD, BoneMap))
		return FALSE;
	Mesh.LODModels.AddRawItem(TakeLOD(ImportedLOD.LODModels, 0));
	FSkeletalMeshLODInfo& Info = Mesh.LODInfo(Mesh.LODInfo.AddItem(ImportedLOD.LODInfo(0)));
	Info.LODMaterialMap = MaterialMap;
	return TRUE;
}

void FSkeletalMeshReimport::Capture(USkeletalMesh& Mesh)
{
	Mesh.PreEditChange(NULL);
	Sockets = Mesh.Sockets;
	Materials = Mesh.Materials;
	Origin = Mesh.Origin;
	RotOrigin = Mesh.RotOrigin;
	if (Mesh.LODModels.Num() && Mesh.LODModels.Num() == Mesh.LODInfo.Num())
	{
		Skeleton = Mesh.RefSkeleton;
		for (INT I = 1; I < Mesh.LODInfo.Num(); ++I)
			LODInfo.AddItem(Mesh.LODInfo(I));
		while (Mesh.LODModels.Num() > 1)
			LODModels.AddRawItem(TakeLOD(Mesh.LODModels, 1));
	}
	FaceFX = Mesh.FaceFXAsset;
	Mesh.FaceFXAsset = NULL;
	if (FaceFX)
	{
		FaceFX->DefaultSkelMesh = NULL;
#if UE3_RETAIL_OPEN_FACEFX
		UE3::FaceFX::InvalidateBoneLinks(*FaceFX);
#elif WITH_FACEFX_SDK
		if (OC3Ent::Face::FxActor* Actor = FaceFX->GetFxActor())
			Actor->SetShouldClientRelink(TRUE);
#endif
	}
	BoundsPreview = Mesh.BoundsPreviewAsset;
	ForceCPU = Mesh.bForceCPUSkinning;
	PerPolyBones = Mesh.PerPolyCollisionBones;
	ParentPerPolyBones = Mesh.AddToParentPerPolyCollisionBone;
	Guid = Mesh.SkelMeshGUID;
	ClothBones = Mesh.ClothBones;
	BendConstraints = Mesh.bEnableClothBendConstraints;
	Damping = Mesh.bEnableClothDamping;
	COMDamping = Mesh.bUseClothCOMDamping;
	StretchStiffness = Mesh.ClothStretchStiffness;
	BendStiffness = Mesh.ClothBendStiffness;
	Density = Mesh.ClothDensity;
	Thickness = Mesh.ClothThickness;
	ClothDamping = Mesh.ClothDamping;
	Iterations = Mesh.ClothIterations;
	Friction = Mesh.ClothFriction;
}

void FSkeletalMeshReimport::Restore(USkeletalMesh& Mesh)
{
	if (Materials.Num() < Mesh.Materials.Num())
		Materials.AddZeroed(Mesh.Materials.Num() - Materials.Num());
	else if (Materials.Num() > Mesh.Materials.Num())
		Materials.Remove(Mesh.Materials.Num(), Materials.Num() - Mesh.Materials.Num());
	Mesh.Materials = Materials;
	Mesh.Origin = Origin;
	Mesh.RotOrigin = RotOrigin;
	for (INT I = 0; I < Sockets.Num(); ++I)
		if (Sockets(I) && Mesh.MatchRefBone(Sockets(I)->BoneName) != INDEX_NONE)
			Mesh.Sockets.AddItem(Sockets(I));

	TArray<INT> Map;
	if (LODModels.Num() && BuildBoneMap(Mesh, Skeleton, Map))
	{
		for (INT I = 0; LODModels.Num(); ++I)
		{
			FStaticLODModel& LOD = LODModels(0);
			if (RemapLODBones(LOD, Map))
			{
				Mesh.LODModels.AddRawItem(TakeLOD(LODModels, 0));
				Mesh.LODInfo.AddItem(LODInfo(I));
			}
			else
				LODModels.Remove(0);
		}
	}
	Mesh.FaceFXAsset = FaceFX;
	if (FaceFX)
	{
		FaceFX->DefaultSkelMesh = &Mesh;
		FaceFX->MarkPackageDirty();
#if UE3_RETAIL_OPEN_FACEFX
		UE3::FaceFX::InvalidateBoneLinks(*FaceFX);
#elif WITH_FACEFX_SDK
		if (OC3Ent::Face::FxActor* Actor = FaceFX->GetFxActor())
			Actor->SetShouldClientRelink(TRUE);
#endif
	}
	Mesh.BoundsPreviewAsset = BoundsPreview;
	Mesh.bForceCPUSkinning = ForceCPU;
	Mesh.PerPolyCollisionBones = PerPolyBones;
	Mesh.AddToParentPerPolyCollisionBone = ParentPerPolyBones;
	Mesh.SkelMeshGUID = Guid;
	Mesh.ClothBones = ClothBones;
	Mesh.bEnableClothBendConstraints = BendConstraints;
	Mesh.bEnableClothDamping = Damping;
	Mesh.bUseClothCOMDamping = COMDamping;
	Mesh.ClothStretchStiffness = StretchStiffness;
	Mesh.ClothBendStiffness = BendStiffness;
	Mesh.ClothDensity = Density;
	Mesh.ClothThickness = Thickness;
	Mesh.ClothDamping = ClothDamping;
	Mesh.ClothIterations = Iterations;
	Mesh.ClothFriction = Friction;
}
