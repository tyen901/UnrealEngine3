#include "EnginePrivate.h"
#include "UIScene.h"
#include "SceneDataStore.h"
#include "UIObject.h"
#include "UIState.h"
#include "EngineUIPrivateClasses.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_TD
void UUIScene::Initialize(UUIScene* InOwnerScene, UUIObject* InOwner)
{
	if (!IsInitialized())
	{
		InitializeDefaultStates();
		USceneDataStore* Store = GetSceneDataStore();
		Store->OwnerScene = this;
		Store->InitializeDataStore();
		if (GIsGame && SceneTag != NAME_Transient)
		{
			GetDefaultContextMenu();
		}
		Super::Initialize(InOwnerScene, InOwner);
	}

	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		UUIObject* Child = Children(Index);
		Child->PreInitialize();
		Child->Initialize(this, NULL);
		Child->eventPostInitialize();
	}
	bInitialized = TRUE;
}

void UUIScene::LoadSceneDataValues()
{
	const TArray<UUIObject*> Widgets = GetChildren(TRUE, NULL);
	for (INT Index = 0; Index < Widgets.Num(); ++Index)
	{
		UUIObject* Widget = Widgets(Index);
		Widget->RefreshDefaultDataStoreBinding(UUIObject::TOOLTIP_BINDING_INDEX);
		Widget->RefreshDefaultDataStoreBinding(UUIObject::CONTEXTMENU_BINDING_INDEX);
		IUIDataStoreSubscriber* Subscriber = static_cast<IUIDataStoreSubscriber*>(
			Widget->GetInterfaceAddress(UUIDataStoreSubscriber::StaticClass()));
		if (Subscriber)
		{
			Subscriber->RefreshSubscriberValue(INDEX_NONE);
		}
	}
}

void UUIScene::SaveSceneDataValues(UBOOL bUnbindSubscribers)
{
	const TArray<UUIObject*> Widgets = GetChildren(TRUE, NULL);
	TArray<IUIDataStoreSubscriber*> Subscribers;
	TArray<UUIDataStore*> BoundDataStores;
	for (INT Index = 0; Index < Widgets.Num(); ++Index)
	{
		UUIObject* Widget = Widgets(Index);
		IUIDataStoreSubscriber* Subscriber = static_cast<IUIDataStoreSubscriber*>(
			Widget->GetInterfaceAddress(UUIDataStoreSubscriber::StaticClass()));
		if (Subscriber)
		{
			Subscribers.AddItem(Subscriber);
		}
		IUIDataStorePublisher* Publisher = static_cast<IUIDataStorePublisher*>(
			Widget->GetInterfaceAddress(UUIDataStorePublisher::StaticClass()));
		if (Publisher)
		{
			Publisher->SaveSubscriberValue(BoundDataStores, INDEX_NONE);
		}
	}
	if (SceneData)
	{
		BoundDataStores.AddUniqueItem(SceneData);
	}
	for (INT Index = 0; Index < BoundDataStores.Num(); ++Index)
	{
		BoundDataStores(Index)->OnCommit();
	}
	if (bUnbindSubscribers == TRUE)
	{
		for (INT Index = 0; Index < Subscribers.Num(); ++Index)
		{
			Subscribers(Index)->ClearBoundDataStores();
		}
	}
}

void UUIScene::UnbindSubscribers()
{
	const TArray<UUIObject*> Widgets = GetChildren(TRUE, NULL);
	TArray<IUIDataStoreSubscriber*> Subscribers;
	for (INT Index = 0; Index < Widgets.Num(); ++Index)
	{
		IUIDataStoreSubscriber* Subscriber = static_cast<IUIDataStoreSubscriber*>(
			Widgets(Index)->GetInterfaceAddress(UUIDataStoreSubscriber::StaticClass()));
		if (Subscriber)
		{
			Subscribers.AddItem(Subscriber);
		}
	}
	for (INT Index = 0; Index < Subscribers.Num(); ++Index)
	{
		Subscribers(Index)->ClearBoundDataStores();
	}
}

