#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"
#include "UIInputConfiguration.h"
#include "UIScreenObject.h"
#include "UIState.h"
#if UE3_RETAIL_TD
#include "EngineMaterialClasses.h"
#include "UIObject.h"
#include "UIPrefabInstance.h"
#include "UIScene.h"
#include "UISkin.h"
#include "UITexture.h"
#include "UnUIMarkupResolver.h"
#endif

#define DEFINE_UIKEY(Name) FName UIKEY_##Name;
#include "UnUIKeys.h"

IMPLEMENT_CLASS(UUIRoot);
IMPLEMENT_CLASS(UInteraction);
IMPLEMENT_CLASS(UUISceneClient);
IMPLEMENT_CLASS(UGameUISceneClient);

UBOOL UUISceneClient::UsesPostProcess() const
{
#if UE3_RETAIL_TD
	return bEnablePostProcess && UIScenePostProcess && IsUIActive(SCENEFILTER_UsesPostProcessing);
#else
	return bEnablePostProcess && IsUIActive(SCENEFILTER_UsesPostProcessing);
#endif
}

UBOOL UUISceneClient::Exec(const TCHAR* Cmd, FOutputDevice& Ar)
{
	return ScriptConsoleExec(Cmd, Ar, this) != FALSE;
}

#if UE3_RETAIL_TD
UBOOL UGameUISceneClient::IsSceneInitialized(const UUIScene* Scene) const
{
	return Scene && Scene->IsInitialized()
		&& (ActiveScenes.ContainsItem(const_cast<UUIScene*>(Scene)) || Scene->bIssuedPreRenderCallback);
}

void UUISceneClient::execIsSceneInitialized(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScene, Scene);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsSceneInitialized(Scene);
}
#endif

BYTE UGameUISceneClient::GetCurrentNetMode()
{
	return GWorld ? GWorld->GetNetMode() : NM_MAX;
}

UBOOL UGameUISceneClient::CanUnpauseInternalUI()
{
	return !IsUIActive(SCENEFILTER_PausersOnly);
}

void UGameUISceneClient::RequestInputProcessingUpdate()
{
	bUpdateInputProcessingStatus = TRUE;
}

#if UE3_RETAIL_TD
static_assert(sizeof(UUIRoot) == 0x3c);
static_assert(sizeof(UInteraction) == 0x6c);
static_assert(sizeof(FUIInputActionAlias) == 0x14);
static_assert(sizeof(FUIInputAliasValue) == 0x0c);
static_assert(offsetof(FUIInputAliasValue, InputAliasName) == 0x04);
static_assert(sizeof(FUIInputAliasMap) == 0x3c);
static_assert(sizeof(FUIInputAliasStateMap) == 0x1c);
static_assert(sizeof(FUIInputAliasClassMap) == 0x94);
static_assert(offsetof(FUIInputAliasClassMap, StateLookupTable) == 0x1c);
static_assert(offsetof(FUIInputAliasClassMap, StateReverseLookupTable) == 0x58);
static_assert(sizeof(FUIKeyRepeatData) == 0x10);
static_assert(sizeof(FUIAxisEmulationData) == 0x14);
static_assert(sizeof(UUIInteraction) == 0x1a8);
static_assert(offsetof(UUIInteraction, SceneClientClass) == 0x74);
static_assert(offsetof(UUIInteraction, SceneClient) == 0x78);
static_assert(offsetof(UGameViewportClient, UIController) == 0x5c);
static_assert(offsetof(UEngine, GameViewport) == 0x2c8);
static_assert(offsetof(UUIInteraction, UISoundCueNames) == 0x88);
static_assert(offsetof(UUIInteraction, DataStoreManager) == 0xa0);
static_assert(offsetof(UUIInteraction, UIInputConfig) == 0xa4);
static_assert(offsetof(UUIInteraction, WidgetInputAliasLookupTable) == 0xa8);
static_assert(offsetof(UUIInteraction, AxisEmulationDefinitions) == 0x118);
static_assert(offsetof(UUIInteraction, AxisInputEmulation) == 0x154);
static_assert(offsetof(UUIInteraction, CanvasScene) == 0x1a4);

IMPLEMENT_CLASS(UUIInteraction);

UUIInteraction::UUIInteraction()
	: bIsUIPrimitiveSceneInitialized(FALSE)
	, CanvasScene(NULL)
{
}

void UUIInteraction::Init()
{
	Super::Init();

	if (bFocusedStateRules)
	{
		UUIState_Focused* Focused = UUIState_Focused::StaticClass()->GetDefaultObject<UUIState_Focused>();
		UUIState_Active* Active = UUIState_Active::StaticClass()->GetDefaultObject<UUIState_Active>();
		Exchange(Focused->StackPriority, Active->StackPriority);
	}

#define DEFINE_KEY(Name, SupportedEvent) if (SupportedEvent == SIE_MouseButton) { SupportedDoubleClickKeys.AddItem(KEY_##Name); }
#include "UnKeys.h"
#undef DEFINE_KEY

#define DEFINE_UIKEY(Name) UIKEY_##Name = FName(TEXT(#Name));
#include "UnUIKeys.h"

	InitializeUIInputAliasNames();
	InitializeAxisInputEmulations();
	InitializeGlobalDataStore();

	SceneClient = ConstructObject<UGameUISceneClient>(SceneClientClass, this, NAME_None, RF_Transient);
	SceneClient->DataStoreManager = DataStoreManager;

	UUISkin* Skin = UISkinName.Len()
		? LoadObject<UUISkin>(NULL, *UISkinName, NULL, LOAD_None, NULL)
		: NULL;
	if (!Skin)
	{
		Skin = LoadObject<UUISkin>(NULL, TEXT("DefaultUISkin.DefaultSkin"), NULL, LOAD_None, NULL);
	}
	SceneClient->InitializeClient(Skin);

	if (FCanvasScene* PreviousScene = GetUIPrimitiveScene())
	{
		PreviousScene->Release();
	}
	CanvasScene = new FCanvasScene();
}

static_assert(sizeof(UUIPrefabInstance) == 0x4a0);
static_assert(offsetof(UUIPrefabInstance, SourcePrefab) == 0x3dc);
static_assert(offsetof(UUIPrefabInstance, ArchetypeToInstanceMap) == 0x3e4);
static_assert(offsetof(UUIPrefabInstance, PI_CompleteObjects) == 0x438);
static_assert(offsetof(UUIPrefabInstance, PI_ObjectMap) == 0x45c);

namespace
{
FString GetPrefabDebugObjectName(const UObject* Object)
{
	return Object ? Object->GetFullName() : FString(TEXT("None"));
}

void LogPrefabInstance(const UUIPrefabInstance& Prefab, FOutputDevice& Ar)
{
	Ar.Logf(TEXT("Property values for %s"), *Prefab.GetFullName());
	Ar.Logf(TEXT("\tArchetypeToInstanceMap (%i elements)"), Prefab.ArchetypeToInstanceMap.Num());
	for (TMap<UObject*, UObject*>::TConstIterator It(Prefab.ArchetypeToInstanceMap); It; ++It)
	{
		Ar.Logf(TEXT("\t\tArc {%s}\t Inst {%s}"), *GetPrefabDebugObjectName(It.Key()), *GetPrefabDebugObjectName(It.Value()));
	}

	Ar.Logf(TEXT("\tPI_CompleteObjects (%i elements)"), Prefab.PI_CompleteObjects.Num());
	for (INT Index = 0; Index < Prefab.PI_CompleteObjects.Num(); ++Index)
	{
		Ar.Logf(TEXT("\t\t%i) %s"), Index, *GetPrefabDebugObjectName(Prefab.PI_CompleteObjects(Index)));
	}
}
}

