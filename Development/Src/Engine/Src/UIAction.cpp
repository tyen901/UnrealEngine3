#include "EnginePrivate.h"

#if UE3_RETAIL_TD
#include "UIAction.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"
#include "UIScreenObject.h"
#include "UISequence.h"
#include "UIState.h"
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

const FString UUIAction::GetEdHelperClassName() const
{
	return TEXT("UnrealEd.UISequenceObjectHelper");
}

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
					List->GetCurrentItem();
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

class UUIAction_GetLoggedInPlayerCount : public UUIAction
{
public:
	INT TotalLoggedIn;
	INT NumOnlineEnabled;
	INT NumLocalOnly;
	INT MaxPlayers;

	void Activated() override;

	DECLARE_CLASS(UUIAction_GetLoggedInPlayerCount, UUIAction, 0, Engine)
};

class UUIAction_GetNATType : public UUIAction
{
public:
	BITFIELD bAlwaysOpen : 1;

	void Activated() override;

	DECLARE_CLASS(UUIAction_GetNATType, UUIAction, CLASS_Config, Engine)
	static const TCHAR* StaticConfigName() { return TEXT("UI"); }
};

class UUIAction_GetPrivilegeLevel : public UUIAction
{
public:
	INT PlayerId;
	BYTE PrivMode;

	void Activated() override;

	DECLARE_CLASS(UUIAction_GetPrivilegeLevel, UUIAction, 0, Engine)
};

class UUIAction_ShowKeyboardUI : public UUIAction
{
public:
	FStringNoInit TitleText;
	FStringNoInit DefaultText;
	FStringNoInit DescriptionText;
	BITFIELD bShouldValidate : 1;
	BITFIELD bIsPassword : 1;
	BITFIELD bIsDone : 1;
	FStringNoInit StringReturnValue;
	FStringNoInit TempStringReturnValue;

	void Activated() override;
	UBOOL UpdateOp(FLOAT DeltaTime) override;
	void DeActivated() override;

	DECLARE_CLASS(UUIAction_ShowKeyboardUI, UUIAction, 0, Engine)
};

class UUIAction_ShowLoginUI : public UUIAction
{
public:
	BITFIELD bIsDone : 1;
	BITFIELD bShowOnlineOnly : 1;

	void Activated() override;
	UBOOL UpdateOp(FLOAT DeltaTime) override;

	DECLARE_CLASS(UUIAction_ShowLoginUI, UUIAction, 0, Engine)
};

IMPLEMENT_CLASS(UUIAction_GetLoggedInPlayerCount);
IMPLEMENT_CLASS(UUIAction_GetNATType);
IMPLEMENT_CLASS(UUIAction_GetPrivilegeLevel);
IMPLEMENT_CLASS(UUIAction_ShowKeyboardUI);
IMPLEMENT_CLASS(UUIAction_ShowLoginUI);

static_assert(sizeof(UUIAction_GetLoggedInPlayerCount) == 0xf4);
static_assert(offsetof(UUIAction_GetLoggedInPlayerCount, MaxPlayers) == 0xf0);
static_assert(sizeof(UUIAction_GetNATType) == 0xe8);
static_assert(sizeof(UUIAction_GetPrivilegeLevel) == 0xec);
static_assert(offsetof(UUIAction_GetPrivilegeLevel, PlayerId) == 0xe4);
static_assert(sizeof(UUIAction_ShowKeyboardUI) == 0x124);
static_assert(offsetof(UUIAction_ShowKeyboardUI, StringReturnValue) == 0x10c);
static_assert(offsetof(UUIAction_ShowKeyboardUI, TempStringReturnValue) == 0x118);
static_assert(sizeof(UUIAction_ShowLoginUI) == 0xe8);

void UUIAction_GetLoggedInPlayerCount::Activated()
{
	ProcessEvent(FindFunctionChecked(ENGINE_GetLoginStatus), NULL);
	Super::Activated();
}

void UUIAction_GetNATType::Activated()
{
	INT OutputIndex = NAT_Unknown;
	if (bAlwaysOpen)
	{
		OutputIndex = NAT_Open;
	}
	else
	{
		struct
		{
			BYTE OutNATType;
			UBOOL ReturnValue;
		} Parms{NAT_Unknown, FALSE};
		ProcessEvent(FindFunctionChecked(ENGINE_GetNATType), &Parms);
		if (Parms.ReturnValue && Parms.OutNATType < NAT_MAX)
		{
			OutputIndex = Parms.OutNATType;
		}
	}
	ActivateOutputLink(OutputIndex);
}