void UUIScene::PrepareForActivation()
{
	PreInitialize();
	RebuildKeyboardNavigation();
	LoadSceneDataValues();
	UBOOL bInitialActivation = TRUE;
	ProcessEvent(FindFunctionChecked(ENGINE_SceneActivated), &bInitialActivation);
	if (UUIInteraction* Controller = GetCurrentUIController())
	{
		Controller->PlayUISound(SceneOpenedCue, Max(UUIInteraction::GetPlayerIndex(PlayerOwner), 0));
	}
}

void UUIScene::ActivateScene(UBOOL bInitialActivation)
{
	if (!bInitialActivation)
	{
		UBOOL bReactivate = FALSE;
		ProcessEvent(FindFunctionChecked(ENGINE_SceneActivated), &bReactivate);
	}
	if (__OnSceneActivated__Delegate.IsCallable(this))
	{
		struct
		{
			UUIScene* ActivatedScene;
			UBOOL bInitialActivation;
		} Params = { this, bInitialActivation != FALSE };
		ProcessDelegate(ENGINE_OnSceneActivated, &__OnSceneActivated__Delegate, &Params);
	}
}

void UUIScene::DeactivateScene()
{
	ProcessEvent(FindFunctionChecked(ENGINE_SceneDeactivated), NULL);
	if (UUIInteraction* Controller = GetCurrentUIController())
	{
		Controller->PlayUISound(SceneClosedCue, Max(UUIInteraction::GetPlayerIndex(PlayerOwner), 0));
	}
	if (bSaveSceneValuesOnClose)
	{
		SaveSceneDataValues(TRUE);
	}
	else
	{
		UnbindSubscribers();
	}
	if (__OnSceneDeactivated__Delegate.IsCallable(this))
	{
		UUIScene* Sender = this;
		ProcessDelegate(ENGINE_OnSceneDeactivated, &__OnSceneDeactivated__Delegate, &Sender);
	}
}

void UUIScene::NotifyTopSceneChanged(UUIScene* NewTopScene)
{
	if (__OnTopSceneChanged__Delegate.IsCallable(this))
	{
		ProcessDelegate(ENGINE_OnTopSceneChanged, &__OnTopSceneChanged__Delegate, &NewTopScene);
	}
	const TArray<UUIObject*> Widgets = GetChildren(TRUE, NULL);
	const INT PlayerCount = UUIInteraction::GetPlayerCount();
	UClass* PressedClass = UUIState_Pressed::StaticClass();
	for (INT PlayerIndex = 0; PlayerIndex < PlayerCount; ++PlayerIndex)
	{
		for (INT Index = 0; Index < Widgets.Num(); ++Index)
		{
			UUIObject* Widget = Widgets(Index);
			if (Widget->HasActiveStateOfClass(PressedClass, PlayerIndex, NULL))
			{
				Widget->DeactivateStateByClass(PressedClass, PlayerIndex);
			}
		}
	}
}