UBOOL UUIInteraction::Exec(const TCHAR* Cmd, FOutputDevice& Ar)
{
	if (ParseCommand(&Cmd, TEXT("DEBUGUIPREFAB")))
	{
		FString Name;
		if (ParseToken(Cmd, Name, TRUE))
		{
			if (const UUIPrefabInstance* Prefab = FindObject<UUIPrefabInstance>(ANY_PACKAGE, *Name))
			{
				LogPrefabInstance(*Prefab, Ar);
				return TRUE;
			}
		}

		Ar.Logf(TEXT("No UIPrefabInstances found using the name '%s'"), *Name);
		return TRUE;
	}
	return ScriptConsoleExec(Cmd, Ar, this) || SceneClient->Exec(Cmd, Ar);
}

void UUIInteraction::ReleaseCanvasScene()
{
	if (FCanvasScene* OwnedScene = GetUIPrimitiveScene())
	{
		OwnedScene->ClearComponents();
		OwnedScene->Release();
		CanvasScene = NULL;
	}
}

void UUIInteraction::TearDownUI()
{
	if (DataStoreManager)
	{
		DataStoreManager->RemoveFromRoot();
	}
	DataStoreManager = NULL;

	if (GCallbackEvent && SceneClient)
	{
		GCallbackEvent->Unregister(CALLBACK_ViewportResized, SceneClient);
	}
	SceneClient = NULL;

	ReleaseCanvasScene();
	RemoveFromRoot();
}

void UUIInteraction::FinishDestroy()
{
	ReleaseCanvasScene();
	Super::FinishDestroy();
}

void UUIInteraction::InitializeAxisInputEmulations()
{
	const UUIInputConfiguration* Defaults = UUIInputConfiguration::StaticClass()->GetDefaultObject<UUIInputConfiguration>();
	AxisEmulationDefinitions.Empty();
	for (INT Index = 0; Index < Defaults->AxisEmulationDefinitions.Num(); ++Index)
	{
		const FUIAxisEmulationDefinition& Definition = Defaults->AxisEmulationDefinitions(Index);
		AxisEmulationDefinitions.Set(Definition.AxisInputKey, Definition);
	}
}

void UUIInteraction::InitializeGlobalDataStore()
{
	if (!DataStoreManager)
	{
		DataStoreManager = CreateGlobalDataStoreClient(this);
		DataStoreManager->InitializeDataStores();
	}
}

const FUIInputAliasClassMap* UUIInteraction::FindInputAliasMap(UClass* WidgetClass) const
{
	FUIInputAliasClassMap* const* Found = WidgetInputAliasLookupTable.Find(WidgetClass);
	return Found ? *Found : NULL;
}

static_assert(sizeof(UUISceneClient) == 0x100);
static_assert(offsetof(UUISceneClient, RenderViewport) == 0x44);
static_assert(offsetof(UUISceneClient, ActiveSkin) == 0x48);
static_assert(offsetof(UUISceneClient, MousePosition) == 0x4c);
static_assert(offsetof(UUISceneClient, DataStoreManager) == 0x58);
static_assert(offsetof(UUISceneClient, CanvasToScreen) == 0x70);
static_assert(offsetof(UUISceneClient, UIScenePostProcess) == 0xf0);
static_assert(sizeof(UGameUISceneClient) == 0x190);
static_assert(offsetof(UGameUISceneClient, ActiveScenes) == 0xf8);
static_assert(offsetof(UGameUISceneClient, CurrentMouseCursor) == 0x104);
static_assert(offsetof(UGameUISceneClient, OverlaySceneAlphaModulation) == 0x168);
static_assert(offsetof(UGameUISceneClient, LatestDeltaTime) == 0x10c);
static_assert(offsetof(UGameUISceneClient, InitialPressedKeys) == 0x12c);
static_assert(offsetof(UGameUISceneClient, AnimSequencePool) == 0x170);
static_assert(offsetof(UGameUISceneClient, AnimSubscribers) == 0x17c);

static_assert(offsetof(UUIScene, SceneTag) == 0x160);
static_assert(offsetof(UUIScene, PlayerOwner) == 0x170);
static_assert(offsetof(UUIScene, __GetSceneInputMode__Delegate) == 0x20c);
static_assert(offsetof(UUIScreenObject, Opacity) == 0xb0);
static_assert(NAME_Transient == 107);
static_assert(offsetof(UUIScene, CurrentViewportSize) == 0x1f0);
static_assert(offsetof(UUISceneClient, InvCanvasToScreen) == 0xb0);

void UUISceneClient::InitializeClient(UUISkin* InitialSkin)
{
	if (!OpacityParameter)
	{
		OpacityParameter = ConstructObject<UMaterialInstanceConstant>(
			UMaterialInstanceConstant::StaticClass(), GetTransientPackage());
		OpacityParameter->ScalarParameterValues.Empty(1);
		const INT Index = OpacityParameter->ScalarParameterValues.AddZeroed();
		FScalarParameterValue& Parameter = OpacityParameter->ScalarParameterValues(Index);
		Parameter.ParameterName = OpacityParameterName;
		Parameter.ParameterValue = 1.f;
	}

	if (!UIScenePostProcess)
	{
		UIScenePostProcess = GEngine->DefaultUIScenePostProcess;
	}
	UUISceneClient::ChangeActiveSkin(InitialSkin);
}

UBOOL UUISceneClient::ChangeActiveSkin(UUISkin* NewActiveSkin)
{
	if (NewActiveSkin && !GIsRequestingExit)
	{
		ActiveSkin = NewActiveSkin;
		NotifyActiveSkinChanged();
	}
	return FALSE;
}

void UUISceneClient::execChangeActiveSkin(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUISkin, NewActiveSkin);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = ChangeActiveSkin(NewActiveSkin);
}

UBOOL UGameUISceneClient::ShouldEnableAxisEmulation() const
{
	return TRUE;
}

void UGameUISceneClient::UpdateInputProcessingStatus()
{
	UBOOL bAxisInput[UCONST_MAX_SUPPORTED_GAMEPADS] = {};
	UBOOL bProcessSceneInput = FALSE;
	UBOOL bFlushPlayerInput = ActiveScenes.Num() > 0;
	const UBOOL bEnableAxis = ShouldEnableAxisEmulation();
	for (INT SceneIndex = 0; SceneIndex < ActiveScenes.Num(); ++SceneIndex)
	{
		UUIScene* Scene = ActiveScenes(SceneIndex);
		if (Scene->GetSceneInputMode() != INPUTMODE_None)
		{
			bProcessSceneInput = TRUE;
			for (INT PlayerIndex = 0; PlayerIndex < ARRAY_COUNT(bAxisInput); ++PlayerIndex)
			{
				if (!bAxisInput[PlayerIndex] && Scene->AcceptsPlayerInput(PlayerIndex))
				{
					bAxisInput[PlayerIndex] = bEnableAxis;
				}
			}
		}
		bFlushPlayerInput = bFlushPlayerInput && Scene->bFlushPlayerInput;
	}

	UUIInteraction* Controller = GetOuterUUIInteraction();
	for (INT PlayerIndex = 0; PlayerIndex < ARRAY_COUNT(bAxisInput); ++PlayerIndex)
	{
		Controller->AxisInputEmulation[PlayerIndex].EnableAxisEmulation(bAxisInput[PlayerIndex]);
	}
	const UBOOL bWasProcessing = Controller->bProcessInput;
	Controller->bProcessInput = bProcessSceneInput;
	if (bFlushPlayerInput && bProcessSceneInput && !bWasProcessing)
	{
		FlushPlayerInput();
	}
}

void UGameUISceneClient::FlushPlayerInput()
{
	for (INT Index = 0; Index < GEngine->GamePlayers.Num(); ++Index)
	{
		ULocalPlayer* Player = GEngine->GamePlayers(Index);
		if (Player && Player->Actor && Player->Actor->PlayerInput)
		{
			TArray<FName>* Keys = InitialPressedKeys.Find(Player->ControllerId);
			if (!Keys)
			{
				Keys = &InitialPressedKeys.Set(Player->ControllerId, TArray<FName>());
			}
			UPlayerInput* PlayerInput = Player->Actor->PlayerInput;
			for (INT KeyIndex = 0; KeyIndex < PlayerInput->PressedKeys.Num(); ++KeyIndex)
			{
				Keys->AddUniqueItem(PlayerInput->PressedKeys(KeyIndex));
			}
			PlayerInput->ResetInput();
		}
	}
}

