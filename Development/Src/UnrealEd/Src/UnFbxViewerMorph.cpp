#include "UnrealEd.h"

#if WITH_FBX

#include "EngineAnimClasses.h"
#include "AnimationEncodingFormat.h"
#include "SkelImport.h"
#include "Factories.h"
#include "AnimSetViewer.h"
#include "UnFbxSource.h"
#include "UnFbxSourceData.h"
#include "UnFbxSkeletalSource.h"
#include "UnFbxSkeletalScene.h"
#include "UnFbxMorphTargets.h"

void WxAnimSetViewer::ImportFbxMorphTarget(UBOOL bImportToLOD, UBOOL bUseImportName,
	FFilename Filename, EMorphImportError& ImportError)
{
	using namespace UnFbx;
	FSourceScene Source;
	ufbx_error Error;
	ImportError = MorphImport_OK;
	if (!Source.Load(TCHAR_TO_UTF8(*Filename), ESceneContent::Full, &Error))
	{
		char Message[512];
		ufbx_format_error(Message, sizeof(Message), &Error);
		GWarn->Logf(NAME_Error, TEXT("%s: %s"), *Filename, UTF8_TO_TCHAR(Message));
		ImportError = MorphImport_CantLoadFile;
		DisplayError(ImportError, Filename);
		return;
	}
	const ufbx_scene& Scene = *Source.Get();
	const UFbxImportUI& Options = *GetDefault<UFbxImportUI>();
	USkeletalMesh* Base = SelectedMorphSet->BaseSkelMesh;
	TArray<FSkeletalSourceGroup> Groups;
	GatherSkeletalSourceGroups(Scene, Options, FALSE, Groups, FALSE);
	const FSkeletalSourceGroup* Group = NULL;
	if (Base && Base->RefSkeleton.Num())
	{
		for (INT I = 0; I < Groups.Num(); ++I)
		{
			if (Groups(I).Root && FName(*GetSourceBoneName(*Groups(I).Root)) == Base->RefSkeleton(0).Name)
			{
				Group = &Groups(I);
				break;
			}
		}
	}
	if (!Group)
	{
		ImportError = MorphImport_InvalidMeshFormat;
		DisplayError(ImportError, Filename);
		return;
	}
	const UBOOL bLods = bImportToLOD && SelectedMorphSet->Targets.Num();
	const INT Count = bLods ? Min(Group->NumLODs(), Base->LODModels.Num()) : 1;
	TArray<UObject*> Destinations;
	if (bLods)
		for (INT I = 0; I < SelectedMorphSet->Targets.Num(); ++I) Destinations.AddItem(SelectedMorphSet->Targets(I));

	for (INT Lod = bLods ? 1 : 0; Lod < Count; ++Lod)
	{
		TArray<const ufbx_node*> Meshes;
		TArray<FSourceMorphTarget> Targets, Selected;
		if (!Group->GetLOD(Lod, Meshes) || !GatherMorphTargets(Meshes, Targets, *GWarn))
		{
			ImportError = MorphImport_InvalidMeshFormat;
			break;
		}
		if (!Targets.Num() && !Lod)
			GWarn->Logf(NAME_Warning, TEXT("No FBX morph target found in LOD 0 of %s."), *Filename);
		for (INT I = 0; I < Targets.Num(); ++I)
		{
			FSourceMorphTarget& Target = Targets(I);
			if (bLods)
			{
				const FString Name = Target.Name.ToString();
				WxDlgMorphLODFbxImport Dialog(this, TCHAR_TO_ANSI(*Name), Destinations, Lod);
				if (Dialog.ShowModal() != wxID_OK) continue;
				Target.Name = SelectedMorphSet->Targets(Dialog.GetSelectedMorph())->GetFName();
			}
			else
			{
				if (bUseImportName && Targets.Num() == 1) Target.Name = FName(*Filename.GetBaseFilename());
				if (SelectedMorphSet->FindMorphTarget(Target.Name) &&
					appMsgf(AMT_YesNoCancel, *LocalizeUnrealEd("Prompt_29")) != 0)
					continue;
			}
			Selected.AddItem(Target);
		}
		if (!BuildMorphTargets(Scene, Meshes, *SelectedMorphSet, Filename, Options, Lod, Selected, *GWarn))
		{
			ImportError = MorphImport_MismatchBaseMesh;
			break;
		}
	}
	DisplayError(ImportError, Filename);
}

#endif
