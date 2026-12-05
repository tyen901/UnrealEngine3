#include "EnginePrivate.h"

#if UE3_RETAIL_TD
#include "UIAction.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"
#include "UIScreenObject.h"
#include "UISequence.h"
#include "UIList.h"
#include "UIScene.h"
#include "UnCoreNative.h"

IMPLEMENT_CLASS(UUIAction);
IMPLEMENT_CLASS(UUIAction_Scene);
IMPLEMENT_CLASS(UUIAction_GetValue);
IMPLEMENT_CLASS(UUIAction_DataStore);
IMPLEMENT_CLASS(UUIAction_GetCellValue);

static_assert(sizeof(UUIAction) == 0xe4);
static_assert(sizeof(UUIAction_Scene) == 0xe8);
static_assert(offsetof(UUIAction_Scene, Scene) == 0xe4);
static_assert(sizeof(UUIAction_GetValue) == sizeof(UUIAction));
static_assert(sizeof(UUIAction_DataStore) == 0xe8);
static_assert(offsetof(UUIAction_DataStore, BindingIndex) == 0xe4);
static_assert(sizeof(UUIAction_GetCellValue) == 0x124);
static_assert(offsetof(UUIAction_GetCellValue, CollectionIndex) == 0xe8);
static_assert(offsetof(UUIAction_GetCellValue, CellFieldName) == 0xec);
static_assert(offsetof(UUIAction_GetCellValue, CellFieldMarkup) == 0xf4);
static_assert(offsetof(UUIAction_GetCellValue, CellFieldStringValue) == 0x100);
static_assert(offsetof(UUIAction_GetCellValue, CellFieldImageValue) == 0x10c);
static_assert(offsetof(UUIAction_GetCellValue, CellFieldRangeValue) == 0x110);
static_assert(offsetof(UUIAction, Targets) == 0xd0);
static_assert(offsetof(UUIAction, GamepadID) == 0xdc);

UUIScreenObject* UUIAction::GetOwner()
{
	UUISequence* UISequence = Cast<UUISequence>(GetOuter());
	return UISequence ? UISequence->GetOwner() : NULL;
}

UUIScene* UUIAction::GetOwnerScene()
{
	UUIScreenObject* Owner = GetOwner();
	return Owner ? Owner->GetScene() : NULL;
}

void UUIAction::InitializeLinkedVariableValues()
{
	TArray<INT*> Variables;
	GetIntVars(Variables, TEXT("Player Index"));
	for (INT Index = 0; Index < Variables.Num(); ++Index)
	{
		*Variables(Index) = PlayerIndex;
	}

	Variables.Empty();
	GetIntVars(Variables, TEXT("Gamepad Id"));
	for (INT Index = 0; Index < Variables.Num(); ++Index)
	{
		*Variables(Index) = GamepadID;
	}
}

void UUIAction_Scene::InitializeLinkedVariableValues()
{
	Super::InitializeLinkedVariableValues();
	if (Scene)
	{
		TArray<UObject**> Variables;
		GetObjectVars(Variables, TEXT("Scene"));
		for (INT Index = 0; Index < Variables.Num(); ++Index)
		{
			*Variables(Index) = Scene;
		}
	}
}

void UUIAction::Activated()
{
	if (bAutoTargetOwner && Targets.Num() == 0)
	{
		if (UUIScreenObject* Owner = GetOwner())
			Targets.AddItem(Owner);
	}
	Super::Activated();
}

void UUIAction::DeActivated()
{
	if (bAutoTargetOwner && Targets.Num() == 1)
	{
		UUIScreenObject* Owner = GetOwner();
		if (Owner && Targets(0) == Owner)
			Targets.Empty();
	}
	Super::DeActivated();
}

namespace
{
FString ScriptCellMarkup(UUIDataProvider& Provider, FName CellTag)
{
	struct
	{
		FName DataTag;
		FString ReturnValue;
	} Parms{CellTag, FString()};
	Provider.ProcessEvent(Provider.FindFunctionChecked(ENGINE_GenerateScriptMarkupString), &Parms);
	return Parms.ReturnValue;
}

FString CellMarkup(const FUIDataStoreBinding& Binding, UUIDataProvider& Provider,
	INT ElementIndex, FName CellTag)
{
	UUIDataStore* Store = Binding.ResolvedDataStore;
	if (Store != NULL && Binding.DataStoreField != NAME_None)
	{
		return FString::Printf(TEXT("<%s:%s;%d.%s>"), *Store->Tag.ToString(),
			*Binding.DataStoreField.ToString(), ElementIndex, *CellTag.ToString());
	}
	return ScriptCellMarkup(Provider, CellTag);
}
}

UBOOL UUIAction_GetCellValue::TryReadCell(const FUIDataStoreBinding& Binding,
	IUIListElementProvider* Provider, INT ElementIndex)
{
	if (CellFieldName == NAME_None || Provider == NULL || ElementIndex == INDEX_NONE)
	{
		return FALSE;
	}

	const TScriptInterface<IUIListElementCellProvider> CellProvider =
		Provider->GetElementCellValueProvider(Binding.DataStoreField, ElementIndex);
	FUIProviderFieldValue Value;
	if (!CellProvider.GetObject() || !CellProvider.GetInterface() ||
		!CellProvider->GetCellFieldValue(Binding.DataStoreField, CellFieldName, ElementIndex, Value))
	{
		return FALSE;
	}

	CellFieldStringValue = Value.StringValue;
	CellFieldImageValue = Value.ImageValue;
	CellFieldRangeValue = Value.RangeValue;
	if (UUIDataProvider* DataProvider = Cast<UUIDataProvider>(CellProvider.GetObject()))
	{
		CellFieldMarkup = CellMarkup(Binding, *DataProvider, ElementIndex, CellFieldName);
	}
	return TRUE;
}