void UUIAction_GetPrivilegeLevel::Activated()
{
	struct
	{
		INT ControllerId;
		BYTE ReturnValue;
	} Parms{UUIInteraction::GetPlayerControllerId(PlayerId), FPL_Disabled};
	ProcessEvent(FindFunctionChecked(ENGINE_GetPrivilegeLevel), &Parms);
	ActivateOutputLink(Parms.ReturnValue < FPL_MAX ? Parms.ReturnValue : FPL_Disabled);
	Super::Activated();
}

void UUIAction_ShowKeyboardUI::Activated()
{
	bIsDone = FALSE;
	ProcessEvent(FindFunctionChecked(ENGINE_ReadKeyboardInput), NULL);
	ActivateOutputLink(0);
}

UBOOL UUIAction_ShowKeyboardUI::UpdateOp(FLOAT DeltaTime)
{
	if (bIsDone)
	{
		StringReturnValue = static_cast<const FString&>(TempStringReturnValue);
	}
	return bIsDone;
}

void UUIAction_ShowKeyboardUI::DeActivated()
{
	ActivateOutputLink(1);
}

void UUIAction_ShowLoginUI::Activated()
{
	bIsDone = FALSE;
	ProcessEvent(FindFunctionChecked(ENGINE_ShowUI), NULL);
}

UBOOL UUIAction_ShowLoginUI::UpdateOp(FLOAT DeltaTime)
{
	return bIsDone;
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIAction_GetLoggedInPlayerCount() { return UUIAction_GetLoggedInPlayerCount::StaticClass(); }
UClass* StaticClassUIAction_GetNATType() { return UUIAction_GetNATType::StaticClass(); }
UClass* StaticClassUIAction_GetPrivilegeLevel() { return UUIAction_GetPrivilegeLevel::StaticClass(); }
UClass* StaticClassUIAction_ShowKeyboardUI() { return UUIAction_ShowKeyboardUI::StaticClass(); }
UClass* StaticClassUIAction_ShowLoginUI() { return UUIAction_ShowLoginUI::StaticClass(); }
}

class UUIAction_FindOnlineGames : public UUIAction
{
public:
	FName DataStoreName;

	void Activated() override;

	DECLARE_CLASS(UUIAction_FindOnlineGames, UUIAction, 0, Engine)
};

class UUIAction_JoinOnlineGame : public UUIAction
{
public:
	FOnlineGameSearchResult PendingGameJoin;
	AWorldInfo* CachedWorldInfo;
	BITFIELD bIsDone : 1;
	BITFIELD bResult : 1;

	void Activated() override;
	UBOOL UpdateOp(FLOAT DeltaTime) override;

	DECLARE_CLASS(UUIAction_JoinOnlineGame, UUIAction, 0, Engine)
};

class UUIAction_RefreshStats : public UUIAction
{
public:
	void Activated() override;

	DECLARE_CLASS(UUIAction_RefreshStats, UUIAction, 0, Engine)
};

class UUIAction_ShowGamercardForServerHost : public UUIAction
{
public:
	void Activated() override;

	DECLARE_CLASS(UUIAction_ShowGamercardForServerHost, UUIAction, 0, Engine)
};

class UUIAction_SaveProfileSettings : public UUIAction
{
public:
	BITFIELD bIsDone : 1;
	BITFIELD bWroteProfile : 1;

	void Activated() override;
	UBOOL UpdateOp(FLOAT DeltaTime) override;

	DECLARE_CLASS(UUIAction_SaveProfileSettings, UUIAction, 0, Engine)
};

class UUIAction_ShowDeviceSelectionUI : public UUIAction
{
public:
	INT SizeNeeded;
	BITFIELD bForceShowUI : 1;
	BITFIELD bIsDone : 1;
	BITFIELD bResult : 1;
	INT DeviceID;
	FStringNoInit DeviceName;

	void Activated() override;
	UBOOL UpdateOp(FLOAT DeltaTime) override;
	virtual void WriteToVariables();
	DECLARE_FUNCTION(execWriteToVariables);

	DECLARE_CLASS(UUIAction_ShowDeviceSelectionUI, UUIAction, 0, Engine)
};

