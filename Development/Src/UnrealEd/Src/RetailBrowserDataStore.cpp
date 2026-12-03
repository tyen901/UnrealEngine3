#include "Editor.h"
#include "EngineUserInterfaceClasses.h"
#include "RetailUnrealEdEngine.h"
#include "RetailUISceneManager.h"

static_assert(sizeof(FUIResourceInfo) == 0x10);
static_assert(sizeof(FUIObjectToolbarMapping) == 0x30);
static_assert(sizeof(UUISceneManager) == 0xd4);
static_assert(offsetof(UUISceneManager, ActiveSkin) == 0x48);
static_assert(offsetof(UUISceneManager, DataStoreManager) == 0x4c);
static_assert(offsetof(UUISceneManager, SceneClients) == 0x50);
static_assert(offsetof(UUISceneManager, UIWidgetResources) == 0x5c);
static_assert(offsetof(UUISceneManager, UIWidgetToolbarMaps) == 0x68);
static_assert(offsetof(UUISceneManager, UIStyleResources) == 0x74);
static_assert(offsetof(UUISceneManager, UIStateResources) == 0x80);
static_assert(offsetof(UUISceneManager, UIStateResourceInfoMap) == 0x8c);
static_assert(offsetof(UUISceneManager, TitleRegions) == 0xc8);
static_assert(offsetof(UUISceneManager, DlgUIDataStoreBrowser) == 0xd0);

void UUISceneManager::InitializeGlobalDataStore()
{
	if (!DataStoreManager)
	{
		DataStoreManager = CreateGlobalDataStoreClient(this);
		DataStoreManager->InitializeDataStores();
	}
}

namespace UE3::RetailUnrealEd
{
UDataStoreClient* GetBrowserDataStoreClient()
{
	UBrowserManager* Browser = GUnrealEd ? GUnrealEd->GetBrowserManager() : NULL;
	UUISceneManager* SceneManager = Browser ? Browser->UISceneManager : NULL;
	return SceneManager ? SceneManager->GetDataStoreClient() : NULL;
}
}
