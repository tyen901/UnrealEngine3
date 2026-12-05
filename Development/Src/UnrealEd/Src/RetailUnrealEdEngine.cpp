#include "RetailEditorFrame.h"
#include "FileHelpers.h"
#include "RetailUISceneManager.h"
#if WITH_FACEFX_SDK
#include "UnFaceFXSupport.h"
#endif
#include "EngineAnimClasses.h"
#include "EngineMaterialClasses.h"
#include "RetailUnrealEdEngine.h"
#include "RetailEditorModes.h"

IMPLEMENT_CLASS(UUnrealEdEngine);
namespace UE3::RetailUnrealEd
{
UClass* StaticClassUnrealEdEngine() { return UUnrealEdEngine::StaticClass(); }
}

static_assert(sizeof(FClassMoveInfo) == 0x28);
static_assert(sizeof(UUnrealEdEngine) == 0x5cc);
static_assert(offsetof(UUnrealEdEngine, EditorOptionsInst) == 0x560);
static_assert(offsetof(UUnrealEdEngine, BrowserManager) == 0x564);
static_assert(offsetof(UUnrealEdEngine, ThumbnailManager) == 0x568);
static_assert(offsetof(UUnrealEdEngine, BrowserManagerClassName) == 0x56c);
static_assert(offsetof(UUnrealEdEngine, ThumbnailManagerClassName) == 0x578);
static_assert(offsetof(UUnrealEdEngine, AutoSaveIndex) == 0x584);
static_assert(offsetof(UUnrealEdEngine, AutosaveTimeMinutes) == 0x590);
static_assert(offsetof(UUnrealEdEngine, MaterialCopyPasteBuffer) == 0x594);
static_assert(offsetof(UUnrealEdEngine, MatineeCopyPasteBuffer) == 0x598);
static_assert(offsetof(UUnrealEdEngine, AnimationCompressionAlgorithms) == 0x59c);
static_assert(offsetof(UUnrealEdEngine, PackagesToBeFullyLoadedAtStartup) == 0x5a8);
static_assert(offsetof(UUnrealEdEngine, HiddenKismetClassNames) == 0x5b4);
static_assert(offsetof(UUnrealEdEngine, ClassRelocationInfo) == 0x5c0);

namespace
{
USelection* GBSelection;
constexpr FLOAT SecondsPerMinute = 60.0f;
}

USelection* GetGBSelection()
{
	return GBSelection;
}

void UUnrealEdEngine::Init()
{
	Super::Init();
	if (!GIsUCCMake)
	{
		GBSelection = GEditor->GetSelectedObjects();
		check(GetGBSelection());
	}

	InitBuilderBrush();
	for (INT Index = 0; Index < PackagesToBeFullyLoadedAtStartup.Num(); ++Index)
	{
		FString Filename;
		if (GPackageFileCache->FindPackageFile(*PackagesToBeFullyLoadedAtStartup(Index), NULL, Filename))
		{
			LoadPackage(NULL, *Filename, LOAD_None);
		}
	}
}

void UUnrealEdEngine::FinishDestroy()
{
	if (!GIsUCCMake && !HasAnyFlags(RF_ClassDefaultObject))
	{
		GBSelection = NULL;
	}
	Super::FinishDestroy();
}

void UUnrealEdEngine::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	Ar << ThumbnailManager << BrowserManager;
	Ar << MaterialCopyPasteBuffer;
	Ar << AnimationCompressionAlgorithms;
	Ar << MatineeCopyPasteBuffer;
}

UThumbnailManager* UUnrealEdEngine::GetThumbnailManager()
{
	if (!ThumbnailManager)
	{
		if (ThumbnailManagerClassName.Len() > 0)
		{
			if (UClass* Class = LoadObject<UClass>(NULL, *ThumbnailManagerClassName, NULL, LOAD_None, NULL))
			{
				ThumbnailManager = ConstructObject<UThumbnailManager>(Class);
			}
		}
		if (!ThumbnailManager)
		{
			ThumbnailManager = ConstructObject<UThumbnailManager>(UThumbnailManager::StaticClass());
		}
		ThumbnailManager->Initialize();
	}
	return ThumbnailManager;
}

UBrowserManager* UUnrealEdEngine::GetBrowserManager()
{
	if (!BrowserManager)
	{
		if (BrowserManagerClassName.Len() > 0)
		{
			if (UClass* Class = LoadObject<UClass>(NULL, *BrowserManagerClassName, NULL, LOAD_None, NULL))
			{
				BrowserManager = ConstructObject<UBrowserManager>(Class);
			}
		}
		if (!BrowserManager)
		{
			BrowserManager = ConstructObject<UBrowserManager>(UBrowserManager::StaticClass());
		}
	}
	return BrowserManager;
}

UBOOL UUnrealEdEngine::CanAutosave() const
{
	return AutoSave && !GIsSlowTask &&
		UE3::RetailUnrealEd::GEditorModeTools().GetCurrentModeID() != UE3::RetailUnrealEd::EM_InterpEdit &&
		!PlayWorld;
}

