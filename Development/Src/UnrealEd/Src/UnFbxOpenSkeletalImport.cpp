#include "UnrealEd.h"

#if WITH_FBX
#include "Factories.h"
#include "SkelImport.h"
#include "UnFbxSkeletalImport.h"
#include "UnFbxSkeletalMeshBuild.h"
#include "UnFbxSkeletalScene.h"
#include "UnFbxSkeletalSource.h"
#include "UnFbxSkeletalAnimation.h"
#include "UnFbxSource.h"
#include "UnFbxSourceData.h"
#include "UnFbxStaticImport.h"

namespace UnFbx
{
namespace
{
UBOOL OpenSource(FSourceScene& Source, const TCHAR* Filename, FFeedbackContext& Warn)
{
	ufbx_error Error;
	if (Source.Load(TCHAR_TO_UTF8(Filename), ESceneContent::Full, &Error))
	{
		return TRUE;
	}
	char Message[1024];
	ufbx_format_error(Message, sizeof(Message), &Error);
	Warn.Log(NAME_Error, UTF8_TO_TCHAR(Message));
	return FALSE;
}

FName SkeletalAssetName(FName Name, const ufbx_node& Node, UBOOL bOverride)
{
	if (bOverride && Name != NAME_None)
	{
		return Name;
	}
	const FString NodeName = MakeImportName(Node.name.data);
	return Name == NAME_None ? FName(*NodeName)
		: FName(*FString::Printf(TEXT("%s_%s"), *Name.ToString(), *NodeName));
}

UBOOL MatchesExistingName(const FName Name, const ufbx_node& Node)
{
	const FString Source = MakeImportName(Node.name.data);
	const FString Asset = Name.ToString();
	if (Source.Len() == 0 || Source.Len() > Asset.Len())
	{
		return FALSE;
	}
	const INT Suffix = Asset.Len() - Source.Len();
	return (Suffix == 0 || Asset[Suffix - 1] == TEXT('_')) && FName(*Asset.Mid(Suffix)) == FName(*Source);
}

USkeletalMesh* ImportLOD(const ufbx_scene& Scene, const TArray<const ufbx_node*>& Meshes,
	UObject* Parent, FName Name, EObjectFlags Flags, const FFilename& File,
	const UFbxImportUI& Options, UBOOL bMayCreateMaterials, FSourceSkeleton& Skeleton,
	FSkelMeshOptionalImportData* OptionalImport = NULL)
{
	FSkeletalMeshBinaryImport Data;
	TArray<UMaterialInterface*> Materials;
	if (!ReadSkeletalMeshData(Scene, Meshes, Parent, File, Options, NULL, Skeleton,
		Data, Materials, bMayCreateMaterials))
	{
		return NULL;
	}
	if (Options.bSplitNonMatchingTriangles)
	{
		SplitSkeletalSmoothingGroups(Data);
	}
	ExistingSkelMeshData* Existing = NULL;
	USkeletalMesh* Mesh = CreateSkeletalMeshImportTarget(Parent, Name, Flags, *File,
		Parent != UObject::GetTransientPackage(), Existing);
	return BuildSkeletalMeshFromImportData(*Mesh, Data, Existing, OptionalImport, TRUE, &Materials) ? Mesh : NULL;
}

USkeletalMesh* ImportGroup(const ufbx_scene& Scene, const FSkeletalSourceGroup& Group, UObject* Parent,
	FName Name, EObjectFlags Flags, const FFilename& File, const UFbxImportUI& Options,
	FFeedbackContext& Warn, UBOOL bReimport, UBOOL bOverrideName)
{
	const INT NumLods = bReimport || Options.bImportMeshLODs ? Group.NumLODs() : 1;
	USkeletalMesh* Base = NULL;
	for (INT Index = 0; Index < NumLods; ++Index)
	{
		TArray<const ufbx_node*> Meshes;
		if (!Group.GetLOD(Index, Meshes))
		{
			return NULL;
		}
		FSourceSkeleton Skeleton;
		if (Index == 0)
		{
			Base = ImportLOD(Scene, Meshes, Parent, bReimport ? Name : SkeletalAssetName(Name, *Meshes(0), bOverrideName),
				Flags, File, Options, !bReimport, Skeleton);
			if (Base == NULL)
			{
				return NULL;
			}
			if (!bReimport && Options.bImportAnimations &&
				!ImportSkeletalAnimations(Scene, *Base, Skeleton.OrderedBones(), Meshes, Parent, File,
					Options.bResampleAnimations, Options.bImportMorphTargets, Warn))
			{
				return NULL;
			}
		}
		else
		{
			USkeletalMesh* LodMesh = ImportLOD(Scene, Meshes, UObject::GetTransientPackage(), NAME_None, 0,
				File, Options, FALSE, Skeleton);
			if (LodMesh == NULL || !InstallSkeletalMeshLOD(LodMesh, Base, Index))
			{
				return NULL;
			}
			if (!bReimport)
			{
				Base->LODInfo(Index).DisplayFactor = FLOAT(Index) / NumLods;
			}
		}
		if ((bReimport || Options.bImportMorphTargets) &&
			!ImportSkeletalMorphTargets(Scene, Meshes, *Base, File, Options, Index, Warn))
		{
			return NULL;
		}
	}
	return Base;
}
}

UObject* ImportSkeletalScene(const TCHAR* Filename, UObject* Parent, FName Name, EObjectFlags Flags,
	const UFbxImportUI& Options, FFeedbackContext& Warn)
{
	FSourceScene Source;
	if (!OpenSource(Source, Filename, Warn))
	{
		return NULL;
	}
	const ufbx_scene& Scene = *Source.Get();
	TArray<FSkeletalSourceGroup> Groups;
	GatherSkeletalSourceGroups(Scene, Options, FALSE, Groups, Options.bImportRigidAnimation);
	const FFilename File(Filename);
	const UBOOL bOverrideName = Groups.Num() == 1 && Options.bOverrideFullName;
	USkeletalMesh* Imported = NULL;
	for (INT Index = 0; Index < Groups.Num(); ++Index)
	{
		Imported = ImportGroup(Scene, Groups(Index), Parent, Name, Flags, File, Options, Warn, FALSE, bOverrideName);
		if (Imported == NULL)
		{
			return NULL;
		}
		Warn.StatusUpdatef(Index + 1, Groups.Num(), *FString::Printf(LocalizeSecure(LocalizeUnrealEd("Importingf"),
			Index + 1, Groups.Num())));
	}
	return Imported;
}

UBOOL ReimportSkeletalScene(USkeletalMesh& Mesh, const TCHAR* Filename, const UFbxImportUI& Options,
	FFeedbackContext& Warn)
{
	FSourceScene Source;
	if (!OpenSource(Source, Filename, Warn))
	{
		return FALSE;
	}
	const ufbx_scene& Scene = *Source.Get();
	TArray<FSkeletalSourceGroup> Groups;
	GatherSkeletalSourceGroups(Scene, Options, FALSE, Groups, TRUE);
	INT Matched = Groups.Num() == 1 ? 0 : INDEX_NONE;
	for (INT Index = 0; Matched == INDEX_NONE && Index < Groups.Num(); ++Index)
	{
		const TArray<const ufbx_node*>& Nodes = Groups(Index).Nodes;
		for (INT Node = 0; Node < Nodes.Num(); ++Node)
		{
			if (MatchesExistingName(Mesh.GetFName(), *Nodes(Node)))
			{
				Matched = Index;
				break;
			}
		}
	}
	if (Matched == INDEX_NONE)
	{
		warnf(NAME_Log, TEXT("No FBX mesh matches the Unreal mesh %s."), *Mesh.GetName());
		return FALSE;
	}
	const FFilename File(Filename);
	return ImportGroup(Scene, Groups(Matched), Mesh.GetOuter(), Mesh.GetFName(),
		RF_Public | RF_Standalone, File, Options, Warn, TRUE, FALSE) != NULL;
}
UBOOL FSkeletalLODSource::Load(const FFilename& Path, const UFbxImportUI& Options, FFeedbackContext& Warn,
	UBOOL bExpandLOD, UBOOL bIncludeRigid)
{
	Groups.Empty();
	if (!OpenSource(Source, *Path, Warn))
	{
		return FALSE;
	}
	Filename = Path;
	GatherSkeletalSourceGroups(*Source.Get(), Options, bExpandLOD, Groups, bIncludeRigid);
	return TRUE;
}

UBOOL FSkeletalLODSource::ReadWeightData(const UFbxImportUI& Options, FSkeletalMeshBinaryImport& Weights) const
{
	TArray<const ufbx_node*> Meshes;
	if (Groups.Num() == 0 || !Groups(0).GetLOD(0, Meshes))
	{
		return FALSE;
	}
	FSourceSkeleton Skeleton;
	TArray<UMaterialInterface*> UnusedMaterials;
	if (!ReadSkeletalMeshData(*Source.Get(), Meshes, UObject::GetTransientPackage(), Filename,
		Options, NULL, Skeleton, Weights, UnusedMaterials, FALSE))
	{
		return FALSE;
	}
	if (Options.bSplitNonMatchingTriangles)
	{
		SplitSkeletalSmoothingGroups(Weights);
	}
	return TRUE;
}

USkeletalMesh* FSkeletalLODSource::BuildTransientLOD(INT SourceIndex, const UFbxImportUI& Options,
	FSkelMeshOptionalImportData* ExtraWeights) const
{
	if (SourceIndex < 0 || SourceIndex >= NumSourceLODs())
	{
		return NULL;
	}
	TArray<const ufbx_node*> Meshes;
	if (!Groups(0).GetLOD(SourceIndex, Meshes))
	{
		return NULL;
	}
	FSourceSkeleton Skeleton;
	return ImportLOD(*Source.Get(), Meshes, UObject::GetTransientPackage(), NAME_None,
		RF_Transient, Filename, Options, FALSE, Skeleton, ExtraWeights);
}

}

UObject* UFbxFactory::ImportSkeletalFromCurrentFile(UObject* InParent, FName Name, EObjectFlags Flags, FFeedbackContext* Warn)
{
	Warn->BeginSlowTask(TEXT("Importing FBX mesh"), TRUE);
	UObject* NewObject = UnFbx::ImportSkeletalScene(*UFactory::CurrentFilename, InParent, Name, Flags, *ImportUI, *Warn);
	Warn->EndSlowTask();
	return NewObject;
}
#endif