void UGameUISceneClient::UpdatePausedState()
{
	UBOOL bDesiredPauseState = IsUIActive(SCENEFILTER_PausersOnly) != FALSE;
	ProcessEvent(FindFunctionChecked(ENGINE_ConditionalPause), &bDesiredPauseState);
}

void UUIInteraction::Tick(FLOAT DeltaTime)
{
	extern UBOOL GTickAndRenderUI;
	if (!GTickAndRenderUI)
	{
		return;
	}

	Super::Tick(DeltaTime);
	SceneClient->Tick(DeltaTime);
	if (HasUIPrimitives())
	{
		if (FCanvasScene* PrimitiveScene = GetUIPrimitiveScene())
		{
			if (!bIsUIPrimitiveSceneInitialized)
			{
				bIsUIPrimitiveSceneInitialized = TRUE;
				PrimitiveScene->ClearComponents();
				SceneClient->InitializePrimitivesForScenes(PrimitiveScene);
			}
			SceneClient->PreRenderPrimitivesForScenes(PrimitiveScene);
		}
	}
}

void UGameUISceneClient::Tick(FLOAT DeltaTime)
{
	LatestDeltaTime = DeltaTime;
	if (bUpdateInputProcessingStatus)
	{
		bUpdateInputProcessingStatus = FALSE;
		UpdateInputProcessingStatus();
	}
	if (bUpdateCursorRenderStatus)
	{
		bUpdateCursorRenderStatus = FALSE;
		UpdateCursorRenderStatus();
	}
	if (bUpdatePausedStatus)
	{
		bUpdatePausedStatus = FALSE;
		UpdatePausedState();
	}
	UpdateMousePosition();

	for (INT Index = 0; Index < ActiveScenes.Num(); ++Index)
	{
		ActiveScenes(Index)->TickActiveToolTip(DeltaTime);
	}
	if (bRenderCursor)
	{
		UpdateActiveControlFromMouse();
	}
	for (INT Index = 0; Index < ActiveScenes.Num(); ++Index)
	{
		ActiveScenes(Index)->TickSequence(DeltaTime);
	}
	for (INT Index = 0; Index < ActiveScenes.Num(); ++Index)
	{
		ActiveScenes(Index)->TickScene(DeltaTime);
	}
	for (INT Index = 0; Index < AnimSubscribers.Num(); ++Index)
	{
		AnimSubscribers(Index)->TickAnimations(DeltaTime);
	}
}

void UGameUISceneClient::InitializeClient(UUISkin* InitialSkin)
{
	Super::InitializeClient(InitialSkin);
	GCallbackEvent->Register(CALLBACK_ViewportResized, this);
}

void UGameUISceneClient::NotifyActiveSkinChanged()
{
	if (UUIDataStore* OldSkin = DataStoreManager->FindDataStore(FName(TEXT("Styles")), NULL))
	{
		DataStoreManager->UnregisterDataStore(OldSkin);
	}
	if (DataStoreManager->RegisterDataStore(ActiveSkin, NULL))
	{
		ActiveSkin->Initialize();
		for (INT Index = 0; Index < ActiveScenes.Num(); ++Index)
		{
			UUIScene* Scene = ActiveScenes(Index);
			if (Scene && Scene->IsInitialized())
			{
				Scene->NotifyActiveSkinChanged();
			}
		}
	}
}

UBOOL UUISceneClient::ChangeMouseCursor(FName)
{
	return FALSE;
}

void UUISceneClient::SetMousePosition(INT, INT)
{
}

void UUISceneClient::execChangeMouseCursor(FFrame& Stack, RESULT_DECL)
{
	P_GET_NAME(CursorName);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = ChangeMouseCursor(CursorName);
}

void UUISceneClient::execSetMousePosition(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(NewMouseX);
	P_GET_INT(NewMouseY);
	P_FINISH;
	SetMousePosition(NewMouseX, NewMouseY);
}

UBOOL UGameUISceneClient::ChangeMouseCursor(FName CursorName)
{
	if (ActiveSkin && CursorName != NAME_None)
	{
		if (UUITexture* Cursor = ActiveSkin->GetCursorResource(CursorName))
		{
			CurrentMouseCursor = Cursor;
			return TRUE;
		}
	}
	return FALSE;
}

void UGameUISceneClient::SetMousePosition(INT NewMouseX, INT NewMouseY)
{
	if (RenderViewport)
	{
		RenderViewport->SetMouse(NewMouseX, NewMouseY);
	}
	UpdateMousePosition();
}

void UGameUISceneClient::UpdateMousePosition()
{
	if (RenderViewport)
	{
		RenderViewport->GetMousePos(MousePosition);
		if (ActiveControl && ActiveControl->bEnableActiveCursorUpdates)
		{
			const FVector2D PixelPosition(static_cast<FLOAT>(MousePosition.X), static_cast<FLOAT>(MousePosition.Y));
			if (ActiveControl->ContainsPoint(PixelPosition))
			{
				ActiveControl->MouseMoved(PixelPosition);
			}
		}
	}
}

void UGameUISceneClient::UpdateCursorRenderStatus()
{
	if (GEngine && GEngine->GameViewport)
	{
		for (INT Index = 0; Index < GEngine->GamePlayers.Num(); ++Index)
		{
			const ULocalPlayer* Player = GEngine->GamePlayers(Index);
			if (Player && GEngine->GameViewport->IsMouseAvailable(Player->ControllerId))
			{
				const UUIScene* TopScene = ActiveScenes.Num() ? ActiveScenes.Last() : NULL;
				bRenderCursor = TopScene && TopScene->bDisplayCursor && !TopScene->bHidden;
				if (bRenderCursor && !CurrentMouseCursor)
				{
					ChangeMouseCursor(FName(TEXT("Arrow")));
				}
				return;
			}
		}
	}
	bRenderCursor = FALSE;
}

void UGameUISceneClient::RequestCursorRenderUpdate()
{
	bUpdateCursorRenderStatus = TRUE;
}

void UGameUISceneClient::RequestPausedUpdate()
{
	bUpdatePausedStatus = TRUE;
}

void UGameUISceneClient::execRequestCursorRenderUpdate(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	RequestCursorRenderUpdate();
}

void UGameUISceneClient::execRequestPausedUpdate(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	RequestPausedUpdate();
}

void UUISceneClient::SetRenderViewport(FViewport* SceneViewport)
{
	RenderViewport = SceneViewport;
	Send(CALLBACK_ViewportResized, SceneViewport, 0);
}

UBOOL UUISceneClient::GetViewportRenderOffset(const UUIScene*, FVector2D& OutOffset) const
{
	// Rendering offset is separate from the scene's split-screen viewport origin.
	OutOffset = FVector2D(0.f, 0.f);
	return FALSE;
}

UBOOL UUISceneClient::GetViewportOffset(const UUIScene*, FVector2D&) const
{
	return FALSE;
}

UBOOL UGameUISceneClient::GetViewportOffset(const UUIScene* Scene, FVector2D& OutOffset) const
{
	OutOffset = FVector2D(0.0f, 0.0f);
	FVector2D Size;
	if (Scene && Scene->PlayerOwner && Scene->SceneRenderMode == UUIScene::SPLITRENDER_PlayerOwner
		&& Super::GetViewportSize(Scene, Size))
	{
		OutOffset.X = Scene->PlayerOwner->Origin.X * Size.X;
		OutOffset.Y = Scene->PlayerOwner->Origin.Y * Size.Y;
	}
	return TRUE;
}

