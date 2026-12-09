// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
#include "EnginePrivate.h"
#include "UnSkeletalMesh.h"
#include "EngineAnimClasses.h"
#include "SkelImport.h"
#include "UnFbxAssetExport.h"
#include "UnFbxSkeletalImport.h"
#include "UnFbxSkeletalSource.h"
#include "UnFbxSourceData.h"
#include "UnSkeletalMeshImport.h"

#if UE3_RETAIL_TD
namespace UnFbx
{
namespace
{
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
		Mesh->CalculateInvRefMatrices();
	return Mesh;
}
}
#endif