IMPLEMENT_CLASS(UUIAction_FindOnlineGames);
IMPLEMENT_CLASS(UUIAction_JoinOnlineGame);
IMPLEMENT_CLASS(UUIAction_RefreshStats);
IMPLEMENT_CLASS(UUIAction_ShowGamercardForServerHost);
IMPLEMENT_CLASS(UUIAction_SaveProfileSettings);
IMPLEMENT_CLASS(UUIAction_ShowDeviceSelectionUI);

static_assert(sizeof(UUIAction_FindOnlineGames) == 0xec);
static_assert(offsetof(UUIAction_FindOnlineGames, DataStoreName) == 0xe4);
static_assert(sizeof(UUIAction_JoinOnlineGame) == 0xf4);
static_assert(offsetof(UUIAction_JoinOnlineGame, PendingGameJoin) == 0xe4);
static_assert(offsetof(UUIAction_JoinOnlineGame, CachedWorldInfo) == 0xec);
static_assert(sizeof(UUIAction_RefreshStats) == 0xe4);
static_assert(sizeof(UUIAction_ShowGamercardForServerHost) == 0xe4);
static_assert(sizeof(UUIAction_SaveProfileSettings) == 0xe8);
static_assert(sizeof(UUIAction_ShowDeviceSelectionUI) == 0xfc);
static_assert(offsetof(UUIAction_ShowDeviceSelectionUI, DeviceID) == 0xec);
static_assert(offsetof(UUIAction_ShowDeviceSelectionUI, DeviceName) == 0xf0);

void UUIAction_FindOnlineGames::Activated()
{
	UBOOL bSubmitted = FALSE;
	if (UDataStoreClient* Client = UUIInteraction::GetDataStoreClient())
	{
		if (UUIDataStore_OnlineGameSearch* Store =
			Cast<UUIDataStore_OnlineGameSearch>(Client->FindDataStore(DataStoreName)))
		{
			UIDataStore_OnlineGameSearch_eventSubmitGameSearch_Parms Parms(EC_EventParm);
			Parms.ControllerIndex = static_cast<BYTE>(UUIInteraction::GetPlayerControllerId(PlayerIndex));
			Parms.bInvalidateExistingSearchResults = TRUE;
			Parms.ReturnValue = FALSE;
			Store->ProcessEvent(Store->FindFunctionChecked(ENGINE_SubmitGameSearch), &Parms);
			bSubmitted = Parms.ReturnValue == TRUE;
		}
	}
	ActivateOutputLink(bSubmitted ? 1 : 0);
}

void UUIAction_JoinOnlineGame::Activated()
{
	bIsDone = TRUE;
	for (INT TargetIndex = 0; TargetIndex < Targets.Num(); ++TargetIndex)
	{
		UUIList* List = Cast<UUIList>(Targets(TargetIndex));
		if (!List)
			continue;

		const INT SelectedItem = List->GetCurrentItem();
		if (SelectedItem != INDEX_NONE)
		{
			if (UUIDataStore_OnlineGameSearch* Store =
				Cast<UUIDataStore_OnlineGameSearch>(List->DataSource.ResolvedDataStore))
			{
				UIDataStore_OnlineGameSearch_eventGetSearchResultFromIndex_Parms SearchParms(EC_EventParm);
				SearchParms.ListIndex = SelectedItem;
				SearchParms.Result = FOnlineGameSearchResult(EC_EventParm);
				SearchParms.ReturnValue = FALSE;
				Store->ProcessEvent(Store->FindFunctionChecked(ENGINE_GetSearchResultFromIndex), &SearchParms);
				if (SearchParms.ReturnValue)
				{
					bIsDone = FALSE;
					struct
					{
						BYTE ControllerId;
						FOnlineGameSearchResult GameToJoin;
						AWorldInfo* InWorldInfo;
					} Parms{
						static_cast<BYTE>(UUIInteraction::GetPlayerControllerId(PlayerIndex)),
						SearchParms.Result,
						GWorld ? GWorld->GetWorldInfo() : NULL
					};
					ProcessEvent(FindFunctionChecked(ENGINE_JoinOnlineGame), &Parms);
				}
			}
		}
		break;
	}
}

UBOOL UUIAction_JoinOnlineGame::UpdateOp(FLOAT DeltaTime)
{
	if (bIsDone)
	{
		ActivateOutputLink(bResult ? 1 : 0);
	}
	return bIsDone;
}