UBOOL UUISceneClient::GetViewportSize(const UUIScene*, FVector2D& OutSize) const
{
	if (!RenderViewport)
	{
		return FALSE;
	}
	OutSize = FVector2D(static_cast<FLOAT>(RenderViewport->GetSizeX()),
		static_cast<FLOAT>(RenderViewport->GetSizeY()));
	return TRUE;
}

UBOOL UGameUISceneClient::GetViewportSize(const UUIScene* Scene, FVector2D& OutSize) const
{
	const UBOOL bHasSize = Super::GetViewportSize(Scene, OutSize);
	if (bHasSize && Scene && Scene->PlayerOwner && Scene->SceneRenderMode == UUIScene::SPLITRENDER_PlayerOwner)
	{
		OutSize.X *= Scene->PlayerOwner->Size.X;
		OutSize.Y *= Scene->PlayerOwner->Size.Y;
	}
	return bHasSize;
}

FMatrix UUISceneClient::GetCanvasToScreen(UUIObject* Widget) const
{
	return Widget ? Widget->GetRenderTransform() * CanvasToScreen : CanvasToScreen;
}

FMatrix UUISceneClient::GetInverseCanvasToScreen(UUIObject* Widget) const
{
	return Widget ? GetCanvasToScreen(Widget).Inverse() : InvCanvasToScreen;
}

void UUISceneClient::execGetCanvasToScreen(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT_OPTX(UUIObject, Widget, NULL);
	P_FINISH;
	*static_cast<FMatrix*>(Result) = GetCanvasToScreen(Widget);
}

void UUISceneClient::execGetInverseCanvasToScreen(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT_OPTX(UUIObject, Widget, NULL);
	P_FINISH;
	*static_cast<FMatrix*>(Result) = GetInverseCanvasToScreen(Widget);
}

void UUISceneClient::execUpdateCanvasToScreen(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	UpdateCanvasToScreen();
}

void UGameUISceneClient::UpdateCanvasToScreen()
{
	FVector2D Size;
	if (!GetViewportSize(NULL, Size))
	{
		Size = FVector2D(1024.0f, 768.0f);
	}
	CanvasToScreen = FCanvas::CalcBaseTransform3D(appTrunc(Size.X), appTrunc(Size.Y), 90.0f, GNearClippingPlane);
	InvCanvasToScreen = CanvasToScreen.Inverse();
}

void UGameUISceneClient::Send(ECallbackEventType InType, FViewport* InViewport, UINT)
{
	if (InType != CALLBACK_ViewportResized || InViewport != RenderViewport || !RenderViewport)
	{
		return;
	}
	UpdateCanvasToScreen();
	const FVector2D NewSize(static_cast<FLOAT>(InViewport->GetSizeX()),
		static_cast<FLOAT>(InViewport->GetSizeY()));
	for (INT Index = 0; Index < ActiveScenes.Num(); ++Index)
	{
		UUIScene* Scene = ActiveScenes(Index);
		const FVector2D OldSize = Scene->CurrentViewportSize;
		Scene->CurrentViewportSize = NewSize;
		Scene->NotifyResolutionChanged(OldSize, NewSize);
		Scene->NotifyResolutionChangedDelegate(OldSize, NewSize);
	}
}

void UGameUISceneClient::SetRenderViewport(FViewport* SceneViewport)
{
	const UBOOL bChanged = RenderViewport != SceneViewport;
	Super::SetRenderViewport(SceneViewport);
	if (bChanged)
	{
		for (INT Index = 0; Index < ActiveScenes.Num(); ++Index)
		{
			UUIScene* Scene = ActiveScenes(Index);
			Scene->RequestSceneUpdate(FALSE, TRUE, FALSE, FALSE);
			Scene->RequestFormattingUpdate();
		}
	}
}

UUIScene* UGameUISceneClient::FindSceneByTag(FName SceneTag, ULocalPlayer* PlayerOwner) const
{
	for (INT SceneIndex = 0; SceneIndex < ActiveScenes.Num(); ++SceneIndex)
	{
		UUIScene* Scene = ActiveScenes(SceneIndex);
		if (Scene->SceneTag == SceneTag && (!PlayerOwner || Scene->PlayerOwner == PlayerOwner))
		{
			return Scene;
		}
	}
	return NULL;
}

UBOOL UGameUISceneClient::IsUIActive(DWORD Flags) const
{
	if (Flags & SCENEFILTER_Any)
	{
		return ActiveScenes.Num() > 0;
	}

	const FLOAT MinVisibleOpacity = 1.0f / 255.0f;
	for (INT SceneIndex = 0; SceneIndex < ActiveScenes.Num(); ++SceneIndex)
	{
		UUIScene* Scene = ActiveScenes(SceneIndex);
		if (!Scene)
		{
			continue;
		}
		if ((Flags & SCENEFILTER_IncludeTransient) && Scene == FindSceneByTag(NAME_Transient))
		{
			return TRUE;
		}
		if (Flags & SCENEFILTER_InputProcessorOnly)
		{
			BYTE InputMode = 0;
			Scene->ProcessDelegate(ENGINE_GetSceneInputMode, &Scene->__GetSceneInputMode__Delegate, &InputMode);
			if (InputMode != 0)
			{
				return TRUE;
			}
		}
		if (((Flags & SCENEFILTER_PausersOnly) && Scene->bPauseGameWhileActive)
			|| ((Flags & SCENEFILTER_PrimitiveUsersOnly) && Scene->bUsesPrimitives)
			|| ((Flags & SCENEFILTER_UsesPostProcessing) && Scene->bEnableScenePostProcessing
				&& !Scene->bHidden && Scene->Opacity > MinVisibleOpacity))
		{
			return TRUE;
		}
	}
	return FALSE;
}

namespace
{
constexpr FLOAT InitialInputRepeatDelayScale = 1.5f;
constexpr FLOAT SubsequentInputRepeatDelayScale = 0.5f;
}

void UGameUISceneClient::ResetDoubleClickTracking(UBOOL bClearValues)
{
	DoubleClickStartTime = bClearValues ? -1.0 : appSeconds();
	DoubleClickStartPosition = bClearValues ? FIntPoint(INDEX_NONE, INDEX_NONE) : MousePosition;
}

UBOOL UGameUISceneClient::ShouldSimulateDoubleClick() const
{
	const UUIInteraction* Controller = GetOuterUUIInteraction();
	return appSeconds() - DoubleClickStartTime < Controller->DoubleClickTriggerSeconds
		&& Abs(MousePosition.X - DoubleClickStartPosition.X) <= Controller->DoubleClickPixelTolerance
		&& Abs(MousePosition.Y - DoubleClickStartPosition.Y) <= Controller->DoubleClickPixelTolerance;
}

UBOOL UUIInteraction::InputKey(INT ControllerId, FName Key, EInputEvent Event,
	FLOAT AmountDepressed, UBOOL bGamepad)
{
	const UBOOL bMouseButton = SupportedDoubleClickKeys.ContainsItem(Key);
	UBOOL bHandled = FALSE;
	if (bProcessInput && SceneClient)
	{
		if (bMouseButton)
		{
			const DOUBLE Now = appSeconds();
			if (Event == IE_Pressed)
			{
				if (SceneClient->ShouldSimulateDoubleClick())
				{
					Event = IE_DoubleClick;
				}
				MouseButtonRepeatInfo.CurrentRepeatKey = Key;
				MouseButtonRepeatInfo.NextRepeatTime = Now + MouseButtonRepeatDelay * InitialInputRepeatDelayScale;
			}
			else if (Event == IE_Repeat)
			{
				if (MouseButtonRepeatInfo.CurrentRepeatKey != Key)
				{
					Event = IE_Pressed;
					MouseButtonRepeatInfo.CurrentRepeatKey = Key;
					MouseButtonRepeatInfo.NextRepeatTime = Now + MouseButtonRepeatDelay * InitialInputRepeatDelayScale;
				}
				else if (Now < MouseButtonRepeatInfo.NextRepeatTime)
				{
					bHandled = TRUE;
				}
				else
				{
					MouseButtonRepeatInfo.NextRepeatTime = Now + MouseButtonRepeatDelay * SubsequentInputRepeatDelayScale;
				}
			}
		}

		bHandled = bHandled || SceneClient->InputKey(ControllerId, Key, Event, AmountDepressed, bGamepad);
		if (bMouseButton && (Event == IE_Pressed || Event == IE_DoubleClick))
		{
			SceneClient->ResetDoubleClickTracking(Event == IE_DoubleClick);
		}
	}
	return bHandled || (bMouseButton && Event == IE_Repeat);
}

