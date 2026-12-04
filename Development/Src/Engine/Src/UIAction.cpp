#include "EnginePrivate.h"

#if UE3_RETAIL_TD
#include "UIAction.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"
#include "UIScreenObject.h"
#include "UISequence.h"
#include "UIScene.h"
#include "UnCoreNative.h"

IMPLEMENT_CLASS(UUIAction);
IMPLEMENT_CLASS(UUIAction_GetValue);

static_assert(sizeof(UUIAction) == 0xe4);
static_assert(sizeof(UUIAction_GetValue) == sizeof(UUIAction));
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