void UUIAction_RefreshStats::Activated()
{
	Super::Activated();
	UBOOL bSubmitted = FALSE;
	for (INT TargetIndex = 0; TargetIndex < Targets.Num(); ++TargetIndex)
	{
		UUIList* List = Cast<UUIList>(Targets(TargetIndex));
		if (!List)
			continue;

		List->DataSource.ResolveMarkup(TScriptInterface<IUIDataStoreSubscriber>(List));
		if (UUIDataStore_OnlineStats* Store = Cast<UUIDataStore_OnlineStats>(List->DataSource.ResolvedDataStore))
		{
			UIDataStore_OnlineStats_eventRefreshStats_Parms Parms(EC_EventParm);
			Parms.ControllerIndex = static_cast<BYTE>(UUIInteraction::GetPlayerControllerId(PlayerIndex));
			Parms.ReturnValue = FALSE;
			Store->ProcessEvent(Store->FindFunctionChecked(ENGINE_RefreshStats), &Parms);
			bSubmitted = Parms.ReturnValue == TRUE;
		}
		break;
	}
	ActivateOutputLink(bSubmitted ? 1 : 0);
}

void UUIAction_ShowGamercardForServerHost::Activated()
{
	UBOOL bShown = FALSE;
	for (INT TargetIndex = 0; TargetIndex < Targets.Num(); ++TargetIndex)
	{
		UUIList* List = Cast<UUIList>(Targets(TargetIndex));
		if (!List)
		{
			continue;
		}

		const INT SelectedItem = List->GetCurrentItem();
		if (SelectedItem != INDEX_NONE)
		{
			if (UUIDataStore_OnlineGameSearch* Store =
				Cast<UUIDataStore_OnlineGameSearch>(List->DataSource.ResolvedDataStore))
			{
				UIDataStore_OnlineGameSearch_eventShowHostGamercard_Parms Parms(EC_EventParm);
				Parms.ControllerIndex = static_cast<BYTE>(UUIInteraction::GetPlayerControllerId(PlayerIndex));
				Parms.ListIndex = SelectedItem;
				Parms.ReturnValue = FALSE;
				Store->ProcessEvent(Store->FindFunctionChecked(ENGINE_ShowHostGamercard), &Parms);
				bShown = Parms.ReturnValue == TRUE;
			}
		}
		break;
	}
	ActivateOutputLink(bShown ? 1 : 0);
}

void UUIAction_SaveProfileSettings::Activated()
{
	bIsDone = TRUE;
	UDataStoreClient* Client = UUIInteraction::GetDataStoreClient();
	if (Client && GEngine && GEngine->GamePlayers.IsValidIndex(PlayerIndex))
	{
		if (UUIDataStore_OnlinePlayerData* Store = Cast<UUIDataStore_OnlinePlayerData>(
			Client->FindDataStore(FName(TEXT("OnlinePlayerData")), GEngine->GamePlayers(PlayerIndex))))
		{
			ProcessEvent(FindFunctionChecked(ENGINE_RegisterDelegate), NULL);
			UBOOL bSubmitted = FALSE;
			Store->ProcessEvent(Store->FindFunctionChecked(ENGINE_SaveProfileData), &bSubmitted);
			if (!bSubmitted)
			{
				ProcessEvent(FindFunctionChecked(ENGINE_ClearDelegate), NULL);
			}
		}
	}
}

UBOOL UUIAction_SaveProfileSettings::UpdateOp(FLOAT DeltaTime)
{
	ActivateOutputLink(bWroteProfile ? 1 : 0);
	return bIsDone;
}

void UUIAction_ShowDeviceSelectionUI::Activated()
{
	bIsDone = FALSE;
	bResult = FALSE;
	ProcessEvent(FindFunctionChecked(ENGINE_SelectDevice), NULL);
}

UBOOL UUIAction_ShowDeviceSelectionUI::UpdateOp(FLOAT DeltaTime)
{
	if (bIsDone)
	{
		ActivateOutputLink(bResult ? 1 : 0);
	}
	return bIsDone;
}

void UUIAction_ShowDeviceSelectionUI::WriteToVariables()
{
	TArray<INT*> DeviceIds;
	GetIntVars(DeviceIds, TEXT("DeviceID"));
	for (INT Index = 0; Index < DeviceIds.Num(); ++Index)
	{
		*DeviceIds(Index) = DeviceID;
	}

	TArray<FString*> DeviceNames;
	GetStringVars(DeviceNames, TEXT("Device Name"));
	for (INT Index = 0; Index < DeviceNames.Num(); ++Index)
	{
		*DeviceNames(Index) = DeviceName;
	}
}