UBOOL UUIInteraction::InputAxis(INT ControllerId, FName Key, FLOAT Delta, FLOAT DeltaTime, UBOOL bGamepad)
{
	if (!bProcessInput || !SceneClient)
	{
		return FALSE;
	}

	UBOOL bHandled = FALSE;
	const FUIAxisEmulationDefinition* Definition = AxisEmulationDefinitions.Find(Key);
	if (Definition && Definition->bEmulateButtonPress)
	{
		const INT PlayerIndex = GetPlayerIndex(ControllerId);
		if (PlayerIndex >= 0 && PlayerIndex < ARRAY_COUNT(AxisInputEmulation) && AxisInputEmulation[PlayerIndex].bEnabled)
		{
			FUIAxisEmulationData& Emulation = AxisInputEmulation[PlayerIndex];
			EInputEvent Event = IE_MAX;
			if (Abs(Delta) >= UIJoystickDeadZone)
			{
				Event = Emulation.CurrentRepeatKey == Key ? IE_Repeat : IE_Pressed;
				Emulation.CurrentRepeatKey = Key;
			}
			else if (Emulation.CurrentRepeatKey == Key)
			{
				Event = IE_Released;
				Emulation.CurrentRepeatKey = NAME_None;
			}
			else
			{
				bHandled = bCaptureUnprocessedInput;
			}

			const DOUBLE Now = appSeconds();
			if (Event == IE_Repeat)
			{
				if (Now < Emulation.NextRepeatTime)
				{
					return TRUE;
				}
				Emulation.NextRepeatTime = Now + AxisRepeatDelay * SubsequentInputRepeatDelayScale;
			}
			else if (Event == IE_Pressed)
			{
				Emulation.NextRepeatTime = Now + AxisRepeatDelay * InitialInputRepeatDelayScale;
			}

			if (Event != IE_MAX)
			{
				const FName EmulatedKey = Definition->InputKeyToEmulate[Delta > 0.0f ? 0 : 1];
				bHandled = SceneClient->InputKey(ControllerId, EmulatedKey, Event, static_cast<FLOAT>(bGamepad), FALSE);
			}
		}
	}
	return bHandled || SceneClient->InputAxis(ControllerId, Key, Delta, DeltaTime, bGamepad);
}

void UUIInteraction::Render(FCanvas* Canvas)
{
	if (!SceneClient->bInputIntercepted || SceneClient->bIgnoreInputIntercepted)
	{
		SceneClient->Render(Canvas);
	}
}

UBOOL UUIInteraction::HasUIPrimitives() const
{
	return SceneClient->IsUIActive(UUISceneClient::SCENEFILTER_PrimitiveUsersOnly);
}

FCanvasScene* UUIInteraction::GetUIPrimitiveScene() const
{
	return static_cast<FCanvasScene*>(CanvasScene);
}

static_assert(sizeof(UUIInputConfiguration) == 0x54);
static_assert(offsetof(UUIInputConfiguration, WidgetInputAliases) == 0x3c);
static_assert(offsetof(UUIInputConfiguration, AxisEmulationDefinitions) == 0x48);

IMPLEMENT_CLASS(UUIInputConfiguration);

void UUIInputConfiguration::LoadInputAliasClasses()
{
	for (INT WidgetIndex = 0; WidgetIndex < WidgetInputAliases.Num(); ++WidgetIndex)
	{
		FUIInputAliasClassMap& Widget = WidgetInputAliases(WidgetIndex);
		if (!Widget.WidgetClass && Widget.WidgetClassName.Len() != 0)
		{
			Widget.WidgetClass = LoadClass<UUIScreenObject>(NULL, *Widget.WidgetClassName, NULL, 0, NULL);
		}
		Widget.WidgetStates.Shrink();
		for (INT StateIndex = 0; StateIndex < Widget.WidgetStates.Num(); ++StateIndex)
		{
			FUIInputAliasStateMap& State = Widget.WidgetStates(StateIndex);
			if (!State.State && State.StateClassName.Len() != 0)
			{
				State.State = LoadClass<UUIState>(NULL, *State.StateClassName, NULL, 0, NULL);
			}
		}
	}

	for (TObjectIterator<UClass> It; It; ++It)
	{
		UClass* WidgetClass = *It;
		if (!WidgetClass->IsChildOf(UUIScreenObject::StaticClass()) || WidgetClass->HasAnyClassFlags(CLASS_Abstract))
		{
			continue;
		}

		INT Index = 0;
		while (Index < WidgetInputAliases.Num() && WidgetInputAliases(Index).WidgetClass != WidgetClass)
		{
			++Index;
		}
		if (Index == WidgetInputAliases.Num())
		{
			FUIInputAliasClassMap* Entry = new(WidgetInputAliases) FUIInputAliasClassMap();
			Entry->WidgetClass = WidgetClass;
			Entry->WidgetClassName = WidgetClass->GetPathName();
		}
	}
}

void UUIInputConfiguration::execLoadInputAliasClasses(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	LoadInputAliasClasses();
}

UUIInputConfiguration* UUIInteraction::GetInputConfiguration()
{
	if (!UIInputConfig)
	{
		UIInputConfig = static_cast<UUIInputConfiguration*>(StaticConstructObject(
			UUIInputConfiguration::StaticClass(), GetTransientPackage(), NAME_None, RF_RootSet));
		UIInputConfig->LoadInputAliasClasses();
	}
	return UIInputConfig;
}

UBOOL UUIInteraction::IsMenuLevel(FString MapName)
{
	if (MapName.Len() == 0)
	{
		const UGameEngine* GameEngine = Cast<UGameEngine>(GEngine);
		MapName = GameEngine ? GameEngine->LastURL.Map : FURL::DefaultLocalMap;
	}
	return appStricmp(*FFilename(MapName).GetBaseFilename(), *FFilename(FURL::DefaultLocalMap).GetBaseFilename()) == 0;
}

void UUIInteraction::execIsMenuLevel(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR_OPTX(MapName, TEXT(""));
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsMenuLevel(MapName);
}

UBOOL UUIInteraction::PlayUISound(FName SoundCueName, INT PlayerIndex)
{
	if (!SceneClient || !SceneClient->ActiveSkin)
	{
		return FALSE;
	}

	USoundCue* SoundCue = NULL;
	if (!SceneClient->ActiveSkin->GetUISoundCue(SoundCueName, SoundCue))
	{
		return FALSE;
	}
	if (SoundCue)
	{
		const INT ListenerIndex = GEngine->GamePlayers.IsValidIndex(PlayerIndex) ? PlayerIndex : 0;
		if (GEngine->GamePlayers.IsValidIndex(ListenerIndex))
		{
			APlayerController* Listener = GEngine->GamePlayers(ListenerIndex)->Actor;
			if (Listener)
			{
				Listener->PlaySound(SoundCue, TRUE, TRUE, TRUE, NULL, FALSE, TRUE);
			}
		}
	}
	return TRUE;
}

void UUIInteraction::execPlayUISound(FFrame& Stack, RESULT_DECL)
{
	P_GET_NAME(SoundCueName);
	P_GET_INT_OPTX(PlayerIndex, 0);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = PlayUISound(SoundCueName, PlayerIndex);
}

