#include "UnrealEd.h"

#if WITH_FBX

#include "EngineAnimClasses.h"
#include "AnimationEncodingFormat.h"
#include "SkelImport.h"
#include "UnFbxMorphTargets.h"
#include "UnFbxSkeletalAnimation.h"
#include "UnFbxSkeletalMeshBuild.h"
#include "UnFbxSkeletalSource.h"
#include "UnFbxSkeletalScene.h"
#include "UnFbxStaticImport.h"
#include "UnFbxSourceData.h"

namespace UnFbx
{
FName GetMorphChannelName(const ufbx_blend_deformer& Deformer, const ufbx_blend_channel& Channel)
{
	const FString Prefix = MakeImportName(Deformer.name.data) + TEXT("_");
	const FString Name = MakeImportName(Channel.name.data);
	return FName(*(Name.StartsWith(Prefix) ? Name.Mid(Prefix.Len()) : Name));
}

UBOOL GatherMorphTargets(const TArray<const ufbx_node*>& Meshes, TArray<FSourceMorphTarget>& Targets,
	FFeedbackContext& Warn)
{
	TMap<FName, INT> ByName;
	for (INT M = 0; M < Meshes.Num(); ++M)
	{
		const ufbx_mesh& Mesh = *Meshes(M)->mesh;
		for (size_t D = 0; D < Mesh.blend_deformers.count; ++D)
		{
			const ufbx_blend_deformer& Deformer = *Mesh.blend_deformers.data[D];
			for (size_t C = 0; C < Deformer.channels.count; ++C)
			{
				const ufbx_blend_channel& Channel = *Deformer.channels.data[C];
				for (size_t K = 0; K < Channel.keyframes.count; ++K)
				{
					const ufbx_blend_shape* Shape = Channel.keyframes.data[K].shape;
					const FName Name = Channel.keyframes.count == 1 ? GetMorphChannelName(Deformer, Channel)
						: FName(*MakeImportName(Shape->name.data));
					const INT* Found = ByName.Find(Name);
					INT Index;
					if (!Found)
					{
						Index = Targets.Num();
						FSourceMorphTarget& Target = *new(Targets) FSourceMorphTarget;
						Target.Name = Name;
						Target.Shapes.AddZeroed(Meshes.Num());
						ByName.Set(Name, Index);
					}
					else Index = *Found;
					if (Name == NAME_None || Targets(Index).Shapes(M))
					{
						Warn.Logf(NAME_Error, TEXT("Ambiguous FBX morph '%s' on %s."), *Name.ToString(), UTF8_TO_TCHAR(Mesh.name.data));
						return FALSE;
					}
					Targets(Index).Shapes(M) = Shape;
				}
			}
		}
	}
	return TRUE;
}

namespace
{
class FMorphSkinWork : public FNonAbandonableTask
{
public:
	FMorphSkinWork(USkeletalMesh* InMesh, FSkeletalMeshBinaryImport* Import)
		: Mesh(InMesh), bSuccess(FALSE)
	{
		Import->CopyLODImportData(Points, Wedges, Faces, Influences);
	}
	void DoWork() { bSuccess = Mesh->CreateSkinningStreams(Influences, Wedges, Faces, Points); }
	static const TCHAR* Name() { return TEXT("FBX morph skinning"); }
	USkeletalMesh* Mesh;
	UBOOL bSuccess;
private:
	TArray<FVector> Points;
	TArray<FMeshWedge> Wedges;
	TArray<FMeshFace> Faces;
	TArray<FVertInfluence> Influences;
};

bool HasWedgeMap(const FMorphMeshRawSource& Raw)
{
	return Raw.Vertices.Num() && Raw.WedgePointIndices.Num() == Raw.Vertices.Num();
}
}

UBOOL BuildMorphTargets(const ufbx_scene& Scene, const TArray<const ufbx_node*>& Meshes, UMorphTargetSet& Set,
	const FFilename& Filename, const UFbxImportUI& Options, INT Lod, const TArray<FSourceMorphTarget>& Targets, FFeedbackContext& Warn)
{
	if (!Targets.Num()) return TRUE;
	if (!Set.BaseSkelMesh || !Set.BaseSkelMesh->LODModels.IsValidIndex(Lod)) return FALSE;
	FMorphMeshRawSource Base(Set.BaseSkelMesh, Lod);
	if (!HasWedgeMap(Base))
	{
		Warn.Logf(NAME_Error, TEXT("Reimport %s before importing morph targets: the LOD %d source vertex map is unavailable."),
			*Set.BaseSkelMesh->GetName(), Lod);
		return FALSE;
	}
	TArray<FAsyncTask<FMorphSkinWork>*> Jobs;
	UBOOL bSuccess = TRUE;
	Warn.BeginSlowTask(TEXT("Generating Morph Models"), TRUE);
	for (INT I = 0; I < Targets.Num(); ++I)
	{
		const FSourceMorphTarget& Target = Targets(I);
		if (Lod > 0)
		{
			const UMorphTarget* Existing = Set.FindMorphTarget(Target.Name);
			if (!Existing || Existing->MorphLODModels.Num() < Lod)
			{
				Warn.Logf(NAME_Error, TEXT("No preceding LOD for morph %s at LOD %d."), *Target.Name.ToString(), Lod);
				bSuccess = FALSE;
				break;
			}
		}
		FSkeletalMeshBinaryImport Data;
		FSourceSkeleton Skeleton;
		TArray<UMaterialInterface*> Materials;
		UObject* Outer = UObject::GetTransientPackage();
		if (!ReadSkeletalMeshData(Scene, Meshes, Outer, Filename, Options, &Target.Shapes, Skeleton, Data, Materials, FALSE))
		{
			bSuccess = FALSE;
			break;
		}
		if (Options.bSplitNonMatchingTriangles) SplitSkeletalSmoothingGroups(Data);
		ExistingSkelMeshData* ExistingData = NULL;
		USkeletalMesh* Temp = CreateSkeletalMeshImportTarget(Outer, NAME_None, RF_Transient, *Filename, FALSE, ExistingData);
		if (!BuildSkeletalMeshFromImportData(*Temp, Data, NULL, NULL, FALSE, &Materials))
		{
			bSuccess = FALSE;
			break;
		}
		Temp->AddToRoot();
		FAsyncTask<FMorphSkinWork>* Job = new FAsyncTask<FMorphSkinWork>(Temp, &Data);
		Jobs.AddItem(Job);
		Job->StartBackgroundTask();
	}

	for (INT I = 0; I < Jobs.Num(); ++I)
	{
		Jobs(I)->EnsureCompletion();
		bSuccess &= Jobs(I)->GetTask().bSuccess;
		if (!Jobs(I)->GetTask().bSuccess)
			Warn.Logf(NAME_Error, TEXT("Could not build skinned FBX morph %s."), *Targets(I).Name.ToString());
	}
	for (INT I = 0; I < Jobs.Num() && bSuccess; ++I)
	{
		USkeletalMesh* Temp = Jobs(I)->GetTask().Mesh;
		const FName Name = Targets(I).Name;
		FMorphMeshRawSource Source(Temp);
		if (!HasWedgeMap(Source))
		{
			Warn.Logf(NAME_Error, TEXT("Missing source vertex map for FBX morph %s."), *Name.ToString());
			bSuccess = FALSE;
			break;
		}
		UMorphTarget* Target = Set.FindMorphTarget(Name);
		if (!Target)
		{
			Target = ConstructObject<UMorphTarget>(UMorphTarget::StaticClass(), &Set, Name);
			Set.Targets.AddItem(Target);
		}
		Target->CreateMorphMeshStreams(Base, Source, Lod);
		Set.MarkPackageDirty();
		Warn.StatusUpdatef(I+1, Jobs.Num(), TEXT("Building morph %s (LOD %d)"), *Name.ToString(), Lod);
	}
	for (INT I = 0; I < Jobs.Num(); ++I)
	{
		Jobs(I)->GetTask().Mesh->RemoveFromRoot();
		delete Jobs(I);
	}
	Warn.EndSlowTask();
	return bSuccess;
}

UBOOL ImportSkeletalMorphTargets(const ufbx_scene& Scene, const TArray<const ufbx_node*>& Meshes, USkeletalMesh& Base,
	const FFilename& Filename, const UFbxImportUI& Options, INT Lod, FFeedbackContext& Warn)
{
	TArray<FSourceMorphTarget> Targets;
	if (!GatherMorphTargets(Meshes, Targets, Warn)) return FALSE;
	if (!Targets.Num()) return TRUE;
	const FString Name = Base.GetName() + TEXT("_MorphTargetSet");
	UObject* Outer = Base.GetOutermost();
	UMorphTargetSet* Set = FindObject<UMorphTargetSet>(Outer, *Name);
	if (Lod == 0)
	{
		Set = ConstructObject<UMorphTargetSet>(UMorphTargetSet::StaticClass(), Outer, FName(*Name), RF_Public|RF_Standalone);
		Set->BaseSkelMesh = &Base;
	}
	if (!Set || Set->BaseSkelMesh != &Base)
	{
		Warn.Logf(NAME_Error, TEXT("Missing LOD 0 FBX morph set for %s."), *Base.GetName());
		return FALSE;
	}
	return BuildMorphTargets(Scene, Meshes, *Set, Filename, Options, Lod, Targets, Warn);
}
}

#endif