void UUIAction_ShowDeviceSelectionUI::execWriteToVariables(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	WriteToVariables();
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIAction_FindOnlineGames() { return UUIAction_FindOnlineGames::StaticClass(); }
UClass* StaticClassUIAction_JoinOnlineGame() { return UUIAction_JoinOnlineGame::StaticClass(); }
UClass* StaticClassUIAction_RefreshStats() { return UUIAction_RefreshStats::StaticClass(); }
UClass* StaticClassUIAction_ShowGamercardForServerHost() { return UUIAction_ShowGamercardForServerHost::StaticClass(); }
UClass* StaticClassUIAction_SaveProfileSettings() { return UUIAction_SaveProfileSettings::StaticClass(); }
}

void InitializeRetailUIAction_ShowDeviceSelectionUIRegistrant(INT& Lookup)
{
	UUIAction_ShowDeviceSelectionUI::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, [](const TCHAR* Name) -> const Native*
	{
		static const Native Write = static_cast<Native>(&UUIAction_ShowDeviceSelectionUI::execWriteToVariables);
		return appStrcmp(Name, TEXT("intUUIAction_ShowDeviceSelectionUIexecWriteToVariables")) == 0
			? &Write : NULL;
	});
}

class UUIAction_ActivateLevelEvent : public UUIAction
{
public:
	FName EventName;

	void Activated() override;

	DECLARE_CLASS(UUIAction_ActivateLevelEvent, UUIAction, 0, Engine)
};

class UUIAction_ChangeState : public UUIAction
{
public:
	UClass* StateType;
	UUIState* TargetState;
	BITFIELD bStateChangeFailed : 1;

	DECLARE_ABSTRACT_CLASS(UUIAction_ChangeState, UUIAction, 0, Engine)

protected:
	void ApplyStateChange(UBOOL bActivate);
};

class UUIAction_ActivateState : public UUIAction_ChangeState
{
public:
	void Activated() override { ApplyStateChange(TRUE); }

	DECLARE_CLASS(UUIAction_ActivateState, UUIAction_ChangeState, 0, Engine)
};

class UUIAction_DeactivateState : public UUIAction_ChangeState
{
public:
	void Activated() override { ApplyStateChange(FALSE); }

	DECLARE_CLASS(UUIAction_DeactivateState, UUIAction_ChangeState, 0, Engine)
};

class UUIAction_GetLastFocused : public UUIAction
{
public:
	UUIScreenObject* Parent;
	UUIScreenObject* LastFocused;

	void Activated() override;

	DECLARE_CLASS(UUIAction_GetLastFocused, UUIAction, 0, Engine)
};

class UUIAction_GetListIndex : public UUIAction_GetValue
{
public:
	void Activated() override;

	DECLARE_CLASS(UUIAction_GetListIndex, UUIAction_GetValue, 0, Engine)
};

class UUIAction_GetListItemCount : public UUIAction
{
public:
	INT ItemCount;

	void Activated() override;

	DECLARE_CLASS(UUIAction_GetListItemCount, UUIAction, 0, Engine)
};

class UUIAction_SetFocus : public UUIAction
{
public:
	void Activated() override;

	DECLARE_CLASS(UUIAction_SetFocus, UUIAction, 0, Engine)
};

class UUIAction_PlayUISoundCue : public UUIAction
{
public:
	FStringNoInit SoundCueName;

	void Activated() override;

	DECLARE_CLASS(UUIAction_PlayUISoundCue, UUIAction, 0, Engine)
};

IMPLEMENT_CLASS(UUIAction_ActivateLevelEvent);
IMPLEMENT_CLASS(UUIAction_ChangeState);
IMPLEMENT_CLASS(UUIAction_ActivateState);
IMPLEMENT_CLASS(UUIAction_DeactivateState);
IMPLEMENT_CLASS(UUIAction_GetLastFocused);
IMPLEMENT_CLASS(UUIAction_GetListIndex);
IMPLEMENT_CLASS(UUIAction_GetListItemCount);
IMPLEMENT_CLASS(UUIAction_SetFocus);
IMPLEMENT_CLASS(UUIAction_PlayUISoundCue);