void UUIInteraction::InitializeUIInputAliasNames()
{
	WidgetInputAliasLookupTable.Empty();
	TArrayNoInit<FUIInputAliasClassMap>& WidgetAliases = GetInputConfiguration()->WidgetInputAliases;
	for (INT Index = 0; Index < WidgetAliases.Num(); ++Index)
	{
		FUIInputAliasClassMap& Widget = WidgetAliases(Index);
		WidgetInputAliasLookupTable.Set(Widget.WidgetClass, &Widget);
	}
	for (TMap<UClass*, FUIInputAliasClassMap*>::TIterator It(WidgetInputAliasLookupTable); It; ++It)
	{
		It.Value()->BuildStateLookups(WidgetInputAliasLookupTable);
	}
}

void FUIInputAliasClassMap::BuildStateLookups(const TMap<UClass*, FUIInputAliasClassMap*>& WidgetLookup)
{
	StateLookupTable.Empty();
	StateReverseLookupTable.Empty();

	TArray<UClass*> WidgetClasses;
	if (GIsGame)
	{
		for (UClass* Class = WidgetClass; Class && Class != UUIRoot::StaticClass(); Class = Class->GetSuperClass())
		{
			WidgetClasses.AddItem(Class);
		}
	}
	else
	{
		WidgetClasses.AddItem(WidgetClass);
	}

	for (INT ClassIndex = WidgetClasses.Num() - 1; ClassIndex >= 0; --ClassIndex)
	{
		FUIInputAliasClassMap* const* ConfiguredWidget = WidgetLookup.Find(WidgetClasses(ClassIndex));
		if (!ConfiguredWidget || !*ConfiguredWidget)
		{
			continue;
		}

		TArrayNoInit<FUIInputAliasStateMap>& States = (*ConfiguredWidget)->WidgetStates;
		for (INT StateIndex = 0; StateIndex < States.Num(); ++StateIndex)
		{
			FUIInputAliasStateMap& State = States(StateIndex);
			StateReverseLookupTable.FindOrAdd(State.State).AddItem(&State);

			TMultiMap<FName, FUIInputAliasValue>& Aliases = StateLookupTable.FindOrAdd(State.State).InputAliasLookupTable;
			for (INT AliasIndex = 0; AliasIndex < State.StateInputAliases.Num(); ++AliasIndex)
			{
				const FUIInputActionAlias& Alias = State.StateInputAliases(AliasIndex);
				for (INT KeyIndex = 0; KeyIndex < Alias.LinkedInputKeys.Num(); ++KeyIndex)
				{
					const FRawInputKeyEventData& Key = Alias.LinkedInputKeys(KeyIndex);
					TArray<FUIInputAliasValue> ExistingAliases;
					Aliases.MultiFind(Key.InputKeyName, ExistingAliases);
					for (INT ExistingIndex = 0; ExistingIndex < ExistingAliases.Num(); ++ExistingIndex)
					{
						const FUIInputAliasValue& Existing = ExistingAliases(ExistingIndex);
						if (Existing.ModifierFlagMask == Key.ModifierKeyFlags)
						{
							Aliases.RemovePair(Key.InputKeyName, Existing);
						}
					}
					Aliases.Add(Key.InputKeyName, FUIInputAliasValue{ Key.ModifierKeyFlags, Alias.InputAliasName });
				}
			}
		}
	}
}

namespace UE3::RetailEngine
{
const TArray<FName>& GetUISoundCueNames(const UUIInteraction& Controller)
{
	return Controller.UISoundCueNames;
}
}
#endif

UClass* UUIRoot::GetUIControllerClass()
{
	UClass* GameViewportClass = GEngine->GameViewportClientClass;
#if !UE3_RETAIL_TD
	check(GameViewportClass);
#endif
	UGameViewportClient* DefaultGameViewport = GameViewportClass->GetDefaultObject<UGameViewportClient>();
	if (!DefaultGameViewport)
	{
		DefaultGameViewport = UGameViewportClient::StaticClass()->GetDefaultObject<UGameViewportClient>();
	}
#if !UE3_RETAIL_TD
	check(DefaultGameViewport);
#endif
	return DefaultGameViewport->UIControllerClass;
}

UUIInteraction* UUIRoot::GetDefaultUIController()
{
	UClass* UIControllerClass = GetUIControllerClass();
#if !UE3_RETAIL_TD
	check(UIControllerClass);
#endif
	UUIInteraction* Controller = UIControllerClass->GetDefaultObject<UUIInteraction>();
	if (!Controller)
	{
		Controller = UUIInteraction::StaticClass()->GetDefaultObject<UUIInteraction>();
	}
#if !UE3_RETAIL_TD
	check(Controller);
#endif
	return Controller;
}

UUIInteraction* UUIRoot::GetCurrentUIController()
{
	return GEngine && GEngine->GameViewport ? GEngine->GameViewport->UIController : NULL;
}

#if UE3_RETAIL_TD
UBOOL UUIRoot::GetCursorPosition(INT& CursorX, INT& CursorY, const UUIScene* Scene)
{
	if (const UGameUISceneClient* Client = GetSceneClient())
	{
		CursorX = Client->MousePosition.X;
		CursorY = Client->MousePosition.Y;
		return TRUE;
	}
	if (Scene && Scene->SceneClient && Scene->SceneClient->RenderViewport)
	{
		FViewport* Viewport = Scene->SceneClient->RenderViewport;
		CursorX = Viewport->GetMouseX();
		CursorY = Viewport->GetMouseY();
		return TRUE;
	}
	return FALSE;
}

UBOOL UUIRoot::GetCursorPosition(FVector2D& Position, const UUIScene* Scene)
{
	INT CursorX, CursorY;
	if (!GetCursorPosition(CursorX, CursorY, Scene))
	{
		return FALSE;
	}
	Position = FVector2D(CursorX, CursorY);
	return TRUE;
}

void UUIRoot::execGetFaceOrientation(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE(Face);
	P_FINISH;
	*static_cast<BYTE*>(Result) = Face % 2 == 0 ? UIORIENT_Horizontal : UIORIENT_Vertical;
}

void UUIRoot::execGetCursorPosition(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_REF(CursorX);
	P_GET_INT_REF(CursorY);
	P_GET_OBJECT_OPTX(UUIScene, Scene, NULL);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = GetCursorPosition(CursorX, CursorY, Scene);
}

UBOOL UGameUISceneClient::GetCursorSize(FLOAT& CursorXL, FLOAT& CursorYL) const
{
	if (!bRenderCursor || !CurrentMouseCursor)
	{
		return FALSE;
	}
	CurrentMouseCursor->GetSurfaceSize(CursorXL, CursorYL);
	return TRUE;
}

void UUIRoot::execGetCursorSize(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT_REF(CursorXL);
	P_GET_FLOAT_REF(CursorYL);
	P_FINISH;
	const UGameUISceneClient* Client = GetSceneClient();
	*static_cast<UBOOL*>(Result) = Client && Client->GetCursorSize(CursorXL, CursorYL);
}

void UUIRoot::execGetPrimitiveTransform(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIObject, Widget);
	P_GET_UBOOL_OPTX(bIncludeAnchorPosition, FALSE);
	P_GET_UBOOL_OPTX(bIncludeRotation, TRUE);
	P_GET_UBOOL_OPTX(bIncludeScale, TRUE);
	P_FINISH;
	*static_cast<FMatrix*>(Result) = GetPrimitiveTransform(Widget, bIncludeAnchorPosition,
		bIncludeRotation, bIncludeScale);
}

void UUIRoot::execSetMouseCaptureOverride(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL(bCaptureMouse);
	P_FINISH;
	if (UUIInteraction* Controller = GetCurrentUIController())
	{
		Controller->GetOuterUGameViewportClient()->bUIMouseCaptureOverride = bCaptureMouse;
	}
}

