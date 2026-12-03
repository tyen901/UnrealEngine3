#include "EnginePrivate.h"
#include "UIScene.h"
#include "UIObject.h"
#include "EngineUIPrivateClasses.h"

#include "SceneDataStore.h"
#if UE3_RETAIL_TD
static_assert(sizeof(FUIDockingNode) == 0x08);
static_assert(sizeof(FInputEventSubscription) == 0x14);
static_assert(offsetof(FInputEventSubscription, Subscribers) == 0x08);
static_assert(sizeof(UUIScene) == 0x248);
static_assert(offsetof(UUIScene, PlayerOwner) == 0x170);
static_assert(offsetof(UUIScene, InputSubscriptions) == 0x1a4);
static_assert(offsetof(UUIScene, LastPlayerIndex) == 0x1e0);
static_assert(offsetof(UUIScene, SceneInputMode) == 0x1ec);

IMPLEMENT_CLASS(UUIScene)

void UUIScene::PreInitialize()
{
	ProcessEvent(FindFunctionChecked(ENGINE_CalculateInputMask), NULL);
	Super::PreInitialize();
}

void UUIScene::RequestPrimitiveUpdate(UBOOL bInitializePrimitives, UBOOL bRecheckPrimitiveUsage)
{
	if (bInitializePrimitives && SceneClient)
	{
		SceneClient->RequestPrimitiveReinitialization(this);
	}
	if (bRecheckPrimitiveUsage)
	{
		bUpdatePrimitiveUsage = TRUE;
	}
}

void UGameUISceneClient::RequestPrimitiveReinitialization(UUIScene*)
{
	GetOuterUUIInteraction()->bIsUIPrimitiveSceneInitialized = FALSE;
}

BYTE UUIScene::GetSceneInputMode()
{
	BYTE InputMode = INPUTMODE_None;
	ProcessDelegate(ENGINE_GetSceneInputMode, &__GetSceneInputMode__Delegate, &InputMode);
	return InputMode;
}


void UUIScene::NotifyResolutionChanged(const FVector2D& OldSize, const FVector2D& NewSize)
{
	Super::NotifyResolutionChanged(OldSize, NewSize);
	if (bIssuedPreRenderCallback)
	{
		RequestFormattingUpdate();
	}
	RebuildKeyboardNavigation();
}

void UUIScene::InvalidatePositionDependencies(EUIWidgetFace Face)
{
	const UBOOL bHorizontal = Face == UIFACE_Left || Face == UIFACE_Right;
	const EUIWidgetFace NearFace = bHorizontal ? UIFACE_Left : UIFACE_Top;
	const EUIWidgetFace FarFace = bHorizontal ? UIFACE_Right : UIFACE_Bottom;
	const UBOOL bNear = Face == NearFace;
	if (bNear && IsPositionCurrent(FarFace))
	{
		const EPositionEvalType FarScale = Position.ScaleType[FarFace];
		if (FarScale == EVALPOS_PixelOwner || (bHorizontal
			? FarScale == EVALPOS_PixelScene || FarScale == EVALPOS_PercentageScene
			: FarScale == EVALPOS_PercentageOwner))
		{
			Position.bInvalidated[FarFace] = TRUE;
		}
	}
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		if (UUIObject* Child = Children(Index))
		{
			const EPositionEvalType ChildNearScale = Child->Position.ScaleType[NearFace];
			if (Child->IsPositionCurrent(NearFace)
				&& (ChildNearScale == EVALPOS_PercentageOwner || ChildNearScale == EVALPOS_PercentageScene
					|| (bNear && (ChildNearScale == EVALPOS_PixelOwner || ChildNearScale == EVALPOS_PixelScene))))
			{
				Child->InvalidatePosition(NearFace);
			}
			const EPositionEvalType ChildFarScale = Child->Position.ScaleType[FarFace];
			if (Child->IsPositionCurrent(FarFace)
				&& (ChildFarScale == EVALPOS_PercentageOwner || ChildFarScale == EVALPOS_PercentageScene))
			{
				Child->InvalidatePosition(FarFace);
			}
		}
	}
}