static_assert(sizeof(UUIAction_ActivateLevelEvent) == 0xec);
static_assert(offsetof(UUIAction_ActivateLevelEvent, EventName) == 0xe4);
static_assert(sizeof(UUIAction_ChangeState) == 0xf0);
static_assert(offsetof(UUIAction_ChangeState, StateType) == 0xe4);
static_assert(offsetof(UUIAction_ChangeState, TargetState) == 0xe8);
static_assert(sizeof(UUIAction_ActivateState) == 0xf0);
static_assert(sizeof(UUIAction_DeactivateState) == 0xf0);
static_assert(sizeof(UUIAction_GetLastFocused) == 0xec);
static_assert(offsetof(UUIAction_GetLastFocused, Parent) == 0xe4);
static_assert(offsetof(UUIAction_GetLastFocused, LastFocused) == 0xe8);
static_assert(sizeof(UUIAction_GetListIndex) == 0xe4);
static_assert(sizeof(UUIAction_GetListItemCount) == 0xe8);
static_assert(offsetof(UUIAction_GetListItemCount, ItemCount) == 0xe4);
static_assert(sizeof(UUIAction_SetFocus) == 0xe4);
static_assert(sizeof(UUIAction_PlayUISoundCue) == 0xf0);
static_assert(offsetof(UUIAction_PlayUISoundCue, SoundCueName) == 0xe4);

void UUIAction_ActivateLevelEvent::Activated()
{
	AActor* Instigator = NULL;
	if (UUIScreenObject* Owner = GetOwner())
	{
		if (!GEngine->GamePlayers.IsValidIndex(PlayerIndex))
		{
			PlayerIndex = 0;
		}
		if (ULocalPlayer* Player = Owner->GetPlayerOwner(PlayerIndex))
		{
			Instigator = Player->Actor;
		}
	}

	UBOOL bDispatched = FALSE;
	AWorldInfo* WorldInfo = GWorld ? GWorld->GetWorldInfo() : NULL;
	if (USequence* GameSequence = WorldInfo ? WorldInfo->GetGameSequence() : NULL)
	{
		TArray<USequenceObject*> Listeners;
		GameSequence->GetRootSequence()->FindSeqObjectsByClass(
			USeqEvent_RemoteEvent::StaticClass(), Listeners, TRUE);
		for (INT Index = 0; Index < Listeners.Num(); ++Index)
		{
			USeqEvent_RemoteEvent* Listener = static_cast<USeqEvent_RemoteEvent*>(Listeners(Index));
			if (Listener && Listener->EventName == EventName && Listener->bEnabled)
			{
				Listener->CheckActivate(WorldInfo, Instigator, FALSE, NULL, FALSE);
				bDispatched = TRUE;
			}
		}
	}
	ActivateOutputLink(bDispatched ? 1 : 0);
}

void UUIAction_ChangeState::ApplyStateChange(UBOOL bActivate)
{
	bStateChangeFailed = FALSE;
	Super::Activated();
	if (!bCallHandler)
	{
		for (INT Index = 0; Index < Targets.Num(); ++Index)
		{
			if (UUIScreenObject* Widget = Cast<UUIScreenObject>(Targets(Index)))
			{
				UBOOL bChanged;
				if (TargetState)
				{
					bChanged = bActivate
						? Widget->ActivateState(TargetState, PlayerIndex)
						: Widget->DeactivateState(TargetState, PlayerIndex);
					if (!bChanged)
					{
						const UBOOL bInStateStack = Widget->StateStack.ContainsItem(TargetState);
						bChanged = bActivate ? bInStateStack : !bInStateStack;
					}
				}
				else
				{
					bChanged = bActivate
						? Widget->ActivateStateByClass(StateType, PlayerIndex)
						: Widget->DeactivateStateByClass(StateType, PlayerIndex);
					if (!bChanged)
					{
						const UBOOL bActive = Widget->HasActiveStateOfClass(StateType, PlayerIndex, NULL);
						bChanged = bActivate ? bActive : !bActive;
					}
				}
				bStateChangeFailed |= !bChanged;
			}
		}
	}
	ActivateOutputLink(bStateChangeFailed ? 1 : 0);
}

void UUIAction_GetLastFocused::Activated()
{
	UUIScreenObject* FocusParent = Parent;
	if (!FocusParent)
	{
		if (UUIScreenObject* Owner = GetOwner())
		{
			FocusParent = Owner->GetScene();
		}
	}
	LastFocused = FocusParent ? FocusParent->GetLastFocusedControl(TRUE, 0) : NULL;
	ActivateOutputLink(LastFocused ? 0 : 1);
}

