#pragma once

#include "EngineUtils.h"

#pragma pack(push, 4)

struct FUIResourceInfo
{
	UObject* UIResource;
	FString FriendlyName;
};

struct FUIObjectResourceInfo : FUIResourceInfo {};
struct FUIStyleResourceInfo : FUIResourceInfo {};
struct FUIStateResourceInfo : FUIResourceInfo {};

struct FUIObjectToolbarMapping
{
	FString WidgetClassName;
	FString IconName;
	FString ToolTip;
	FString HelpText;
};

struct FUITitleRegions
{
	FLOAT RecommendedPercentage;
	FLOAT MaxPercentage;
};

class UUISceneManager : public UObject, public FGlobalDataStoreClientManager, public FExec, public FCallbackEventDevice
{
	DECLARE_BASE_CLASS(UUISceneManager, UObject, CLASS_Transient | CLASS_Config, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UUISceneManager)
	DECLARE_INTRINSIC_CONSTRUCTOR(UUISceneManager)
	enum { IsIntrinsic = 0 };

	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }

	class UUISkin* ActiveSkin;
	UDataStoreClient* DataStoreManager;
	TArrayNoInit<class UUISceneClient*> SceneClients;
	TArrayNoInit<FUIObjectResourceInfo> UIWidgetResources;
	TArrayNoInit<FUIObjectToolbarMapping> UIWidgetToolbarMaps;
	TArrayNoInit<FUIStyleResourceInfo> UIStyleResources;
	TArrayNoInit<FUIStateResourceInfo> UIStateResources;
	TMap<UClass*, FUIStateResourceInfo*> UIStateResourceInfoMap;
	FUITitleRegions TitleRegions;
	FPointer DlgUIDataStoreBrowser;

	UBOOL OpenScene(class UUIScene* Scene);
	void CloseScene(class UUIScene* Scene);
	void Initialize();
	UDataStoreClient* GetDataStoreClient() const { return DataStoreManager; }
	void GetSupportedUIStates(TArray<FUIStateResourceInfo>& OutSupportedStates, UClass* WidgetClass);
	DECLARE_FUNCTION(execGetSupportedUIStates);
	void InitializeGlobalDataStore() override;
	UBOOL Exec(const TCHAR* Cmd, FOutputDevice& Ar) override;
	void Send(ECallbackEventType InType, UObject* InObject) override;
};

#pragma pack(pop)

namespace UE3::RetailUnrealEd
{
UUISceneManager* GetUISceneManager();
}