void UUIScene::RequestSceneUpdate(UBOOL bDocking, UBOOL bPositions, UBOOL bNavigation, UBOOL bWidgetStyles)
{
	bUpdateDockingStack |= bDocking != FALSE;
	bUpdateScenePositions |= bPositions != FALSE;
	bUpdateNavigationLinks |= bNavigation != FALSE;
	bRefreshWidgetStyles |= bWidgetStyles != FALSE;
}

void UUIScene::RequestFormattingUpdate()
{
	bRefreshStringFormatting = TRUE;
}

const UUIScene* UUIScene::GetScene() const
{
	return this;
}

UUIScene* UUIScene::GetScene()
{
	return this;
}
UBOOL UUIScene::IsSceneActive(UBOOL bTopmostScene) const
{
	const UUIInteraction* Controller = UUIRoot::GetCurrentUIController();
	const UGameUISceneClient* Client = Controller ? Controller->SceneClient : NULL;
	if (!Client)
	{
		return SceneClient != NULL;
	}

	for (INT Index = 0; Index < Client->ActiveScenes.Num(); ++Index)
	{
		if (Client->ActiveScenes(Index) == this)
		{
			return !bTopmostScene || Client->ActiveScenes.Last() == this;
		}
	}
	return FALSE;
}

void UUIScene::execIsSceneActive(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bTopmostScene, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsSceneActive(bTopmostScene);
}

USceneDataStore* UUIScene::GetSceneDataStore()
{
	if (!SceneData)
	{
		SceneData = ConstructObject<USceneDataStore>(USceneDataStore::StaticClass(), this);
	}
	return SceneData;
}

DECLARE_FUNCTION(UUIScene::execGetSceneDataStore)
{
	P_FINISH;
	*static_cast<USceneDataStore**>(Result) = GetSceneDataStore();
}

UUIScene* UUIScene::GetParentScene(UBOOL bRestrictToSameOwner) const
{
	const UGameUISceneClient* GameClient = Cast<UGameUISceneClient>(SceneClient);
	if (!GameClient)
	{
		return NULL;
	}

	const TArray<UUIScene*>& Scenes = GameClient->ActiveScenes;
	INT Index = Scenes.FindItemIndex(const_cast<UUIScene*>(this));
	if (Index == INDEX_NONE)
	{
		Index = Scenes.Num();
	}
	for (--Index; Index >= 0; --Index)
	{
		UUIScene* ParentScene = Scenes(Index);
		if (ParentScene && (!bRestrictToSameOwner || ParentScene->PlayerOwner == PlayerOwner))
		{
			return ParentScene;
		}
	}
	return NULL;
}

UBOOL UUIScene::SubscribeInputEvent(FName KeyName, UUIScreenObject* Subscriber, INT PlayerIndex)
{
	TArray<FInputEventSubscription>* PerPlayer = InputSubscriptions.Find(KeyName);
	if (!PerPlayer)
	{
		TArray<FInputEventSubscription> Slots;
		for (INT Index = 0; Index < UCONST_MAX_SUPPORTED_GAMEPADS; ++Index)
		{
			Slots.AddItem(FInputEventSubscription{ KeyName, {} });
		}
		PerPlayer = &InputSubscriptions.Set(KeyName, Slots);
	}
	if (!Subscriber->AcceptsPlayerInput(PlayerIndex))
	{
		return FALSE;
	}

	TArray<UUIScreenObject*>& Subscribers = (*PerPlayer)(PlayerIndex).Subscribers;
	if (Subscribers.ContainsItem(Subscriber))
	{
		return FALSE;
	}
	Subscribers.InsertItem(Subscriber, 0);
	return TRUE;
}

UBOOL UUIScene::UnsubscribeInputEvent(FName KeyName, UUIScreenObject* Subscriber, INT PlayerIndex)
{
	TArray<FInputEventSubscription>* PerPlayer = InputSubscriptions.Find(KeyName);
	if (!PerPlayer || !Subscriber->AcceptsPlayerInput(PlayerIndex))
	{
		return FALSE;
	}
	return (*PerPlayer)(PlayerIndex).Subscribers.RemoveSingleItem(Subscriber) != 0;
}

FInputEventSubscription* UUIScene::FindInputEventSubscription(FName KeyName, INT PlayerIndex)
{
	TArray<FInputEventSubscription>* PerPlayer = InputSubscriptions.Find(KeyName);
	return PerPlayer ? &(*PerPlayer)(PlayerIndex) : NULL;
}
#endif
