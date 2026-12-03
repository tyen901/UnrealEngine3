#include "RetailEditorFrame.h"
#include "BusyCursor.h"
#include "FileDialog.h"
#include "FileHelpers.h"
#include "RetailUnrealEdEngine.h"

#if WITH_FACEFX_STUDIO
#include "../../../External/FaceFX/Studio/Main/Inc/FxStudioApp.h"
#endif

namespace
{
enum ESaveFailureReply
{
	SFR_Cancel,
	SFR_Retry,
	SFR_Continue
};

struct FRestoreDefaultDirectory
{
	~FRestoreDefaultDirectory()
	{
		GFileManager->SetDefaultDirectory();
	}
};

UBOOL SaveEditorPackage(UUnrealEdEngine& Editor, UPackage* Package, UWorld* World,
	const FFilename& Filename, const FString& DisplayFilename)
{
	const FString PackageName = Package->GetName();
	for (;;)
	{
		const UBOOL bSaved = World
			? FEditorFileUtils::SaveMap(World, Filename)
			: Editor.Exec(*FString::Printf(TEXT("OBJ SAVEPACKAGE PACKAGE=\"%s\" FILE=\"%s\" SILENT=TRUE"),
				*PackageName, *Filename), *GLog);
		if (bSaved)
		{
			return TRUE;
		}

		const INT Reply = appMsgf(AMT_CancelRetryContinue,
			LocalizeSecure(LocalizeUnrealEd("Prompt_26"), *PackageName, *DisplayFilename));
		switch (Reply)
		{
		case SFR_Cancel:
			return FALSE;
		case SFR_Retry:
			break;
		case SFR_Continue:
			return TRUE;
		default:
			check(0);
			return FALSE;
		}
	}
}

FString BuildSaveFilter()
{
	FString Filter = LocalizeUnrealEd("AllFiles");
	for (INT Index = 0; Index < GSys->Extensions.Num(); ++Index)
	{
		const FString& Extension = GSys->Extensions(Index);
		Filter += FString::Printf(TEXT("|(*.%s)|*.%s"), *Extension, *Extension);
	}
	return Filter;
}

void LoadPackageForSaving(UPackage& Package)
{
	const FScopedBusyCursor BusyCursor;
	Package.FullyLoad();
}
}

UBOOL UUnrealEdEngine::SaveDirtyPackages(UBOOL bSaveMapPackages, UBOOL bSaveAllWithoutPrompt)
{
	TArray<UPackage*> SkippedPackages;
	TArray<UPackage*> ApprovedPackages;
	INT Reply = bSaveAllWithoutPrompt ? ART_YesAll : ART_No;
	INT PriorSkipCount;
	do
	{
		PriorSkipCount = SkippedPackages.Num();
		for (TObjectIterator<UPackage> It; It; ++It)
		{
			UPackage* Package = *It;
			if (Package == UObject::GetTransientPackage() || Package->GetOuter() ||
				!Package->IsDirty() || SkippedPackages.ContainsItem(Package) || Package->IsFullyLoaded())
			{
				continue;
			}

			if (Reply != ART_YesAll && Reply != ART_NoAll)
			{
				const FString Name = Package->GetName();
				Reply = appMsgf(AMT_YesNoYesAllNoAllCancel,
					LocalizeSecure(LocalizeUnrealEd("SaveDirtyPackagesNotFullyLoadedQ"), *Name));
			}

			switch (Reply)
			{
			case ART_Yes:
			case ART_YesAll:
				LoadPackageForSaving(*Package);
				ApprovedPackages.AddItem(Package);
				break;
			case ART_No:
			case ART_NoAll:
				SkippedPackages.AddItem(Package);
				break;
			case ART_Cancel:
				return FALSE;
			}
		}
	}
	while (PriorSkipCount != SkippedPackages.Num());

	const FString SaveFilter = BuildSaveFilter();
	const FRestoreDefaultDirectory RestoreDefaultDirectory;

	enum ESavePass { SaveMaps, SaveContent, SavePassCount };
	for (INT Pass = bSaveMapPackages ? SaveMaps : SaveContent; Pass < SavePassCount; ++Pass)
	{
		for (TObjectIterator<UPackage> It; It && Reply != ART_NoAll; ++It)
		{
			UPackage* Package = *It;
			UWorld* World = FindObject<UWorld>(Package, TEXT("TheWorld"));
			if (!Package->IsDirty() || (World != NULL) != (Pass == SaveMaps) ||
				SkippedPackages.ContainsItem(Package))
			{
				continue;
			}

			const FString PackageName = Package->GetName();
			FString ExistingFilename;
			const UBOOL bHasSavedFilename = GPackageFileCache->FindPackageFile(*PackageName, NULL, ExistingFilename);
			const FString DisplayFilename = bHasSavedFilename
				? FFilename(ExistingFilename).GetCleanFilename()
				: World
					? FString::Printf(TEXT("Untitled.%s"), *GApp->DefaultMapExt)
					: FString::Printf(TEXT("%s.upk"), *PackageName);
			const UBOOL bAlreadyApproved = ApprovedPackages.ContainsItem(Package);

			for (;;)
			{
				if (!bAlreadyApproved && Reply != ART_YesAll && Reply != ART_NoAll)
				{
					Reply = appMsgf(AMT_YesNoYesAllNoAllCancel,
						LocalizeSecure(LocalizeUnrealEd("Prompt_17"),
							*PackageName, *DisplayFilename, *DisplayFilename));
				}

				if (Reply == ART_Cancel)
				{
					return FALSE;
				}
				if (!bAlreadyApproved && Reply != ART_Yes && Reply != ART_YesAll)
				{
					break;
				}

				FString SaveFilename = ExistingFilename;
				if (!bHasSavedFilename)
				{
					const FString Directory = GFileManager->GetCurrentDirectory();
					WxFileDialog Dialog(NULL, *LocalizeUnrealEd("SavePackage"), *Directory,
						*DisplayFilename, *SaveFilter, wxSAVE);
					if (Dialog.ShowModal() != wxID_OK)
					{
						Reply = ART_No;
						continue;
					}
					SaveFilename = Dialog.GetPath().c_str();
				}

				if (!SaveEditorPackage(*this, Package, World, FFilename(SaveFilename), DisplayFilename))
				{
					return FALSE;
				}
				break;
			}
		}
	}
	return TRUE;
}

void WxEditorFrame::OnClose(wxCloseEvent& Event)
{
	check(GEngine);
	if (GEditor->PlayWorld)
	{
		GEditor->EndPlayMap();
	}

#if WITH_FACEFX_STUDIO
	if (OC3Ent::Face::FxStudioApp::GetMainWindow())
	{
		OC3Ent::Face::FxStudioApp::GetMainWindow()->ProcessEvent(Event);
	}
#endif

	if (!GUnrealEd->SaveDirtyPackages(TRUE, FALSE))
	{
		if (!Event.CanVeto())
		{
			appErrorf(TEXT("The user didn't want to quit, but wxWindows is forcing us to quit."));
		}
		Event.Veto();
		return;
	}
	Destroy();
}