UBOOL UUISceneClient::InitializeScene(UUIScene* Scene, ULocalPlayer* SceneOwner, UUIScene** InitializedScene)
{
	if (!Scene)
	{
		return FALSE;
	}
	UPackage* TransientPackage = GetTransientPackage();
	if (Scene->GetOutermost() != TransientPackage)
	{
		const FName SceneTag = Scene->SceneTag;
		const EObjectFlags SourceFlags = Scene->GetFlags();
		constexpr EObjectFlags LowFlagWord = MAXDWORD;
		FObjectDuplicationParameters Duplicate(Scene, TransientPackage);
		Duplicate.DestName = MakeUniqueObjectName(TransientPackage, Scene->GetClass(), SceneTag);
		Duplicate.FlagMask = (SourceFlags & LowFlagWord & ~RF_RootSet) | ~LowFlagWord;
		Duplicate.ApplyFlags = (SourceFlags & ~LowFlagWord & ~(RF_DisregardForGC | RF_Standalone)) | RF_Transient;
		Duplicate.bMigrateArchetypes = TRUE;
		Scene = CastChecked<UUIScene>(StaticDuplicateObjectEx(Duplicate));
		Scene->SceneTag = SceneTag;
	}

	Scene->PlayerOwner = SceneOwner;
	Scene->SceneClient = this;
	Scene->PreInitialize();
	if (!Scene->IsInitialized())
	{
		Scene->Initialize(NULL, NULL);
		Scene->eventPostInitialize();
	}
	if (InitializedScene)
	{
		*InitializedScene = Scene;
	}
	return TRUE;
}

UBOOL UUISceneClient::OpenScene(UUIScene*, ULocalPlayer*, UUIScene**)
{
	return FALSE;
}

UBOOL UUISceneClient::CloseScene(UUIScene*)
{
	return FALSE;
}

void UUISceneClient::execInitializeScene(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScene, Scene);
	P_GET_OBJECT_OPTX(ULocalPlayer, SceneOwner, NULL);
	P_GET_OBJECT_OPTX_REF(UUIScene, InitializedScene, NULL);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = InitializeScene(Scene, SceneOwner, pInitializedScene);
}

void UUISceneClient::execOpenScene(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScene, Scene);
	P_GET_OBJECT_OPTX(ULocalPlayer, SceneOwner, NULL);
	P_GET_OBJECT_OPTX_REF(UUIScene, OpenedScene, NULL);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = OpenScene(Scene, SceneOwner, pOpenedScene);
}

void UUISceneClient::execCloseScene(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScene, Scene);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = CloseScene(Scene);
}

UBOOL UGameUISceneClient::OpenScene(UUIScene* Scene, ULocalPlayer* SceneOwner, UUIScene** OpenedScene)
{
	if (!Scene)
	{
		return FALSE;
	}
	if (OpenedScene)
	{
		*OpenedScene = NULL;
	}
	if (FindSceneByTag(Scene->SceneTag, SceneOwner))
	{
		return FALSE;
	}
	UUIScene* Instance = NULL;
	if (!InitializeScene(Scene, SceneOwner, &Instance))
	{
		return FALSE;
	}
	ActivateInitializedScene(Instance);
	if (OpenedScene)
	{
		*OpenedScene = Instance;
	}
	return TRUE;
}

UBOOL UGameUISceneClient::CloseScene(UUIScene* Scene)
{
	if (!Scene)
	{
		return FALSE;
	}
	if (UUIScene* Instance = FindSceneByTag(Scene->SceneTag, Scene->PlayerOwner))
	{
		DeactivateInitializedScene(Instance);
		return TRUE;
	}
	return FALSE;
}

void UGameUISceneClient::ActivateInitializedScene(UUIScene* Scene)
{
	if (ActiveScenes.Num() && ActiveScenes.Last())
	{
		ActiveScenes.Last()->NotifyTopSceneChanged(Scene);
	}
	ActiveScenes.AddItem(Scene);

	const INT InitialPlayer = Scene->PlayerOwner ? UUIInteraction::GetPlayerIndex(Scene->PlayerOwner) : 0;
	Scene->LastPlayerIndex = InitialPlayer;
	Scene->PrepareForActivation();
	if (Scene->bUsesPrimitives)
	{
		RequestPrimitiveReinitialization(Scene);
	}
	const INT PlayerCount = Scene->GetSupportedPlayerCount();
	if (PlayerCount > 0)
	{
		for (INT PlayerIndex = 0; PlayerIndex < PlayerCount; ++PlayerIndex)
		{
			Scene->LastPlayerIndex = PlayerIndex;
			if (Scene->CanAcceptFocus(PlayerIndex))
			{
				Scene->SetFocus(NULL, PlayerIndex);
			}
		}
		Scene->LastPlayerIndex = InitialPlayer;
	}
	else if (Scene->CanAcceptFocus(InitialPlayer))
	{
		Scene->SetFocus(NULL, InitialPlayer);
	}
	OnActiveSceneStackChanged();
	Scene->ActivateScene(TRUE);
}