UBOOL UUIRoot::ResolveDataStoreMarkup(const FString& Markup, UUIScene* OwnerScene, ULocalPlayer* OwnerPlayer,
	UUIDataProvider*& OutProvider, FString& OutField, INT& OutArrayIndex, UUIDataStore** OutStore)
{
	UDataStoreClient* StoreClient = UUIInteraction::GetDataStoreClient();
	if (!StoreClient || !Markup.Len())
	{
		return FALSE;
	}

	FUIStringParser Parser;
	Parser.ScanString(Markup);
	const TIndirectArray<FTextChunk>& Chunks = *Parser.GetTextChunks();
	FString StoreTag, Reference;
	if (Chunks.Num() != 1 || !Chunks(0).GetDataStoreMarkup(StoreTag, Reference))
	{
		return FALSE;
	}

	const FName Tag(*StoreTag);
	UUIDataStore* Store = OwnerScene ? OwnerScene->FindDataStore(Tag, OwnerPlayer)
		: StoreClient->FindDataStore(Tag, OwnerPlayer);
	if (!Store)
	{
		return FALSE;
	}

	OutArrayIndex = INDEX_NONE;
	const UBOOL bResolved = Store->ParseDataStoreReference(Reference, OutProvider, OutField, OutArrayIndex);
	if (OutStore)
	{
		*OutStore = Store;
	}
	return bResolved;
}

UBOOL UUIRoot::GetDataStoreFieldValue(const FString& Markup, FUIProviderFieldValue& OutValue,
	UUIScene* OwnerScene, ULocalPlayer* OwnerPlayer)
{
	UUIDataProvider* Provider = NULL;
	FString Field;
	INT ArrayIndex = INDEX_NONE;
	return ResolveDataStoreMarkup(Markup, OwnerScene, OwnerPlayer, Provider, Field, ArrayIndex)
		&& Provider->GetDataStoreValue(Field, OutValue);
}

UBOOL UUIRoot::SetDataStoreFieldValue(const FString& Markup, const FUIProviderFieldValue& Value,
	UUIScene* OwnerScene, ULocalPlayer* OwnerPlayer)
{
	UUIDataProvider* Provider = NULL;
	UUIDataStore* Store = NULL;
	FString Field;
	INT ArrayIndex = INDEX_NONE;
	if (!ResolveDataStoreMarkup(Markup, OwnerScene, OwnerPlayer, Provider, Field, ArrayIndex, &Store))
		return FALSE;

	FUIProviderFieldValue TaggedValue = Value;
	TaggedValue.PropertyTag = FName(*Field);
	const UBOOL bWritten = Provider->SetDataStoreValue(Field, TaggedValue);
	Store->OnCommit();
	return bWritten;
}

UBOOL UUIRoot::SetDataStoreStringValue(const FString& Markup, const FString& Text,
	UUIScene* OwnerScene, ULocalPlayer* OwnerPlayer)
{
	FUIProviderFieldValue Value;
	Value.StringValue = Text;
	Value.PropertyType = DATATYPE_Property;
	return SetDataStoreFieldValue(Markup, Value, OwnerScene, OwnerPlayer);
}

UBOOL UUIRoot::GetDataStoreStringValue(const FString& Markup, FString& OutText,
	UUIScene* OwnerScene, ULocalPlayer* OwnerPlayer)
{
	FUIProviderFieldValue Value;
	if (!GetDataStoreFieldValue(Markup, Value, OwnerScene, OwnerPlayer))
		return FALSE;
	OutText = Value.StringValue;
	return TRUE;
}

void UUIRoot::execGetDataStoreFieldValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(Markup);
	P_GET_STRUCT_REF(FUIProviderFieldValue, Value);
	P_GET_OBJECT_OPTX(UUIScene, OwnerScene, NULL);
	P_GET_OBJECT_OPTX(ULocalPlayer, OwnerPlayer, NULL);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = GetDataStoreFieldValue(Markup, Value, OwnerScene, OwnerPlayer);
}

void UUIRoot::execSetDataStoreFieldValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(Markup);
	P_GET_STRUCT_REF(FUIProviderFieldValue, Value);
	P_GET_OBJECT_OPTX(UUIScene, OwnerScene, NULL);
	P_GET_OBJECT_OPTX(ULocalPlayer, OwnerPlayer, NULL);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetDataStoreFieldValue(Markup, Value, OwnerScene, OwnerPlayer);
}

UGameUISceneClient* UUIInteraction::GetDefaultSceneClient() const
{
	check(SceneClientClass);
	return SceneClientClass->GetDefaultObject<UGameUISceneClient>();
}
#endif

UGameUISceneClient* UUIRoot::GetSceneClient()
{
	UUIInteraction* Controller = GetCurrentUIController();
	return Controller ? Controller->SceneClient : NULL;
}

#if UE3_RETAIL_TD
UBOOL UUIInteraction::InputChar(INT ControllerId, TCHAR Character)
{
	return bProcessInput && SceneClient ? SceneClient->InputChar(ControllerId, Character) : FALSE;
}
#endif

void UUIRoot::execGetSceneClient(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*(UGameUISceneClient**)Result = GetSceneClient();
}

#if UE3_RETAIL_TD
namespace UE3::RetailUnrealEd
{
UDataStoreClient* GetBrowserDataStoreClient();
}
#endif

UDataStoreClient* UUIInteraction::GetDataStoreClient()
{
	const UUIInteraction* Controller = UUIRoot::GetCurrentUIController();
	if (!Controller)
	{
		Controller = UUIInteraction::StaticClass()->GetDefaultObject<UUIInteraction>();
	}
	UDataStoreClient* Client = Controller ? Controller->DataStoreManager : NULL;
#if UE3_RETAIL_TD
	if (!Client && GIsEditor && !GIsGame)
	{
		return UE3::RetailUnrealEd::GetBrowserDataStoreClient();
	}
#endif
	return Client;
}

void UUIRoot::execGetCurrentUIController(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*(UUIInteraction**)Result = GetCurrentUIController();
}

/**
 * Returns the number of players currently active.
 */
INT UUIInteraction::GetPlayerCount()
{
	return GEngine->GamePlayers.Num();
}

/**
 * Retrieves the index (into the Engine.GamePlayers array) for the player which has the ControllerId specified
 *
 * @param	GamepadIndex	the gamepad index of the player to search for
 */
INT UUIInteraction::GetPlayerIndex( INT GamepadIndex )
{
	INT Result = INDEX_NONE;

	for ( INT PlayerIndex = 0; PlayerIndex < GEngine->GamePlayers.Num(); PlayerIndex++ )
	{
		ULocalPlayer* Player = GEngine->GamePlayers(PlayerIndex);
		if ( Player != NULL && Player->ControllerId == GamepadIndex )
		{
			Result = PlayerIndex;
			break;
		}
	}

	return Result;
}

/**
 * Returns the index [into the Engine.GamePlayers array] for the player specified.
 *
 * @param	Player	the player to search for
 *
 * @return	the index of the player specified, or INDEX_NONE if the player is not in the game's list of active players.
 */
INT UUIInteraction::GetPlayerIndex( ULocalPlayer* Player )
{
	INT Result = INDEX_NONE;

	if ( Player != NULL && GEngine != NULL )
	{
		Result = GEngine->GamePlayers.FindItemIndex(Player);
	}

	return Result;
}

/**
 * Retrieves the ControllerId for the player specified.
 *
 * @param	PlayerIndex		the index [into the Engine.GamePlayers array] for the player to retrieve the ControllerId for
 *
 * @return	the ControllerId for the player at the specified index in the GamePlayers array, or INDEX_NONE if the index is invalid
 */
INT UUIInteraction::GetPlayerControllerId( INT PlayerIndex )
{
	INT Result = INDEX_NONE;

	if ( GEngine != NULL && GEngine->GamePlayers.IsValidIndex(PlayerIndex) )
	{
		Result = GEngine->GamePlayers(PlayerIndex)->ControllerId;
	}

	return Result;
}

UInteraction::UInteraction()
{
#if defined(UE3_RETAIL_TD)
	if (!HasAnyFlags(RF_ClassDefaultObject))
#endif
	{
		InitExecution();
	}
}

