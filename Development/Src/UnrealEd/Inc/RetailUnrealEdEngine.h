#pragma once

#include "RetailBrowserManager.h"
#include "RetailThumbnailManager.h"

#pragma pack(push, 4)

struct FClassMoveInfo
{
	FStringNoInit ClassName;
	FStringNoInit PackageName;
	FStringNoInit GroupName;
	BITFIELD bActive:1;
};

class UUnrealEdEngine : public UEditorEngine, public FNotifyHook
{
	DECLARE_CLASS_NOEXPORT(UUnrealEdEngine, UEditorEngine, CLASS_Transient | CLASS_Config, UnrealEd)

	class UUnrealEdOptions* EditorOptionsInst;
	UBrowserManager* BrowserManager;
	UThumbnailManager* ThumbnailManager;
	FStringNoInit BrowserManagerClassName;
	FStringNoInit ThumbnailManagerClassName;
	INT AutoSaveIndex;
	FLOAT AutosaveCount;
	BITFIELD AutoSave:1;
	INT AutosaveTimeMinutes;
	class UMaterial* MaterialCopyPasteBuffer;
	UObject* MatineeCopyPasteBuffer;
	TArray<class UAnimationCompressionAlgorithm*> AnimationCompressionAlgorithms;
	TArrayNoInit<FString> PackagesToBeFullyLoadedAtStartup;
	TArray<FName> HiddenKismetClassNames;
	TArray<FClassMoveInfo> ClassRelocationInfo;

	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }

	void FinishDestroy() override;
	void Serialize(FArchive& Ar) override;
	void Init() override;
	void Tick(FLOAT DeltaSeconds) override;
	UBOOL Exec(const TCHAR* Cmd, FOutputDevice& Ar) override;
	virtual UBOOL SaveDirtyPackages(UBOOL bSaveMapPackages, UBOOL bSaveAllWithoutPrompt);

	void SetPivot(FVector Pivot, UBOOL bSnap, UBOOL bAssign, UBOOL bIgnoreAxis) override;
	void FinishAllSnaps() override;
	void RedrawLevelEditingViewports(UBOOL bInvalidateHitProxies = TRUE) override;
	virtual void NoteActorMovement();
	virtual void ResetPivot();
	virtual void NoteSelectionChange();
	virtual void UpdatePropertyWindows();
	UBOOL GetMapBuildCancelled() const override;
	void SetMapBuildCancelled(UBOOL InCancelled) override;
	void NotifyDestroy(void* Source) override;
	void NotifyPreChange(void* Source, UProperty* Property) override;
	void NotifyPostChange(void* Source, UProperty* Property) override;
	void NotifyExec(void* Source, const TCHAR* Cmd) override;
	virtual void SelectActor(AActor* Actor, UBOOL bSelect, FViewportClient* Viewport, UBOOL bNotify, UBOOL bSelectEvenIfHidden = FALSE);
	void SelectBSPSurf(UModel* Model, INT SurfaceIndex, UBOOL bSelect, UBOOL bNotify);
	void InvalidateChildViewports(FSceneViewStateInterface* ParentView, UBOOL bInvalidateHitProxies);
	virtual void SelectNone(UBOOL bNotify, UBOOL bDeselectBSPSurfs, UBOOL WarnAboutManyActors = TRUE);

	UBOOL Exec_Edit(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL Exec_Actor(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL Exec_SkeletalMesh(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL Exec_Mode(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL Exec_Pivot(const TCHAR* Cmd, FOutputDevice& Ar);

	void AttemptAutosave();
	UBOOL CanAutosave() const;
	UBOOL AutoSaveSoon() const;
	INT GetTimeTillAutosave() const;
	virtual void ResetAutosaveTimer();

	UUnrealEdOptions* GetUnrealEdOptions();
	UThumbnailManager* GetThumbnailManager();
	UBrowserManager* GetBrowserManager();
	UBOOL CanSavePackage(UPackage* Package);
};

#pragma pack(pop)

extern UUnrealEdEngine* GUnrealEd;

USelection* GetGBSelection();
