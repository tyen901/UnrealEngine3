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

	UBOOL CanAutosave() const;
	UBOOL AutoSaveSoon() const;
	INT GetTimeTillAutosave() const;
	virtual void ResetAutosaveTimer();

	UThumbnailManager* GetThumbnailManager();
	UBrowserManager* GetBrowserManager();
};

#pragma pack(pop)

extern UUnrealEdEngine* GUnrealEd;

USelection* GetGBSelection();