void UUIAction_GetCellValue::Activated()
{
	Super::Activated();
	UBOOL bFound = FALSE;
	if (CellFieldName != NAME_None)
	{
		for (INT Target = 0; Target < Targets.Num(); ++Target)
		{
			if (UUIList* List = Cast<UUIList>(Targets(Target)))
			{
				const INT ElementIndex = CollectionIndex != INDEX_NONE ? CollectionIndex :
					(List->Items.IsValidIndex(List->Index) ? List->Items(List->Index) : INDEX_NONE);
				bFound = List->DataProvider.GetObject() &&
					TryReadCell(List->DataSource, static_cast<IUIListElementProvider*>(List->DataProvider.GetInterface()), ElementIndex);
				break;
			}
		}
	}
	ActivateOutputLink(bFound ? 0 : 1);
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIAction_DataStore() { return UUIAction_DataStore::StaticClass(); }
UClass* StaticClassUIAction_GetCellValue() { return UUIAction_GetCellValue::StaticClass(); }

UClass* StaticClassUIAction_Scene()
{
	return UUIAction_Scene::StaticClass();
}
}

void UUIAction::execGetOwner(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UUIScreenObject**>(Result) = GetOwner();
}

void UUIAction::execGetOwnerScene(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UUIScene**>(Result) = GetOwnerScene();
}

class UUIAction_OpenScene : public UUIAction_Scene
{
public:
	UUIScene* OpenedScene;

	void Activated() override;
	DECLARE_CLASS(UUIAction_OpenScene, UUIAction_Scene, 0, Engine)
};

class UUIAction_CloseScene : public UUIAction_Scene
{
public:
	void Activated() override;
	DECLARE_CLASS(UUIAction_CloseScene, UUIAction_Scene, 0, Engine)
};

IMPLEMENT_CLASS(UUIAction_OpenScene);
IMPLEMENT_CLASS(UUIAction_CloseScene);
static_assert(sizeof(UUIAction_OpenScene) == 0xec);
static_assert(sizeof(UUIAction_CloseScene) == 0xe8);

void UUIAction_OpenScene::Activated()
{
	Super::Activated();
	UBOOL bOpened = FALSE;
	if (UGameUISceneClient* Client = UUIRoot::GetSceneClient())
	{
		UUIScreenObject* Owner = GetOwner();
		UUIScene* OwnerScene = Owner ? Owner->GetScene() : Scene;
		ULocalPlayer* Player = OwnerScene ? OwnerScene->GetPlayerOwner(PlayerIndex) : NULL;
		bOpened = Client->OpenScene(Scene, Player, &OpenedScene);
	}
	ActivateOutputLink(bOpened ? 0 : 1);
}

void UUIAction_CloseScene::Activated()
{
	Super::Activated();
	UBOOL bClosed = FALSE;
	if (UGameUISceneClient* Client = UUIRoot::GetSceneClient())
	{
		UUIScene* SceneToClose = Scene;
		if (!SceneToClose && bAutoTargetOwner)
		{
			SceneToClose = GetOwnerScene();
		}
		bClosed = Client->CloseScene(SceneToClose);
	}
	ActivateOutputLink(bClosed ? 0 : 1);
}

class UUIAction_CreateOnlineGame : public UUIAction
{
public:
	FName DataStoreName;
	FStringNoInit MapName;

	void Activated() override;
	DECLARE_CLASS(UUIAction_CreateOnlineGame, UUIAction, 0, Engine)
	NO_DEFAULT_CONSTRUCTOR(UUIAction_CreateOnlineGame)
};

IMPLEMENT_CLASS(UUIAction_CreateOnlineGame);
static_assert(sizeof(UUIAction_CreateOnlineGame) == 0xf8);
static_assert(offsetof(UUIAction_CreateOnlineGame, DataStoreName) == 0xe4);
static_assert(offsetof(UUIAction_CreateOnlineGame, MapName) == 0xec);

void UUIAction_CreateOnlineGame::Activated()
{
	UBOOL bSubmitted = FALSE;
	if (UDataStoreClient* Client = UUIInteraction::GetDataStoreClient())
	{
		if (UUIDataStore_OnlineGameSettings* Store =
			Cast<UUIDataStore_OnlineGameSettings>(Client->FindDataStore(DataStoreName)))
		{
			bSubmitted = Store->eventCreateGame(static_cast<BYTE>(UUIInteraction::GetPlayerControllerId(PlayerIndex)));
		}
	}
	ActivateOutputLink(bSubmitted == TRUE ? 1 : 0);
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIAction_OpenScene() { return UUIAction_OpenScene::StaticClass(); }
UClass* StaticClassUIAction_CloseScene() { return UUIAction_CloseScene::StaticClass(); }
UClass* StaticClassUIAction_CreateOnlineGame() { return UUIAction_CreateOnlineGame::StaticClass(); }

UClass* StaticClassUIAction_GetValue()
{
	return UUIAction_GetValue::StaticClass();
}
}

void InitializeRetailUIActionRegistrant(INT& Lookup)
{
	UUIAction::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, [](const TCHAR* Name) -> const Native*
	{
		static const struct
		{
			const TCHAR* Name;
			Native Function;
		} Entries[] =
		{
			{ TEXT("intUUIActionexecGetOwnerScene"), static_cast<Native>(&UUIAction::execGetOwnerScene) },
			{ TEXT("intUUIActionexecGetOwner"), static_cast<Native>(&UUIAction::execGetOwner) },
		};
		for (const auto& Entry : Entries)
		{
			if (appStrcmp(Name, Entry.Name) == 0)
				return &Entry.Function;
		}
		return NULL;
	});
}
#endif