void UInteraction::Init()
{
#if defined(UE3_RETAIL_TD)
	delegateOnInitialize();
#endif
}

#if defined(UE3_RETAIL_TD)
#include "UnCoreNative.h"

namespace
{
	const Native* FindUIInteractionNative(const TCHAR* Name)
	{
		struct FEntry
		{
			const TCHAR* Name;
			Native Function;
		};
		static const FEntry Entries[] =
		{
			{ TEXT("intUUIInteractionexecCreateScene"), static_cast<Native>(&UUIInteraction::execCreateScene) },
			{ TEXT("intUUIInteractionexecCreateTransientWidget"), static_cast<Native>(&UUIInteraction::execCreateTransientWidget) },
			{ TEXT("intUUIInteractionexecPlayUISound"), static_cast<Native>(&UUIInteraction::execPlayUISound) },
			{ TEXT("intUUIInteractionexecIsMenuLevel"), static_cast<Native>(&UUIInteraction::execIsMenuLevel) },
			{ TEXT("intUUIInteractionexecGetDataStoreClient"), static_cast<Native>(&UUIInteraction::execGetDataStoreClient) },
			{ TEXT("intUUIInteractionexecGetPlayerControllerId"), static_cast<Native>(&UUIInteraction::execGetPlayerControllerId) },
			{ TEXT("intUUIInteractionexecGetPlayerIndex"), static_cast<Native>(&UUIInteraction::execGetPlayerIndex) },
			{ TEXT("intUUIInteractionexecGetPlayerCount"), static_cast<Native>(&UUIInteraction::execGetPlayerCount) },
		};
		for (const FEntry& Entry : Entries)
		{
			if (appStrcmp(Entry.Name, Name) == 0)
			{
				return &Entry.Function;
			}
		}
		return NULL;
	}

	const Native* FindUIRootNative(const TCHAR* Name)
	{
		static const struct { const TCHAR* Name; Native Function; } Entries[] = {
			{ TEXT("intUUIRootexecGetDataStoreFieldValue"), static_cast<Native>(&UUIRoot::execGetDataStoreFieldValue) },
			{ TEXT("intUUIRootexecSetDataStoreFieldValue"), static_cast<Native>(&UUIRoot::execSetDataStoreFieldValue) },
			{ TEXT("intUUIRootexecGetPrimitiveTransform"), static_cast<Native>(&UUIRoot::execGetPrimitiveTransform) },
			{ TEXT("intUUIRootexecSetMouseCaptureOverride"), static_cast<Native>(&UUIRoot::execSetMouseCaptureOverride) },
			{ TEXT("intUUIRootexecGetCursorSize"), static_cast<Native>(&UUIRoot::execGetCursorSize) },
			{ TEXT("intUUIRootexecGetCursorPosition"), static_cast<Native>(&UUIRoot::execGetCursorPosition) },
			{ TEXT("intUUIRootexecGetFaceOrientation"), static_cast<Native>(&UUIRoot::execGetFaceOrientation) },
			{ TEXT("intUUIRootexecGetSceneClient"), static_cast<Native>(&UUIRoot::execGetSceneClient) },
			{ TEXT("intUUIRootexecGetCurrentUIController"), static_cast<Native>(&UUIRoot::execGetCurrentUIController) },
		};
		for (const auto& Entry : Entries)
		{
			if (appStrcmp(Entry.Name, Name) == 0)
			{
				return &Entry.Function;
			}
		}
		return NULL;
	}

	const Native* FindInteractionNative(const TCHAR* Name)
	{
		if (appStrcmp(Name, TEXT("intUInteractionexecInit")) == 0)
		{
			static const Native Init = static_cast<Native>(&UInteraction::execInit);
			return &Init;
		}
		return nullptr;
	}
}


static const Native* FindUIInputConfigurationNative(const TCHAR* Name)
{
	static const Native Callback = static_cast<Native>(&UUIInputConfiguration::execLoadInputAliasClasses);
	return appStrcmp(Name, TEXT("intUUIInputConfigurationexecLoadInputAliasClasses")) == 0 ? &Callback : NULL;
}

void InitializeRetailUIInputConfigurationRegistrant(INT& Lookup)
{
	UUIInputConfiguration::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIInputConfigurationNative);
}

void InitializeRetailUIInteractionRegistrant(INT& Lookup)
{
	UUIInteraction::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIInteractionNative);
}

void InitializeRetailUIRootRegistrant(INT& Lookup)
{
	UUIRoot::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIRootNative);
}

void InitializeRetailInteractionRegistrant(INT& Lookup)
{
	UInteraction::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindInteractionNative);
}
#endif

/* ==========================================================================================================
	FInputEventParameters
========================================================================================================== */
/** Default constructor */
FInputEventParameters::FInputEventParameters()
: PlayerIndex(INDEX_NONE)
, InputKeyName(NAME_None)
, EventType(IE_MAX)
, InputDelta(0.f)
, DeltaTime(0.f)
, bAltPressed(FALSE)
, bCtrlPressed(FALSE)
, bShiftPressed(FALSE)
{
}

/** Input Key Event constructor */
FInputEventParameters::FInputEventParameters( INT InPlayerIndex, INT InControllerId, FName KeyName, EInputEvent Event, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift, FLOAT AmountDepressed/*=1.f*/ )
: PlayerIndex(InPlayerIndex)
, ControllerId(InControllerId)
, InputKeyName(KeyName)
, EventType(Event)
, InputDelta(AmountDepressed)
, DeltaTime(0.f)
, bAltPressed(bAlt)
, bCtrlPressed(bCtrl)
, bShiftPressed(bShift)
{
}

/** Input Axis Event constructor */
FInputEventParameters::FInputEventParameters( INT InPlayerIndex, INT InControllerId, FName KeyName, FLOAT AxisAmount, FLOAT InDeltaTime, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift )
: PlayerIndex(InPlayerIndex)
, ControllerId(InControllerId)
, InputKeyName(KeyName)
, EventType(IE_Axis)
, InputDelta(AxisAmount)
, DeltaTime(InDeltaTime)
, bAltPressed(bAlt)
, bCtrlPressed(bCtrl)
, bShiftPressed(bShift)
{
}

/* ==========================================================================================================
	FSubscribedInputEventParameters
========================================================================================================== */
/** Default constructor */
FSubscribedInputEventParameters::FSubscribedInputEventParameters() : FInputEventParameters(), InputAliasName(NAME_None)
{
}

/** Input Key Event constructor */
FSubscribedInputEventParameters::FSubscribedInputEventParameters( INT InPlayerIndex, INT InControllerId, FName KeyName, EInputEvent Event, FName InInputAliasName, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift, FLOAT AmountDepressed/*=1.f*/ )
: FInputEventParameters(InPlayerIndex, InControllerId, KeyName, Event, bAlt, bCtrl, bShift, AmountDepressed), InputAliasName(InInputAliasName)
{
}

/** Input Axis Event constructor */
FSubscribedInputEventParameters::FSubscribedInputEventParameters( INT InPlayerIndex, INT InControllerId, FName KeyName, FName InInputAliasName, FLOAT AxisAmount, FLOAT InDeltaTime, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift )
: FInputEventParameters(InPlayerIndex, InControllerId, KeyName, AxisAmount, InDeltaTime, bAlt, bCtrl, bShift), InputAliasName(InInputAliasName)
{
}

/** Copy constructor */
FSubscribedInputEventParameters::FSubscribedInputEventParameters( const FSubscribedInputEventParameters& Other )
: FInputEventParameters((const FInputEventParameters&)Other), InputAliasName(Other.InputAliasName)
{
}
FSubscribedInputEventParameters::FSubscribedInputEventParameters( const FInputEventParameters& Other, FName InInputAliasName )
: FInputEventParameters(Other), InputAliasName(InInputAliasName)
{
}
