#include "RetailEditorFrame.h"
#include "EditorUISceneClient.h"
#include "EngineUserInterfaceClasses.h"
#include "RetailUnrealEdEngine.h"
#include "RetailUISceneManager.h"
#include "UIComponent.h"
#include "UIObject.h"
#include "UIStyleData.h"
#include "UILayerBase.h"
#include "UIScene.h"
#include "UISkin.h"
#include "UIState.h"
#include "UnCoreNative.h"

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

IMPLEMENT_CLASS(UUISceneManager);

namespace UE3::RetailUnrealEd
{
UClass* StaticClassUILayerRoot();
}

namespace
{
template <typename T, typename PropertyType>
T ReadEditorSceneProperty(UObject& Object, FName PropertyName)
{
	const PropertyType* Property = FindField<PropertyType>(Object.GetClass(), PropertyName);
	return Property ? *reinterpret_cast<const T*>(reinterpret_cast<const BYTE*>(&Object) + Property->Offset) : T();
}

const Native* FindUISceneManagerNative(const TCHAR* Name)
{
	static const Native GetSupportedUIStates = static_cast<Native>(&UUISceneManager::execGetSupportedUIStates);
	return appStrcmp(Name, TEXT("intUUISceneManagerexecGetSupportedUIStates")) == 0 ? &GetSupportedUIStates : NULL;
}
}

void UUISceneManager::Initialize()
{
	InitializeGlobalDataStore();

	for (TObjectIterator<UClass> It; It; ++It)
	{
		UClass* Class = *It;
		if (Class->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated))
		{
			continue;
		}
		if (Class->IsChildOf(UUIObject::StaticClass()) && Class->HasAnyClassFlags(CLASS_Placeable))
		{
			FUIObjectResourceInfo& Entry = *new(UIWidgetResources) FUIObjectResourceInfo;
			Entry.UIResource = Class->GetDefaultObject();
			Entry.FriendlyName = Class->GetDescription();
		}
		else if (Class->IsChildOf(UUIStyle_Data::StaticClass()))
		{
			FUIStyleResourceInfo& Entry = *new(UIStyleResources) FUIStyleResourceInfo;
			Entry.UIResource = Class->GetDefaultObject();
			Entry.FriendlyName = Class->GetDescription();
		}
		else if (Class->IsChildOf(UUIState::StaticClass()))
		{
			FUIStateResourceInfo& Entry = *new(UIStateResources) FUIStateResourceInfo;
			Entry.UIResource = Class->GetDefaultObject();
			Entry.FriendlyName = Class->GetDescription();
		}
	}

	for (INT Index = 0; Index < UIStateResources.Num(); ++Index)
	{
		FUIStateResourceInfo& Resource = UIStateResources(Index);
		UIStateResourceInfoMap.Set(Resource.UIResource->GetClass(), &Resource);
	}

	LoadInitialSkin();
	if (GCallbackEvent)
	{
		GCallbackEvent->Register(CALLBACK_UIEditor_StyleModified, this);
		GCallbackEvent->Register(CALLBACK_PreEditorClose, this);
	}
}

void UUISceneManager::LoadInitialSkin()
{
	if (!ActiveSkin)
	{
		const UUIInteraction* Defaults = UUIRoot::GetDefaultUIController();
		if (Defaults->UISkinName.Len())
		{
			ChangeActiveSkin(LoadObject<UUISkin>(NULL, *Defaults->UISkinName, NULL, LOAD_None, NULL));
		}
	}
}

UBOOL UUISceneManager::ChangeActiveSkin(UUISkin* Skin)
{
	if (!Skin)
	{
		return FALSE;
	}
	if (UUIDataStore* Previous = DataStoreManager->FindDataStore(FName(TEXT("Styles"))))
	{
		DataStoreManager->UnregisterDataStore(Previous);
	}
	if (!DataStoreManager->RegisterDataStore(Skin))
	{
		return FALSE;
	}

	ActiveSkin = Skin;
	ActiveSkin->Initialize();
	for (INT Index = 0; Index < SceneClients.Num(); ++Index)
	{
		SceneClients(Index)->UUISceneClient::ChangeActiveSkin(Skin);
	}
	return TRUE;
}