UBOOL UUnrealEdEngine::AutoSaveSoon() const
{
	if (!CanAutosave())
	{
		return FALSE;
	}
	const FLOAT MinutesLeft = AutosaveTimeMinutes - AutosaveCount / SecondsPerMinute;
	return MinutesLeft < 1.0f && MinutesLeft > 0.0f;
}

INT UUnrealEdEngine::GetTimeTillAutosave() const
{
	return CanAutosave() ? appTrunc(SecondsPerMinute * (AutosaveTimeMinutes - AutosaveCount / SecondsPerMinute)) : INDEX_NONE;
}

void UUnrealEdEngine::ResetAutosaveTimer()
{
	AutosaveCount = 0;
}

void UUnrealEdEngine::Tick(FLOAT DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AutosaveCount += DeltaSeconds;
	AttemptAutosave();
}

void UUnrealEdEngine::AttemptAutosave()
{
	if (!AutoSave || AutosaveCount / SecondsPerMinute < AutosaveTimeMinutes || !CanAutosave())
		return;
	for (INT Index = 0; Index < ViewportClients.Num(); ++Index)
		if (ViewportClients(Index)->bIsTracking)
			return;

	SaveConfig();
	const FString Directory = FString(appBaseDir()) * AutoSaveDir;
	GFileManager->MakeDirectory(*Directory, TRUE);
	const INT NextIndex = (AutoSaveIndex + 1) % 10;
	if (FEditorFileUtils::AutosaveMap(Directory, NextIndex))
		AutoSaveIndex = NextIndex;
	ResetAutosaveTimer();
}

namespace
{
void DumpSelection(USelection* Selection)
{
	for (USelection::TObjectConstIterator It = Selection->ObjectConstItor(); It; ++It)
	{
		UObject* Object = *It;
		if (Object)
			debugf(TEXT("    %s"), *Object->GetClass()->GetName());
		else
			debugf(TEXT("    NULL object"));
	}
}
}

UBOOL UUnrealEdEngine::Exec(const TCHAR* Cmd, FOutputDevice& Ar)
{
	if (Super::Exec(Cmd, Ar)) return TRUE;

	const TCHAR* Str = Cmd;
	if (ParseCommand(&Str, TEXT("DUMPSELECTION")))
	{
		debugf(TEXT("Selected Actors:"));
		DumpSelection(GetSelectedActors());
		debugf(TEXT("Selected Non-Actors:"));
		DumpSelection(GetSelectedObjects());
	}
	if (ParseCommand(&Str, TEXT("EDIT"))) return Exec_Edit(Str, Ar);
	if (ParseCommand(&Str, TEXT("ACTOR"))) return Exec_Actor(Str, Ar);
	if (ParseCommand(&Str, TEXT("CTRLTAB")))
	{
		UBOOL bShift = FALSE;
		ParseUBOOL(Str, TEXT("SHIFTDOWN="), bShift);
		WxTrackableWindowBase::HandleCtrlTab(GApp->EditorFrame, bShift);
		return FALSE;
	}
	if (ParseCommand(&Str, TEXT("SKELETALMESH"))) return Exec_SkeletalMesh(Str, Ar);
	if (ParseCommand(&Str, TEXT("MODE"))) return Exec_Mode(Str, Ar);
	if (ParseCommand(&Str, TEXT("PIVOT"))) return Exec_Pivot(Str, Ar);
	if (ParseCommand(&Str, TEXT("QUERYVALUE")))
	{
		FString Key, Label, Default;
		if (!ParseToken(Str, Key, FALSE) || !ParseToken(Str, Label, FALSE)) return FALSE;
		ParseToken(Str, Default, FALSE);
		wxTextEntryDialog Dialog(NULL, *Label, *Key, *Default);
		if (Dialog.ShowModal() == wxID_OK) Ar.Log(Dialog.GetValue());
		return TRUE;
	}
	if (ParseCommand(&Str, TEXT("UNMOUNTALLFACEFX")))
	{
		for (TObjectIterator<UFaceFXAsset> It; It; ++It)
		{
			UFaceFXAsset* Asset = *It;
			if (!Asset->FaceFXActor) continue;
#if WITH_FACEFX_SDK
			if (Asset->GetFxActor()->IsOpenInStudio())
			{
				appMsgf(AMT_OK, LocalizeSecure(LocalizeUnrealEd("CannotUnmountFaceFXOpenInStudio"), *Asset->GetPathName()));
				continue;
			}
#endif
			const TArray<UFaceFXAnimSet*> Mounted = Asset->MountedFaceFXAnimSets;
			for (INT Index = 0; Index < Mounted.Num(); ++Index)
			{
				Asset->UnmountFaceFXAnimSet(Mounted(Index));
				debugf(TEXT("Unmounting: %s From %s"), *Mounted(Index)->GetName(), *Asset->GetName());
			}
		}
		return FALSE;
	}
	UUISceneManager* Manager = GetBrowserManager()->UISceneManager;
	return Manager && Manager->Exec(Cmd, Ar);
}