void UGameUISceneClient::DeactivateInitializedScene(UUIScene* Scene)
{
	static INT CloseDepth = 0;
	const TGuardValue<INT> CloseScope(CloseDepth, CloseDepth + 1);
	const INT FirstIndex = ActiveScenes.FindItemIndex(Scene);
	if (FirstIndex == INDEX_NONE)
	{
		return;
	}
	for (INT Index = ActiveScenes.Num() - 1; Index >= FirstIndex; --Index)
	{
		if (!ActiveScenes.IsValidIndex(Index))
		{
			continue;
		}
		UUIScene* Closing = ActiveScenes(Index);
		if (Closing->PlayerOwner == Scene->PlayerOwner && (!Closing->bExemptFromAutoClose || Index == FirstIndex))
		{
			if (Closing->bUsesPrimitives)
			{
				RequestPrimitiveReinitialization(NULL);
			}
			ActiveScenes.Remove(Index);
			UpdateActiveControlFromMouse();
			Closing->DeactivateScene();
		}
	}
	if (CloseDepth == 1)
	{
		OnActiveSceneStackChanged();
		if (ActiveScenes.Num())
		{
			ActiveScenes.Last()->ActivateScene(FALSE);
		}
	}
}

void UGameUISceneClient::OnActiveSceneStackChanged()
{
	UpdateCursorRenderStatus();
	UpdateInputProcessingStatus();
	RequestPausedUpdate();

	if (bRenderDebugInfo && DebugTarget)
	{
		if (UUIScene* DebugScene = DebugTarget->GetScene())
		{
			if (!ActiveScenes.ContainsItem(DebugScene))
			{
				DebugTarget = NULL;
			}
		}
	}
}

namespace
{
const Native* FindSceneClientNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUISceneClientexecGetInverseCanvasToScreen"), static_cast<Native>(&UUISceneClient::execGetInverseCanvasToScreen) },
		{ TEXT("intUUISceneClientexecGetCanvasToScreen"), static_cast<Native>(&UUISceneClient::execGetCanvasToScreen) },
		{ TEXT("intUUISceneClientexecUpdateCanvasToScreen"), static_cast<Native>(&UUISceneClient::execUpdateCanvasToScreen) },
		{ TEXT("intUUISceneClientexecChangeMouseCursor"), static_cast<Native>(&UUISceneClient::execChangeMouseCursor) },
		{ TEXT("intUUISceneClientexecSetMousePosition"), static_cast<Native>(&UUISceneClient::execSetMousePosition) },
		{ TEXT("intUUISceneClientexecCloseScene"), static_cast<Native>(&UUISceneClient::execCloseScene) },
		{ TEXT("intUUISceneClientexecOpenScene"), static_cast<Native>(&UUISceneClient::execOpenScene) },
		{ TEXT("intUUISceneClientexecInitializeScene"), static_cast<Native>(&UUISceneClient::execInitializeScene) },
		{ TEXT("intUUISceneClientexecIsSceneInitialized"), static_cast<Native>(&UUISceneClient::execIsSceneInitialized) },
		{ TEXT("intUUISceneClientexecIsUIActive"), static_cast<Native>(&UUISceneClient::execIsUIActive) },
		{ TEXT("intUUISceneClientexecChangeActiveSkin"), static_cast<Native>(&UUISceneClient::execChangeActiveSkin) },
	};
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailUISceneClientRegistrant(INT& Lookup)
{
	UUISceneClient::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSceneClientNative);
}
#endif