INT UUISceneManager::FindSceneClient(const UUIScene* Scene) const
{
	for (INT Index = 0; Index < SceneClients.Num(); ++Index)
	{
		if (SceneClients(Index)->Scene == Scene)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

UEditorUISceneClient* UUISceneManager::CreateSceneClient(UUIScene* Scene)
{
	check(Scene && !Scene->HasAnyFlags(RF_Transient));
	LoadInitialSkin();

	UEditorUISceneClient* Client = ConstructObject<UEditorUISceneClient>(
		UEditorUISceneClient::StaticClass(), this, NAME_None, RF_Transient);
	Client->SceneManager = this;
	Client->Scene = Scene;
	Client->DataStoreManager = DataStoreManager;
	Scene->SceneClient = Client;
	Client->InitializeClient(ActiveSkin);
	SceneClients.AddUniqueItem(Client);

	if (Scene->HasAnyFlags(RF_Public))
	{
		for (TObjectIterator<UObject> It; It; ++It)
		{
			if (It->HasAnyFlags(RF_Public) && It->IsIn(Scene))
			{
				It->Modify(TRUE);
				It->ClearFlags(RF_Public);
			}
		}
	}
	return Client;
}

UBOOL UUISceneManager::OpenScene(UUIScene* Scene)
{
	if (!Scene || !GApp || !GApp->EditorFrame || !GEngine->Client)
	{
		return FALSE;
	}
	const INT Index = FindSceneClient(Scene);
	UEditorUISceneClient* Client = Index == INDEX_NONE ? CreateSceneClient(Scene) : SceneClients(Index);
	if (!Client->OpenScene(Scene, NULL, NULL))
	{
		CloseScene(Scene);
		return FALSE;
	}
	return TRUE;
}

void UUISceneManager::CloseScene(UUIScene* Scene)
{
	const INT Index = FindSceneClient(Scene);
	if (Index != INDEX_NONE)
	{
		SceneClients(Index)->CloseScene(Scene);
		SceneClients.Remove(Index);
	}
}

void UUISceneManager::CloseAllScenes()
{
	while (SceneClients.Num())
	{
		CloseScene(SceneClients.Last()->Scene);
	}
}

void UUISceneManager::FinishDestroy()
{
	if (GCallbackEvent)
	{
		GCallbackEvent->UnregisterAll(this);
	}
	CloseAllScenes();
	Super::FinishDestroy();
}

void UUISceneManager::Send(ECallbackEventType InType)
{
	if (InType == CALLBACK_PreEditorClose)
	{
		CloseAllScenes();
	}
}

void UUISceneManager::InitializeGlobalDataStore()
{
	if (!DataStoreManager)
	{
		DataStoreManager = CreateGlobalDataStoreClient(this);
		DataStoreManager->InitializeDataStores();
	}
}

void UUISceneManager::GetSupportedUIStates(TArray<FUIStateResourceInfo>& OutSupportedStates, UClass* WidgetClass)
{
	OutSupportedStates.Empty();
	static const FName IsWidgetClassSupportedName(TEXT("IsWidgetClassSupported"));
	for (INT Index = 0; Index < UIStateResources.Num(); ++Index)
	{
		const FUIStateResourceInfo& StateResource = UIStateResources(Index);
		if (WidgetClass != NULL)
		{
			UUIState* State = CastChecked<UUIState>(StateResource.UIResource);
			struct
			{
				UClass* WidgetClass;
				UBOOL ReturnValue;
			} Parms = { WidgetClass, FALSE };
			State->ProcessEvent(State->FindFunctionChecked(IsWidgetClassSupportedName), &Parms);
			if (!Parms.ReturnValue)
			{
				continue;
			}
		}
		OutSupportedStates.AddItem(StateResource);
	}
}

void UUISceneManager::execGetSupportedUIStates(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(FUIStateResourceInfo, OutSupportedStates);
	P_GET_OBJECT_OPTX(UClass, WidgetClass, NULL);
	P_FINISH;
	GetSupportedUIStates(OutSupportedStates, WidgetClass);
}

UBOOL UUISceneManager::Exec(const TCHAR* Cmd, FOutputDevice& Ar)
{
	if (ParseCommand(&Cmd, TEXT("CLEANUPEVENTPROVIDERS")))
	{
		TArray<UUIScene*> Scenes;
		for (INT Index = 0; Index < SceneClients.Num(); ++Index)
		{
			if (SceneClients(Index)->SceneWindow)
			{
				Scenes.AddUniqueItem(SceneClients(Index)->Scene);
			}
		}

		for (TObjectIterator<UUIComp_Event> It; It; ++It)
		{
			UUIComp_Event* Provider = *It;
			UUIScreenObject* Owner = Provider->GetOuterUUIScreenObject();
			for (UObject* Outer = Owner->GetOuter(); Outer; Outer = Outer->GetOuter())
			{
				UUIScene* Scene = Cast<UUIScene>(Outer);
				if (Scene != NULL && Scenes.ContainsItem(Scene))
				{
					if (Owner->GetScene() == NULL)
					{
						debugf(TEXT("Cleaning up corrupted event provider '%s'"), *Provider->GetPathName());
						Provider->DetachEventContainer();
						Scene->MarkPackageDirty();
					}
					break;
				}
			}
		}
		return TRUE;
	}

	if (ParseCommand(&Cmd, TEXT("CLEANUPLAYERS")))
	{
		for (INT Index = 0; Index < SceneClients.Num(); ++Index)
		{
			if (SceneClients(Index)->SceneWindow)
			{
				Ar.Log(TEXT("Please close all UI editor windows and fully load all UI packages before running this command!"));
				return TRUE;
			}
		}

		UClass* RootLayerClass = UE3::RetailUnrealEd::StaticClassUILayerRoot();
		static const FName SceneName(TEXT("Scene"));
		for (TObjectIterator<UUILayerBase> It; It; ++It)
		{
			UUILayerBase* Layer = *It;
			if (!Layer->GetOuter()->IsA(UPackage::StaticClass()))
			{
				continue;
			}
			if (Layer->IsA(RootLayerClass))
			{
				UObject* Scene = ReadEditorSceneProperty<UObject*, UObjectProperty>(*Layer, SceneName);
				Ar.Logf(TEXT("Deleting old root layer for %s (%s)"), Scene ? *Scene->GetPathName() : TEXT("NULL"), *Layer->GetPathName());
			}
			else
			{
				static const FName LayerName(TEXT("LayerName"));
				const FString Name = ReadEditorSceneProperty<FString, UStrProperty>(*Layer, LayerName);
				Ar.Logf(TEXT("Deleting old child layer %s (%s)"), *Name, *Layer->GetPathName());
			}
			Layer->Modify(TRUE);
			Layer->ClearFlags(RF_Standalone);
		}
		CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, TRUE);
		return TRUE;
	}

	for (INT Index = 0; Index < SceneClients.Num(); ++Index)
	{
		if (SceneClients(Index)->Exec(Cmd, Ar))
		{
			return TRUE;
		}
	}
	return FALSE;
}

void UUISceneManager::Send(ECallbackEventType InType, UObject* InObject)
{
	UUISkin* UpdatedSkin = Cast<UUISkin>(InObject);
	if (UpdatedSkin == NULL)
	{
		return;
	}
	for (UUISkin* Skin = ActiveSkin; Skin && !Skin->HasAnyFlags(RF_ClassDefaultObject); Skin = Cast<UUISkin>(Skin->GetArchetype()))
	{
		if (Skin == UpdatedSkin)
		{
			UpdatedSkin->Initialize();
			break;
		}
	}
}

void InitializeRetailUISceneManagerRegistrant(INT& Lookup)
{
	UUISceneManager::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUISceneManagerNative);
}

namespace UE3::RetailUnrealEd
{
UUISceneManager* GetUISceneManager()
{
	UBrowserManager* Browser = GUnrealEd->GetBrowserManager();
	if (Browser->UISceneManager == NULL)
	{
		Browser->UISceneManager = ConstructObject<UUISceneManager>(UUISceneManager::StaticClass());
		Browser->UISceneManager->Initialize();
	}
	return Browser->UISceneManager;
}

UDataStoreClient* GetBrowserDataStoreClient()
{
	UBrowserManager* Browser = GUnrealEd ? GUnrealEd->GetBrowserManager() : NULL;
	UUISceneManager* SceneManager = Browser ? Browser->UISceneManager : NULL;
	return SceneManager ? SceneManager->GetDataStoreClient() : NULL;
}
}