void UUIAction_GetListIndex::Activated()
{
	Super::Activated();

	TArray<UUIList*> Lists;
	for (INT Index = 0; Index < Targets.Num(); ++Index)
	{
		if (UUIList* List = Cast<UUIList>(Targets(Index)))
		{
			Lists.AddItem(List);
		}
	}

	TArray<INT*> CurrentItems;
	GetIntVars(CurrentItems, TEXT("Current Item"));
	if (Lists.Num() == CurrentItems.Num())
	{
		for (INT Index = 0; Index < Lists.Num(); ++Index)
		{
			const INT Item = Lists(Index)->GetCurrentItem();
			*CurrentItems(Index) = Item;
			if (Item != INDEX_NONE)
			{
				ActivateOutputLink(0);
			}
			else if (OutputLinks.Num() > 1)
			{
				ActivateOutputLink(1);
			}
		}
	}
}

void UUIAction_GetListItemCount::Activated()
{
	for (INT Index = 0; Index < Targets.Num(); ++Index)
	{
		if (const UUIList* List = Cast<UUIList>(Targets(Index)))
		{
			ItemCount = List->GetItemCount();
			return;
		}
	}
	ItemCount = 0;
}

void UUIAction_SetFocus::Activated()
{
	Super::Activated();
	for (INT Index = 0; Index < Targets.Num(); ++Index)
	{
		if (UUIScreenObject* Target = Cast<UUIScreenObject>(Targets(Index)))
		{
			Target->SetFocus(NULL, 0);
		}
	}
}

void UUIAction_PlayUISoundCue::Activated()
{
	Super::Activated();

	UBOOL bPlayed = FALSE;
	if (SoundCueName.Len() > 0)
	{
		if (UUIInteraction* Controller = UUIRoot::GetCurrentUIController())
		{
			bPlayed = Controller->PlayUISound(FName(*SoundCueName), PlayerIndex);
		}
	}
	ActivateOutputLink(bPlayed == TRUE ? 0 : 1);
}

class UUIAction_MoveListItem : public UUIAction
{
public:
	INT ElementIndex;
	INT MoveCount;

	void Activated() override;

	DECLARE_CLASS(UUIAction_MoveListItem, UUIAction, 0, Engine)
};

IMPLEMENT_CLASS(UUIAction_MoveListItem);
static_assert(sizeof(UUIAction_MoveListItem) == 0xec);
static_assert(offsetof(UUIAction_MoveListItem, ElementIndex) == 0xe4);
static_assert(offsetof(UUIAction_MoveListItem, MoveCount) == 0xe8);

void UUIAction_MoveListItem::Activated()
{
	Super::Activated();

	UBOOL bMoved = FALSE;
	for (INT Target = 0; Target < Targets.Num(); ++Target)
	{
		if (UUIList* List = Cast<UUIList>(Targets(Target)))
		{
			bMoved = List->MoveElement(ElementIndex != INDEX_NONE ? ElementIndex : List->Index, MoveCount);
			break;
		}
	}
	ActivateOutputLink(bMoved == TRUE ? 1 : 0);
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIAction_MoveListItem() { return UUIAction_MoveListItem::StaticClass(); }
UClass* StaticClassUIAction_ActivateLevelEvent() { return UUIAction_ActivateLevelEvent::StaticClass(); }
UClass* StaticClassUIAction_ChangeState() { return UUIAction_ChangeState::StaticClass(); }
UClass* StaticClassUIAction_ActivateState() { return UUIAction_ActivateState::StaticClass(); }
UClass* StaticClassUIAction_DeactivateState() { return UUIAction_DeactivateState::StaticClass(); }
UClass* StaticClassUIAction_GetLastFocused() { return UUIAction_GetLastFocused::StaticClass(); }
UClass* StaticClassUIAction_GetListIndex() { return UUIAction_GetListIndex::StaticClass(); }
UClass* StaticClassUIAction_GetListItemCount() { return UUIAction_GetListItemCount::StaticClass(); }
UClass* StaticClassUIAction_SetFocus() { return UUIAction_SetFocus::StaticClass(); }
UClass* StaticClassUIAction_PlayUISoundCue() { return UUIAction_PlayUISoundCue::StaticClass(); }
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
