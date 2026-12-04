#include "EnginePrivate.h"
#include "UIScene.h"
#include "UIObject.h"
#include "UIState.h"
#include "UITexture.h"
#include "UIToolTip.h"
#include "UIContextMenu.h"
#include "EngineUIPrivateClasses.h"
#include "UISequence.h"
#include "UIComponent.h"
#include "UnCoreNative.h"

#include "SceneDataStore.h"
#if UE3_RETAIL_TD
static_assert(sizeof(FUIDockingNode) == 0x08);
static_assert(sizeof(FInputEventSubscription) == 0x14);
static_assert(offsetof(FInputEventSubscription, Subscribers) == 0x08);
static_assert(sizeof(UUIScene) == 0x248);
static_assert(offsetof(UUIScene, PlayerOwner) == 0x170);
static_assert(offsetof(UUIScene, RenderStack) == 0x198);
static_assert(offsetof(UUIScene, __ShouldModulateBackgroundAlpha__Delegate) == 0x23c);
static_assert(offsetof(UUIScene, InputSubscriptions) == 0x1a4);
static_assert(offsetof(UUIScene, LastPlayerIndex) == 0x1e0);
static_assert(offsetof(UUIScene, SceneInputMode) == 0x1ec);

IMPLEMENT_CLASS(UUIScene)

namespace
{
const Native* FindSceneNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Callback;
	} Table[] =
	{
		{ TEXT("intUUISceneexecSetActiveContextMenu"), static_cast<Native>(&UUIScene::execSetActiveContextMenu) },
		{ TEXT("intUUISceneexecGetActiveContextMenu"), static_cast<Native>(&UUIScene::execGetActiveContextMenu) },
		{ TEXT("intUUISceneexecSetActiveToolTip"), static_cast<Native>(&UUIScene::execSetActiveToolTip) },
		{ TEXT("intUUISceneexecGetActiveToolTip"), static_cast<Native>(&UUIScene::execGetActiveToolTip) },
		{ TEXT("intUUISceneexecGetDefaultContextMenu"), static_cast<Native>(&UUIScene::execGetDefaultContextMenu) },
		{ TEXT("intUUISceneexecGetDefaultToolTip"), static_cast<Native>(&UUIScene::execGetDefaultToolTip) },
		{ TEXT("intUUISceneexecIsSceneActive"), static_cast<Native>(&UUIScene::execIsSceneActive) },
		{ TEXT("intUUISceneexecGetWorldInfo"), static_cast<Native>(&UUIScene::execGetWorldInfo) },
		{ TEXT("intUUISceneexecSetSceneInputMode"), static_cast<Native>(&UUIScene::execSetSceneInputMode) },
		{ TEXT("intUUISceneexecGetPreviousScene"), static_cast<Native>(&UUIScene::execGetPreviousScene) },
		{ TEXT("intUUISceneexecResolveDataStore"), static_cast<Native>(&UUIScene::execResolveDataStore) },
		{ TEXT("intUUISceneexecUnbindSubscribers"), static_cast<Native>(&UUIScene::execUnbindSubscribers) },
		{ TEXT("intUUISceneexecSaveSceneDataValues"), static_cast<Native>(&UUIScene::execSaveSceneDataValues) },
		{ TEXT("intUUISceneexecLoadSceneDataValues"), static_cast<Native>(&UUIScene::execLoadSceneDataValues) },
		{ TEXT("intUUISceneexecGetSceneDataStore"), static_cast<Native>(&UUIScene::execGetSceneDataStore) },
		{ TEXT("intUUISceneexecResolveScenePositions"), static_cast<Native>(&UUIScene::execResolveScenePositions) },
		{ TEXT("intUUISceneexecRebuildDockingStack"), static_cast<Native>(&UUIScene::execRebuildDockingStack) },
		{ TEXT("intUUISceneexecForceImmediateSceneUpdate"), static_cast<Native>(&UUIScene::execForceImmediateSceneUpdate) },
	};
	for (const auto& Entry : Table)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Callback;
		}
	}
	return NULL;
}
}

void InitializeRetailUISceneRegistrant(INT& Lookup)
{
	UUIScene::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSceneNative);
}

void UGameUISceneClient::GetScenesToRender(TArray<UUIScene*>& OutScenes) const
{
	TArray<UBOOL> bRenderParents;
	bRenderParents.AddZeroed(GEngine->GamePlayers.Num() + 1);
	for (INT Group = 0; Group < bRenderParents.Num(); ++Group)
	{
		bRenderParents(Group) = TRUE;
	}
	const INT FullscreenGroup = bRenderParents.Num() - 1;

	for (INT Index = ActiveScenes.Num() - 1; Index >= 0; --Index)
	{
		UUIScene* Scene = ActiveScenes(Index);
		if (!Scene)
		{
			continue;
		}

		const INT PlayerIndex = GEngine->GamePlayers.FindItemIndex(Scene->PlayerOwner);
		const INT Group = PlayerIndex == INDEX_NONE ? FullscreenGroup : PlayerIndex;
		if ((bRenderParents(Group) &&
			(Scene->SceneRenderMode != UUIScene::SPLITRENDER_Fullscreen || bRenderParents(FullscreenGroup)))
			|| Scene->bAlwaysRenderScene)
		{
			OutScenes.InsertItem(Scene, 0);
		}
		if (!Scene->bRenderParentScenes)
		{
			bRenderParents(FullscreenGroup) = FALSE;
			bRenderParents(Group) = FALSE;
		}
	}
}

void UGameUISceneClient::Render(FCanvas* Canvas)
{
	TArray<UUIScene*> Scenes;
	GetScenesToRender(Scenes);
	if (!Scenes.Num())
	{
		return;
	}

	UUIInteraction* Interaction = GetOuterUUIInteraction();
	FCanvasScene* PrimitiveScene = Interaction->HasUIPrimitives() ? Interaction->GetUIPrimitiveScene() : NULL;
	const UBOOL bHasPrimitives = PrimitiveScene && PrimitiveScene->GetPrimitiveCount() > 0;

	Canvas->SetBaseTransform(CanvasToScreen);
	TArray<FLOAT> SceneAlpha;
	SceneAlpha.Add(Scenes.Num());
	FLOAT BackgroundAlpha = 1.f;
	for (INT Index = Scenes.Num() - 1; Index >= 0; --Index)
	{
		UUIScene* Scene = Scenes(Index);
		SceneAlpha(Index) = Scene->bAlwaysRenderScene ? 1.f : BackgroundAlpha;
		FLOAT Modulation = OverlaySceneAlphaModulation;
		if (Scene->ShouldModulateBackgroundAlpha(Modulation))
		{
			BackgroundAlpha *= Modulation;
		}
	}

	for (INT Index = 0; Index < Scenes.Num(); ++Index)
	{
		DrawSceneLayer(Canvas, *Scenes(Index), SceneAlpha(Index), bHasPrimitives);
	}

	Canvas->SetBaseTransform(FCanvas::CalcBaseTransform2D(RenderViewport->GetSizeX(), RenderViewport->GetSizeY()));
	if (bRenderDebugInfo)
	{
		RenderDebugInfo(Canvas);
	}

	UGameViewportClient* GameViewport = Interaction->GetOuterUGameViewportClient();
	const UBOOL bViewportFocused = !GameViewport || !GameViewport->Viewport || GameViewport->IsFocused(GameViewport->Viewport);
	const UBOOL bDrawCursor = bRenderCursor && CurrentMouseCursor && bViewportFocused;
	GameViewport->SetDisplayingUIMouseCursor(bDrawCursor);
	if (bDrawCursor && MousePosition.Y >= 0)
	{
		DrawCursorTexture(Canvas, static_cast<FLOAT>(RenderViewport->GetSizeY()));
	}
}

UBOOL UGameUISceneClient::DrawSceneLayer(FCanvas* Canvas, UUIScene& Scene, FLOAT Opacity, UBOOL bHasPrimitives)
{
	if (Scene.bHidden)
	{
		return FALSE;
	}
	Canvas->SetDepthTestingEnabled(bHasPrimitives && Scene.bEnableSceneDepthTesting);
	const FLOAT CanvasAlpha = Canvas->AlphaModulate;
	Canvas->AlphaModulate *= Opacity;
	RenderScene(Canvas, &Scene);
	Canvas->AlphaModulate = CanvasAlpha;
	Canvas->SetDepthTestingEnabled(FALSE);
	return TRUE;
}

void UGameUISceneClient::DrawCursorTexture(FCanvas* Canvas, FLOAT ViewportHeight)
{
	FRenderParameters Parameters{};
	Parameters.DrawX = static_cast<FLOAT>(MousePosition.X);
	Parameters.DrawY = static_cast<FLOAT>(MousePosition.Y);
	Parameters.Scaling = FVector2D(1.f, 1.f);
	const BYTE DefaultTextAlignment = 3;
	Parameters.TextAlignment[0] = DefaultTextAlignment;
	Parameters.TextAlignment[1] = DefaultTextAlignment;
	Parameters.ImageExtent = FVector2D(0.f, 0.f);
	Parameters.DrawCoords = FTextureCoordinates(0.f, 0.f, 0.f, 0.f);
	Parameters.SpacingAdjust = FVector2D(0.f, 0.f);
	Parameters.ViewportHeight = ViewportHeight;
	Parameters.ForcedColor = FLinearColor(0.f, 0.f, 0.f, 0.f);
	CurrentMouseCursor->GetSurfaceSize(Parameters.DrawXL, Parameters.DrawYL);
	CurrentMouseCursor->Render_Texture(Canvas, Parameters);
}

namespace
{
FString DescribeDebugControl(UUIScreenObject& Control, UBOOL bFullPath, UBOOL bWidgetPath,
	UBOOL bBounds, UBOOL bState, UBOOL bUseScenePosition)
{
	FString Name;
	if (bWidgetPath)
	{
		Name = bFullPath ? Control.GetWidgetPathName() : Control.GetWidgetTag().ToString();
	}
	else
	{
		Name = bFullPath ? Control.GetPathName() : Control.GetName();
	}

	FString Bounds;
	if (bBounds)
	{
		FLOAT Faces[UIFACE_MAX];
		for (INT Face = UIFACE_Left; Face < UIFACE_MAX; ++Face)
		{
			Faces[Face] = bUseScenePosition ? Control.GetPositionInScene(static_cast<EUIWidgetFace>(Face))
				: static_cast<UUIObject&>(Control).RenderBounds[Face];
		}
		Bounds = FString::Printf(TEXT(" [%.2f,%.2f,%.2f,%.2f]"),
			Faces[UIFACE_Left], Faces[UIFACE_Top], Faces[UIFACE_Right], Faces[UIFACE_Bottom]);
	}

	FString CurrentState;
	if (bState)
	{
		UUIState* State = Control.GetCurrentState(INDEX_NONE);
		CurrentState = FString::Printf(TEXT(" (%s)"), *State->GetClass()->GetName());
	}
	return Control.GetClass()->GetName() + TEXT(" ") + Name + Bounds + CurrentState;
}
}

void UGameUISceneClient::RenderDebugInfo(FCanvas* Canvas)
{
	UFont* Font = GEngine->SmallFont;
	if (Font == NULL)
	{
		return;
	}

	const FLOAT Width = RenderViewport ? static_cast<FLOAT>(RenderViewport->GetSizeX()) : 0.f;
	const FLOAT Height = RenderViewport ? static_cast<FLOAT>(RenderViewport->GetSizeY()) : 0.f;
	FLOAT CharWidth, LineHeight;
	Font->GetCharSize(TEXT('0'), CharWidth, LineHeight);
	if (CharWidth == 0.f)
	{
		Font->GetCharSize(TEXT('A'), CharWidth, LineHeight);
	}

	const FString MouseText = FString::Printf(TEXT("Mouse: %i,%i"), MousePosition.X, MousePosition.Y);
	FTextSizingParameters MouseSize(Font, 1.f, 1.f, Height);
	UCanvas::CanvasStringSize(MouseSize, *MouseText);
	const FLOAT TextWidth = bShowMousePos ? Width - MouseSize.DrawXL : Width;
	FLOAT Y = bRenderDebugInfoAtTop ? 0.f : Height;

	auto DrawControl = [&](const TCHAR* Label, UUIScreenObject* Control, const FLinearColor& Color,
		FLOAT AvailableWidth, UBOOL bUseScenePosition)
	{
		TArray<FWrappedStringElement> Lines;
		if (Control)
		{
			const FString Text = FString::Printf(TEXT("%s: %s"), Label,
				*DescribeDebugControl(*Control, bDisplayFullPaths, bShowWidgetPath,
					bShowRenderBounds, bShowCurrentState, bUseScenePosition));
			FTextSizingParameters Bounds(0.f, 0.f, AvailableWidth, 0.f, Font);
			UCanvas::WrapString(Bounds, 0.f, *Text, Lines);
		}
		else
		{
			const FString Text = FString::Printf(TEXT("%s: NULL"), Label);
			new(Lines) FWrappedStringElement(*Text, AvailableWidth, LineHeight);
		}

		if (!bRenderDebugInfoAtTop)
		{
			for (INT Index = 0; Index < Lines.Num(); ++Index)
			{
				Y -= Lines(Index).LineExtent.Y;
			}
		}
		const FLOAT FirstLineY = Y;
		for (INT Index = 0; Index < Lines.Num(); ++Index)
		{
			DrawTile(Canvas, 0.f, Y, Width, Lines(Index).LineExtent.Y,
				0.f, 0.f, 0.f, 0.f, FLinearColor::Black);
			DrawString(Canvas, 0.f, Y, *Lines(Index).Value, Font, Color);
			Y += Lines(Index).LineExtent.Y;
		}
		if (!bRenderDebugInfoAtTop)
		{
			Y = FirstLineY;
		}
	};

	const FLinearColor ActiveColor(1.f, 0.f, 0.f, 1.f);
	const FLinearColor FocusedColor(0.f, 0.f, 1.f, 1.f);
	const FLinearColor TargetColor(0.f, 1.f, 0.f, 1.f);
	if (bRenderActiveControlInfo)
	{
		DrawControl(TEXT("Active"), ActiveControl, ActiveColor, TextWidth, FALSE);
	}
	if (bRenderFocusedControlInfo)
	{
		UUIObject* Focused = ActiveScenes.Num() ? ActiveScenes.Last()->GetFocusedControl(TRUE, 0) : NULL;
		DrawControl(TEXT("Focused"), Focused, FocusedColor,
			bRenderActiveControlInfo ? Width : TextWidth, FALSE);
	}
	if (bRenderTargetControlInfo)
	{
		DrawControl(TEXT("Target"), DebugTarget, TargetColor,
			(bRenderActiveControlInfo || bRenderFocusedControlInfo) ? Width : TextWidth, TRUE);
		if (DebugTarget)
		{
			UUIObject* Widget = Cast<UUIObject>(DebugTarget);
			if (Widget)
			{
				Canvas->SetBaseTransform(CanvasToScreen);
				Canvas->PushRelativeTransform(Widget->GetRenderTransform());
			}
			const FVector2D TopLeft(DebugTarget->GetPositionInViewport(UIFACE_Left),
				DebugTarget->GetPositionInViewport(UIFACE_Top));
			const FVector2D BottomRight(DebugTarget->GetPositionInViewport(UIFACE_Right),
				DebugTarget->GetPositionInViewport(UIFACE_Bottom));
			DrawBox2D(Canvas, TopLeft, BottomRight, TargetColor);
			if (Widget)
			{
				Canvas->PopTransform();
				Canvas->SetBaseTransform(FCanvas::CalcBaseTransform2D(RenderViewport->GetSizeX(), RenderViewport->GetSizeY()));
			}
		}
	}
	if (bShowMousePos)
	{
		DrawString(Canvas, TextWidth, bRenderDebugInfoAtTop ? 0.f : Height - LineHeight,
			*MouseText, Font, FocusedColor);
	}
}

UBOOL UGameUISceneClient::DebugInputKey(FName Key, EInputEvent Event)
{
	const UBOOL bControl = RenderViewport && IsCtrlDown(RenderViewport);
	if (!bInteractiveMode && !bControl)
	{
		return FALSE;
	}

	UUIScene* Scene = NULL;
	for (INT Index = ActiveScenes.Num() - 1; Index >= 0; --Index)
	{
		if (!bSelectVisibleTargetsOnly || !ActiveScenes(Index)->bHidden)
		{
			Scene = ActiveScenes(Index);
			break;
		}
	}
	if (!Scene)
	{
		return FALSE;
	}

	const UBOOL bReleased = Event == IE_Released;
	const UBOOL bTab = Key == KEY_Tab;
	if (bTab || Key == KEY_LeftMouseButton || Key == KEY_XboxTypeS_RightShoulder)
	{
		if (!bReleased)
		{
			return TRUE;
		}
		const TArray<UUIObject*> Candidates = Scene->GetChildren(TRUE, NULL);
		if (!DebugTarget)
		{
			DebugTarget = Scene;
		}
		else if (DebugTarget == Scene)
		{
			DebugTarget = Candidates.Num() ? Candidates(0) : NULL;
		}
		else
		{
			const INT Previous = Candidates.FindItemIndex(Cast<UUIObject>(DebugTarget));
			const INT Step = bTab && RenderViewport && IsShiftDown(RenderViewport) ? -1 : 1;
			UUIObject* Selected = NULL;
			if (Previous != INDEX_NONE)
			{
				const FVector2D Cursor(MousePosition.X, MousePosition.Y);
				for (INT Index = Previous + Step; Candidates.IsValidIndex(Index); Index += Step)
				{
					UUIObject* Candidate = Candidates(Index);
					if (bSelectVisibleTargetsOnly)
					{
						UUIScreenObject* Ancestor = Candidate;
						while (Ancestor && !Ancestor->bHidden)
						{
							Ancestor = Ancestor->GetParent();
						}
						if (Ancestor)
						{
							continue;
						}
					}
					if (bTab || Candidate->ContainsPoint(Cursor))
					{
						Selected = Candidate;
						break;
					}
				}
			}
			DebugTarget = Selected;
		}
		return TRUE;
	}

	if (Key == KEY_MouseScrollDown || Key == KEY_MouseScrollUp || Key == KEY_U)
	{
		if (bReleased)
		{
			if (Key == KEY_MouseScrollDown)
			{
				DebugTarget = DebugTarget ? DebugTarget->GetParent() : NULL;
			}
			else if (Key == KEY_MouseScrollUp)
			{
				if (!DebugTarget)
				{
					DebugTarget = Scene;
				}
				else if (UUIObject* Child = DebugTarget->GetFocusedControl(FALSE, 0))
				{
					DebugTarget = Child;
				}
			}
			else if (DebugTarget)
			{
				UObject::StaticExec(*FString::Printf(TEXT("OBJ DUMP %s"), *DebugTarget->GetPathName()), *GLog);
			}
		}
		return TRUE;
	}

	const UBOOL bLeft = Key == KEY_Left || Key == KEY_XboxTypeS_DPad_Left;
	const UBOOL bRight = Key == KEY_Right || Key == KEY_XboxTypeS_DPad_Right;
	const UBOOL bUp = Key == KEY_Up || Key == KEY_XboxTypeS_DPad_Up;
	const UBOOL bDown = Key == KEY_Down || Key == KEY_XboxTypeS_DPad_Down;
	if (bLeft || bRight || bUp || bDown || Key == KEY_Add || Key == KEY_Subtract ||
		Key == KEY_Multiply || Key == KEY_Divide)
	{
		if (bReleased && DebugTarget)
		{
			const FLOAT FineStep = 1.f;
			const FLOAT CoarseStep = 10.f;
			const FLOAT Step = RenderViewport && IsAltDown(RenderViewport) ? CoarseStep : FineStep;
			if (bLeft || bRight || bUp || bDown)
			{
				const UBOOL bHorizontal = bLeft || bRight;
				const EUIWidgetFace Near = bHorizontal ? UIFACE_Left : UIFACE_Top;
				const EUIWidgetFace Far = bHorizontal ? UIFACE_Right : UIFACE_Bottom;
				const FLOAT Delta = bLeft || bUp ? -Step : Step;
				const FLOAT NewNear = DebugTarget->GetPositionInViewport(Near) + Delta;
				const FLOAT NewFar = DebugTarget->GetPositionInViewport(Far) + Delta;
				DebugTarget->SetPositionFromScale(Near, NewNear, EVALPOS_PixelViewport);
				DebugTarget->SetPositionFromScale(Far, NewFar, EVALPOS_PixelViewport);
			}
			else
			{
				const EUIWidgetFace Face = Key == KEY_Add || Key == KEY_Subtract ? UIFACE_Bottom : UIFACE_Right;
				const FLOAT Delta = Key == KEY_Subtract || Key == KEY_Divide ? -Step : Step;
				DebugTarget->SetPositionFromScale(Face, DebugTarget->GetPositionInViewport(Face) + Delta,
					EVALPOS_PixelViewport);
			}
		}
		return TRUE;
	}

	if (Key == KEY_D && (!bControl || !IsAltDown(RenderViewport)))
	{
		return FALSE;
	}

	UBOOL bConsume = TRUE;
	if (Key == KEY_A)      { bRenderActiveControlInfo ^= bReleased; }
	else if (Key == KEY_C) { bShowMousePos ^= bReleased; }
	else if (Key == KEY_D)
	{
		bRenderDebugInfo ^= bReleased;
		if (bReleased && !bRenderDebugInfo)
		{
			DebugTarget = NULL;
		}
	}
	else if (Key == KEY_F) { bRenderFocusedControlInfo ^= bReleased; }
	else if (Key == KEY_I) { bInteractiveMode ^= bReleased; }
	else if (Key == KEY_M) { bShowCurrentState ^= bReleased; bConsume = FALSE; }
	else if (Key == KEY_P) { bDisplayFullPaths ^= bReleased; }
	else if (Key == KEY_R) { bShowRenderBounds ^= bReleased; bConsume = FALSE; }
	else if (Key == KEY_S) { bRenderDebugInfoAtTop ^= bReleased; }
	else if (Key == KEY_T) { bRenderTargetControlInfo ^= bReleased; }
	else if (Key == KEY_V) { bSelectVisibleTargetsOnly ^= bReleased; bConsume = FALSE; }
	else if (Key == KEY_W) { bShowWidgetPath ^= bReleased; bConsume = FALSE; }
	else
	{
		return FALSE;
	}

	if (bReleased)
	{
		SaveConfig();
	}
	return bConsume;
}

void UUISceneClient::RenderScene(FCanvas* Canvas, UUIScene* Scene)
{
	Scene->Render_Scene(Canvas);
}

UBOOL UUIScene::ShouldModulateBackgroundAlpha(FLOAT& AlphaModulationPercent)
{
	if (!__ShouldModulateBackgroundAlpha__Delegate.IsCallable(this))
	{
		return bRenderParentScenes;
	}
	struct
	{
		FLOAT AlphaModulationPercent;
		UBOOL ReturnValue;
	} Params = { AlphaModulationPercent, FALSE };
	ProcessDelegate(ENGINE_ShouldModulateBackgroundAlpha, &__ShouldModulateBackgroundAlpha__Delegate, &Params);
	AlphaModulationPercent = Params.AlphaModulationPercent;
	return Params.ReturnValue;
}

void UUIScene::Render_Scene(FCanvas* Canvas)
{
	RenderStack.Empty(GetObjectCount() - 1);
	const FLOAT CanvasAlpha = Canvas->AlphaModulate;
	Canvas->AlphaModulate *= Opacity;
	Render_Children(Canvas);
	RenderSceneOverlays(Canvas);
	Canvas->AlphaModulate = CanvasAlpha;
}

void UUIScene::RenderSceneOverlays(FCanvas* Canvas)
{
	if (ActiveContextMenu && !ActiveContextMenu->bHidden)
	{
		if (ActiveContextMenu->bResolvePosition)
		{
			ActiveContextMenu->ResolveContextMenuPosition();
		}
		RenderStack.AddItem(ActiveContextMenu);
		Render_Child(Canvas, *ActiveContextMenu);
	}
	if (ActiveToolTip && !ActiveToolTip->bHidden)
	{
		if (ActiveToolTip->bPendingPositionUpdate || ActiveToolTip->bFollowCursor)
		{
			ActiveToolTip->UpdateToolTipPosition();
		}
		ActiveToolTip->ResolveOverlayPosition();
		Render_Child(Canvas, *ActiveToolTip);
	}
}

void UUIScene::CreatePlayerData(INT PlayerIndex, ULocalPlayer* AddedPlayer)
{
	Super::CreatePlayerData(PlayerIndex, AddedPlayer);
	ProcessEvent(FindFunctionChecked(ENGINE_CalculateInputMask), NULL);
	RequestSceneUpdate(FALSE, TRUE, TRUE, FALSE);
}

void UUIScene::RemovePlayerData(INT PlayerIndex, ULocalPlayer* RemovedPlayer)
{
	Super::RemovePlayerData(PlayerIndex, RemovedPlayer);
	if (PlayerOwner == RemovedPlayer)
	{
		PlayerOwner = GEngine->GamePlayers.Num() ? GEngine->GamePlayers(0) : NULL;
	}
	ProcessEvent(FindFunctionChecked(ENGINE_CalculateInputMask), NULL);
	RequestSceneUpdate(FALSE, TRUE, TRUE, FALSE);
}

void UUIScene::InitializePlayerTracking()
{
	ProcessEvent(FindFunctionChecked(ENGINE_CalculateInputMask), NULL);
	Super::InitializePlayerTracking();
}

namespace
{
void ClearLinksToRemovedWidget(UUIObject& Widget, const UUIObject* Removed, EUIWidgetFace Face)
{
	if (Widget.IsDockedTo(Removed, Face, UIFACE_MAX))
	{
		Widget.Modify(FALSE);
		if (Widget.SetDockTarget(Face, NULL, UIFACE_MAX))
		{
			Widget.SetDockPadding(Face, 0.f, UIPADDINGEVAL_Pixels, FALSE);
		}
	}

	FUINavigationData& Navigation = Widget.NavigationTargets;
	UUIObject* ForcedTarget = Navigation.ForcedNavigationTarget[Face];
	UUIObject* Target = ForcedTarget || Navigation.bNullOverride[Face] ? ForcedTarget : Navigation.NavigationTarget[Face];
	if (Target == Removed)
	{
		Widget.Modify(FALSE);
		if (Widget.SetNavigationTarget(Face, NULL))
		{
			Widget.Modify(FALSE);
			Widget.SetForcedNavigationTarget(Face, NULL, Navigation.bNullOverride[Face]);
		}
	}
}
}

void UUIScene::NotifyRemovedChild(UUIScreenObject* WidgetOwner, UUIObject* OldChild,
	const TArray<UUIObject*>* ExclusionSet)
{
	Super::NotifyRemovedChild(WidgetOwner, OldChild, ExclusionSet);
	if (!OldChild)
	{
		return;
	}
	const TArray<UUIObject*> Remaining = GetChildren(TRUE, ExclusionSet);
	for (INT Index = 0; Index < Remaining.Num(); ++Index)
	{
		for (INT Face = 0; Face < UIFACE_MAX; ++Face)
		{
			ClearLinksToRemovedWidget(*Remaining(Index), OldChild, static_cast<EUIWidgetFace>(Face));
			ClearLinksToRemovedWidget(*OldChild, Remaining(Index), static_cast<EUIWidgetFace>(Face));
		}
	}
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


void UGameUISceneClient::UpdateActiveControlFromMouse()
{
	const INT MousePlayerIndex = 0;
	UClass* ActiveClass = UUIState_Active::StaticClass();
	const FVector2D Cursor(MousePosition.X, MousePosition.Y);
	for (INT SceneIndex = ActiveScenes.Num() - 1; SceneIndex >= 0; --SceneIndex)
	{
		UUIScene* Scene = ActiveScenes(SceneIndex);
		if (Cursor.X >= Scene->GetPositionInViewport(UIFACE_Left) &&
			Cursor.X <= Scene->GetPositionInViewport(UIFACE_Right) &&
			Cursor.Y >= Scene->GetPositionInViewport(UIFACE_Top) &&
			Cursor.Y <= Scene->GetPositionInViewport(UIFACE_Bottom))
		{
			for (INT Index = Scene->RenderStack.Num() - 1; Index >= 0; --Index)
			{
				UUIObject* Widget = Scene->RenderStack(Index);
				if (!Widget || !Widget->IsEnabled(MousePlayerIndex, TRUE) || !Widget->ContainsPoint(Cursor))
				{
					continue;
				}
				if (UUIState* State = Widget->FindActiveState(ActiveClass, MousePlayerIndex))
				{
					if (Widget != ActiveControl)
					{
						SetActiveControl(Widget);
					}
					Widget->ActivateState(State, MousePlayerIndex);
					return;
				}
				if (ActiveControl && !ActiveControl->DeactivateStateByClass(ActiveClass, MousePlayerIndex)
					&& ActiveControl != Widget)
				{
					return;
				}
				if (Widget->ActivateStateByClass(ActiveClass, MousePlayerIndex))
				{
					return;
				}
			}
		}

		if (bRestrictActiveControlToFocusedScene)
		{
			break;
		}
	}
	if (ActiveControl)
	{
		ActiveControl->DeactivateStateByClass(ActiveClass, MousePlayerIndex);
	}
}

UBOOL UGameUISceneClient::SetActiveControl(UUIObject* NewControl)
{
	if (ActiveControl && ActiveControl != NewControl)
	{
		if (UUIScene* OldScene = ActiveControl->GetScene())
		{
			if (UUIToolTip* OldToolTip = OldScene->ActiveToolTip)
			{
				OldToolTip->DeactivateToolTip();
			}
		}
	}

	ActiveControl = NewControl;
	if (NewControl)
	{
		if (UUIInteraction* Controller = GetCurrentUIController())
		{
			Controller->PlayUISound(NewControl->MouseEnterCue, 0);
		}

		UBOOL bCanShowToolTips = FALSE;
		ProcessEvent(FindFunctionChecked(ENGINE_CanShowToolTips), &bCanShowToolTips);
		if (bCanShowToolTips)
		{
			if (UUIScene* Scene = ActiveControl->GetScene())
			{
				if (!Scene->ActiveContextMenu)
				{
					Scene->ActiveToolTip = ActiveControl->GetToolTip();
				}
			}
		}
	}
	return TRUE;
}

void UGameUISceneClient::execSetActiveControl(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIObject, NewControl);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetActiveControl(NewControl);
}

UUIScene* UGameUISceneClient::GetTransientScene() const
{
	return FindSceneByTag(NAME_Transient);
}

void UGameUISceneClient::execGetTransientScene(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UUIScene**>(Result) = GetTransientScene();
}

void UGameUISceneClient::execFindSceneByTag(FFrame& Stack, RESULT_DECL)
{
	P_GET_NAME(SceneTag);
	P_GET_OBJECT_OPTX(ULocalPlayer, PlayerOwner, NULL);
	P_FINISH;
	*static_cast<UUIScene**>(Result) = FindSceneByTag(SceneTag, PlayerOwner);
}

UUIScene* UGameUISceneClient::CreateSceneFromTemplate(UUIScene* SceneTemplate, UObject* Outer, FName SceneTag, UClass* SceneClass)
{
	if (SceneTag == NAME_None)
	{
		SceneTag = SceneTemplate->SceneTag;
	}
	UClass* TemplateClass = SceneTemplate->GetClass();
	if (!SceneClass || !SceneClass->IsChildOf(TemplateClass))
	{
		SceneClass = TemplateClass;
	}

	FObjectDuplicationParameters Duplicate(SceneTemplate, GetTransientPackage());
	Duplicate.DestName = MakeUniqueObjectName(Outer, TemplateClass, SceneTag);
	Duplicate.DestClass = SceneClass;
	Duplicate.FlagMask = RF_AllFlags & ~(RF_DisregardForGC | RF_Standalone | RF_RootSet | RF_ArchetypeObject);
	Duplicate.ApplyFlags = RF_Transient;
	Duplicate.bMigrateArchetypes = TRUE;

	UUIScene* Scene = CastChecked<UUIScene>(StaticDuplicateObjectEx(Duplicate));
	Scene->SceneClient = this;
	Scene->SceneTag = SceneTag;
	Scene->Created(NULL);
	return Scene;
}

UUIScene* UGameUISceneClient::CreateScene(UClass* SceneClass, FName SceneTag, UUIScene* SceneTemplate)
{
	SceneClass = SceneClass ? SceneClass : UUIScene::StaticClass();
	if (!SceneTemplate || !SceneClass->IsChildOf(SceneTemplate->GetClass()))
	{
		SceneTemplate = SceneClass->GetDefaultObject<UUIScene>();
	}
	return CreateSceneFromTemplate(SceneTemplate, GetTransientPackage(), SceneTag, SceneClass);
}

UUIObject* UGameUISceneClient::CreateTransientWidget(UClass* WidgetClass, FName WidgetTag, UUIObject* Owner)
{
	UUIScene* TransientScene = GetTransientScene();
	UUIObject* Widget = TransientScene->CreateWidget(TransientScene, WidgetClass, NULL, NAME_None);
	if (Widget)
	{
		Widget->WidgetTag = WidgetTag;
		UUIScreenObject* Container = Owner && TransientScene->FindChild(Owner->WidgetTag, TRUE)
			? static_cast<UUIScreenObject*>(Owner)
			: TransientScene;
		Container->InsertChild(Widget, INDEX_NONE, TRUE);
	}
	return Widget;
}

UUIScene* UUIInteraction::CreateScene(UClass* SceneClass, FName SceneTag, UUIScene* SceneTemplate)
{
	SceneClass = SceneClass ? SceneClass : UUIScene::StaticClass();
	if (!SceneTemplate)
	{
		SceneTemplate = SceneClass->GetDefaultObject<UUIScene>();
	}
	return SceneClient->CreateSceneFromTemplate(SceneTemplate, GetTransientPackage(), SceneTag, SceneClass);
}

UUIObject* UUIInteraction::CreateTransientWidget(UClass* WidgetClass, FName WidgetTag, UUIObject* Owner)
{
	return SceneClient->CreateTransientWidget(WidgetClass, WidgetTag, Owner);
}

void UGameUISceneClient::execCreateScene(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UClass, SceneClass);
	P_GET_NAME_OPTX(SceneTag, NAME_None);
	P_GET_OBJECT_OPTX(UUIScene, SceneTemplate, NULL);
	P_FINISH;
	*static_cast<UUIScene**>(Result) = CreateScene(SceneClass, SceneTag, SceneTemplate);
}

void UGameUISceneClient::execCreateTransientWidget(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UClass, WidgetClass);
	P_GET_NAME(WidgetTag);
	P_GET_OBJECT_OPTX(UUIObject, Owner, NULL);
	P_FINISH;
	*static_cast<UUIObject**>(Result) = CreateTransientWidget(WidgetClass, WidgetTag, Owner);
}

void UUIInteraction::execCreateScene(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UClass, SceneClass);
	P_GET_NAME_OPTX(SceneTag, NAME_None);
	P_GET_OBJECT_OPTX(UUIScene, SceneTemplate, NULL);
	P_FINISH;
	*static_cast<UUIScene**>(Result) = CreateScene(SceneClass, SceneTag, SceneTemplate);
}

void UUIInteraction::execCreateTransientWidget(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UClass, WidgetClass);
	P_GET_NAME(WidgetTag);
	P_GET_OBJECT_OPTX(UUIObject, Owner, NULL);
	P_FINISH;
	*static_cast<UUIObject**>(Result) = CreateTransientWidget(WidgetClass, WidgetTag, Owner);
}

void UGameUISceneClient::InitializePrimitivesForScenes(FSceneInterface* PrimitiveScene)
{
	for (INT Index = 0; Index < ActiveScenes.Num(); ++Index)
	{
		ActiveScenes(Index)->InitializeScenePrimitives(PrimitiveScene);
	}
}

void UGameUISceneClient::PreRenderPrimitivesForScenes(FSceneInterface* PrimitiveScene)
{
	TArray<UUIScene*> ScenesToRender;
	GetScenesToRender(ScenesToRender);
	for (INT Index = 0; Index < ScenesToRender.Num(); ++Index)
	{
		UUIScene* Scene = ScenesToRender(Index);
		if (!Scene->bHidden)
		{
			Scene->PreRenderScenePrimitives(PrimitiveScene);
		}
	}
}

void UUIScene::IssuePreRenderCallback()
{
	const FVector2D OldSize = CurrentViewportSize;
	SceneClient->GetViewportSize(this, CurrentViewportSize);
	NotifyResolutionChanged(OldSize, CurrentViewportSize);
	Super::IssuePreRenderCallback();
	bIssuedPreRenderCallback = TRUE;
}

void UUIScene::RefreshPrimitiveUsage()
{
	bUpdatePrimitiveUsage = FALSE;
	bUsesPrimitives = bSupports3DPrimitives;
	if (!bUsesPrimitives)
	{
		const TArray<UUIObject*> Widgets = GetChildren(TRUE, NULL);
		for (INT Index = 0; Index < Widgets.Num(); ++Index)
		{
			if (Widgets(Index)->bSupports3DPrimitives)
			{
				bUsesPrimitives = TRUE;
				break;
			}
		}
	}
}

void UUIScene::RefreshSceneFormatting()
{
	const TArray<UUIObject*> Widgets = GetChildren(TRUE, NULL);
	for (INT Index = 0; Index < Widgets.Num(); ++Index)
	{
		Widgets(Index)->RefreshSceneFormatting();
	}
}

UUIToolTip* UUIScene::GetDefaultToolTip()
{
	if (!StandardToolTip)
	{
		if (!DefaultToolTipClass)
		{
			DefaultToolTipClass = UUIToolTip::StaticClass();
		}
		StandardToolTip = CastChecked<UUIToolTip>(
			CreateWidget(this, DefaultToolTipClass, NULL, FName(TEXT("DefaultToolTip"))));
		StandardToolTip->PreInitialize();
		StandardToolTip->Initialize(this, NULL);
		StandardToolTip->eventPostInitialize();
	}
	return StandardToolTip;
}

UUIToolTip* UUIScene::GetActiveToolTip() const
{
	return ActiveToolTip;
}

UBOOL UUIScene::SetActiveToolTip(UUIToolTip* ToolTip)
{
	ActiveToolTip = ToolTip;
	return TRUE;
}

AWorldInfo* UUIScene::GetWorldInfo()
{
	return GWorld ? GWorld->GetWorldInfo() : NULL;
}

void UUIScene::SetSceneInputMode(BYTE NewInputMode)
{
	if (SceneInputMode != NewInputMode)
	{
		SceneInputMode = NewInputMode;
		ProcessEvent(FindFunctionChecked(ENGINE_CalculateInputMask), NULL);
	}
}

void UUIScene::TickActiveToolTip(FLOAT DeltaTime)
{
	if (ActiveToolTip)
	{
		ActiveToolTip->TickToolTip(DeltaTime);
	}
}

void UUIScene::DismissToolTipOnInput()
{
	if (ActiveToolTip && ActiveToolTip->bAutoHideOnInput && ActiveToolTip->DeactivateToolTip())
	{
		ActiveToolTip = NULL;
	}
}

void UUIScene::RefreshSceneStyles()
{
	const TArray<UUIObject*> Widgets = GetChildren(TRUE, NULL);
	for (INT Index = 0; Index < Widgets.Num(); ++Index)
	{
		if (UUIObject* Widget = Widgets(Index))
		{
			Widget->SetStyleDirtiness(TRUE, NULL);
			Widget->ResolveStyles(FALSE, NAME_None, NULL);
		}
	}
}

void UUIScene::BuildDockingStack()
{
	DockingStack.Empty((GetObjectCount() - 1) * UIFACE_MAX);
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		Children(Index)->AddDockingNodes(DockingStack);
	}
	bUpdateDockingStack = FALSE;
	RequestSceneUpdate(FALSE, TRUE, FALSE, FALSE);
	if (GCallbackEvent)
	{
		GCallbackEvent->Send(CALLBACK_UIEditor_ModifiedRenderOrder, this);
	}
}

void UUIScene::ResolveScenePositions()
{
	bUpdateScenePositions = FALSE;
	bUpdateNavigationLinks = TRUE;
	for (INT Index = 0; Index < DockingStack.Num(); ++Index)
	{
		const FUIDockingNode& Node = DockingStack(Index);
		Node.Widget->DockTargets.bResolved[Node.Face] = FALSE;
		Node.Widget->Position.bInvalidated[Node.Face] = TRUE;
	}
	for (INT Face = UIFACE_Left; Face < UIFACE_MAX; ++Face)
	{
		Position.bInvalidated[Face] = FALSE;
	}

	bResolvingScenePositions = TRUE;
	for (INT Index = 0; Index < DockingStack.Num(); ++Index)
	{
		const FUIDockingNode& Node = DockingStack(Index);
		Node.Widget->ResolveFacePosition(static_cast<EUIWidgetFace>(Node.Face));
	}
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		Children(Index)->UpdateRenderBoundsVertices(TRUE);
	}
	bResolvingScenePositions = FALSE;
	if (GCallbackEvent)
	{
		GCallbackEvent->Send(CALLBACK_UIEditor_RefreshScenePositions);
	}
}

void UUIScene::TickScene(FLOAT)
{
	UpdateScene();
}

void UUIScene::UpdateScene()
{
	if (!bIssuedPreRenderCallback)
	{
		IssuePreRenderCallback();
	}
	if (bRefreshStringFormatting)
	{
		RefreshSceneFormatting();
		bRefreshStringFormatting = FALSE;
		bUpdateScenePositions = TRUE;
	}
	if (bRefreshWidgetStyles)
	{
		bRefreshWidgetStyles = FALSE;
		RefreshSceneStyles();
	}
	if (bUpdateDockingStack)
	{
		BuildDockingStack();
	}
	if (bUpdateScenePositions)
	{
		ResolveScenePositions();
	}
	if (bUpdateNavigationLinks)
	{
		bUpdateNavigationLinks = FALSE;
		RebuildNavigationLinks();
	}
	if (bUpdatePrimitiveUsage)
	{
		RefreshPrimitiveUsage();
	}
}

void UUIScene::TickSequence(FLOAT DeltaTime)
{
	if (GIsGame && EventProvider && EventProvider->EventContainer)
	{
		EventProvider->EventContainer->UpdateOp(DeltaTime);
	}
}

UBOOL UUIScene::ResolveInputPlayer(INT ControllerId, EScreenInputMode& OutInputMode, INT& OutPlayerIndex)
{
	OutInputMode = static_cast<EScreenInputMode>(GetSceneInputMode());
	OutPlayerIndex = UUIInteraction::GetPlayerIndex(ControllerId);
	if (OutInputMode == INPUTMODE_None)
	{
		return FALSE;
	}

	if (OutPlayerIndex == INDEX_NONE)
	{
		if (OutInputMode != INPUTMODE_Free)
		{
			return FALSE;
		}
		OutPlayerIndex = UUIInteraction::GetPlayerCount();
	}
	else if (!AcceptsPlayerInput(OutPlayerIndex))
	{
		return FALSE;
	}

	LastPlayerIndex = OutPlayerIndex;
	return TRUE;
}

UBOOL UUIScene::InputChar(INT ControllerId, TCHAR Character)
{
	EScreenInputMode InputMode;
	INT PlayerIndex;
	if (!ResolveInputPlayer(ControllerId, InputMode, PlayerIndex))
	{
		return InputMode != INPUTMODE_None && InputMode != INPUTMODE_MatchingOnly;
	}

	if (const FInputEventSubscription* Subscription = FindInputEventSubscription(KEY_Character, PlayerIndex))
	{
		for (INT Index = 0; Index < Subscription->Subscribers.Num(); ++Index)
		{
			if (Subscription->Subscribers(Index)->ProcessInputChar(PlayerIndex, Character))
			{
				return TRUE;
			}
		}
	}
	return InputMode != INPUTMODE_MatchingOnly;
}

UBOOL UGameUISceneClient::InputChar(INT ControllerId, TCHAR Character)
{
	for (INT Index = ActiveScenes.Num() - 1; Index >= 0; --Index)
	{
		if (ActiveScenes(Index)->InputChar(ControllerId, Character))
		{
			return TRUE;
		}
	}
	return FALSE;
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
FName UUIScene::GetWidgetTag() const
{
	return SceneTag;
}

FString UUIScene::GetWidgetPathName()
{
	return SceneTag.ToString();
}

void UUIScene::execForceImmediateSceneUpdate(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	UpdateScene();
}

void UUIScene::execRebuildDockingStack(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	BuildDockingStack();
}

void UUIScene::execResolveScenePositions(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	ResolveScenePositions();
}

void UUIScene::execLoadSceneDataValues(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	LoadSceneDataValues();
}

void UUIScene::execSaveSceneDataValues(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bUnbindSubscribers, FALSE);
	P_FINISH;
	SaveSceneDataValues(bUnbindSubscribers);
}

void UUIScene::execUnbindSubscribers(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	UnbindSubscribers();
}

void UUIScene::execResolveDataStore(FFrame& Stack, RESULT_DECL)
{
	P_GET_NAME(DataStoreTag);
	P_GET_OBJECT_OPTX(ULocalPlayer, OwnerPlayer, NULL);
	P_FINISH;
	*static_cast<UUIDataStore**>(Result) = FindDataStore(DataStoreTag, OwnerPlayer);
}

void UUIScene::execGetPreviousScene(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bRequireMatchingPlayerOwner, TRUE);
	P_FINISH;
	*static_cast<UUIScene**>(Result) = GetParentScene(bRequireMatchingPlayerOwner);
}

void UUIScene::execSetSceneInputMode(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE(NewInputMode);
	P_FINISH;
	SetSceneInputMode(NewInputMode);
}

void UUIScene::execGetWorldInfo(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<AWorldInfo**>(Result) = GetWorldInfo();
}

void UUIScene::execGetDefaultToolTip(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UUIToolTip**>(Result) = GetDefaultToolTip();
}

void UUIScene::execGetDefaultContextMenu(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UUIContextMenu**>(Result) = GetDefaultContextMenu();
}

void UUIScene::execGetActiveToolTip(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UUIToolTip**>(Result) = GetActiveToolTip();
}

void UUIScene::execSetActiveToolTip(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIToolTip, ToolTip);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetActiveToolTip(ToolTip);
}

void UUIScene::execGetActiveContextMenu(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UUIContextMenu**>(Result) = GetActiveContextMenu();
}

void UUIScene::execSetActiveContextMenu(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIContextMenu, ContextMenu);
	P_GET_INT(PlayerIndex);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetActiveContextMenu(ContextMenu, PlayerIndex);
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

UUIDataStore* UUIScene::FindDataStore(FName DataStoreTag, ULocalPlayer* OwnerPlayer)
{
	if (DataStoreTag == NAME_SceneData)
	{
		return GetSceneDataStore();
	}
	UDataStoreClient* Client = UUIInteraction::GetDataStoreClient();
	return Client ? Client->FindDataStore(DataStoreTag, OwnerPlayer ? OwnerPlayer : PlayerOwner) : NULL;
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

namespace
{
struct FSceneInputModifiers
{
	UBOOL bAlt;
	UBOOL bCtrl;
	UBOOL bShift;

	explicit FSceneInputModifiers(const UUIScene& Scene)
	{
		FViewport* Viewport = Scene.SceneClient ? Scene.SceneClient->RenderViewport : NULL;
		bShift = Viewport && IsShiftDown(Viewport);
		bCtrl = Viewport && IsCtrlDown(Viewport);
		bAlt = Viewport && IsAltDown(Viewport);
	}
};

struct FSceneRawInputParameters
{
	FInputEventParameters Event;
	UBOOL bHandled;
};

UBOOL DispatchInputSubscriptions(const FInputEventSubscription& Subscription, const FInputEventParameters& Event)
{
	for (INT Index = 0; Index < Subscription.Subscribers.Num(); ++Index)
	{
		if (Subscription.Subscribers(Index)->ProcessInput(Event))
		{
			return TRUE;
		}
	}
	return FALSE;
}
}

UBOOL UUIScene::InputKey(INT ControllerId, FName Key, EInputEvent Event, FLOAT AmountDepressed, UBOOL)
{
	EScreenInputMode InputMode;
	INT PlayerIndex;
	if (!ResolveInputPlayer(ControllerId, InputMode, PlayerIndex))
	{
		return InputMode != INPUTMODE_None && InputMode != INPUTMODE_MatchingOnly;
	}

	UBOOL bHandled = FALSE;
	if (const FInputEventSubscription* Subscription = FindInputEventSubscription(Key, PlayerIndex))
	{
		const FSceneInputModifiers Modifiers(*this);
		const FInputEventParameters Params(PlayerIndex, ControllerId, Key, Event,
			Modifiers.bAlt, Modifiers.bCtrl, Modifiers.bShift, AmountDepressed);
		bHandled = DispatchInputSubscriptions(*Subscription, Params);
		DismissToolTipOnInput();
	}

	if (!bHandled && __OnRawInputKey__Delegate.IsCallable(this))
	{
		const FSceneInputModifiers Modifiers(*this);
		FSceneRawInputParameters Params = {
			FInputEventParameters(PlayerIndex, ControllerId, Key, Event,
				Modifiers.bAlt, Modifiers.bCtrl, Modifiers.bShift, AmountDepressed),
			FALSE
		};
		ProcessDelegate(ENGINE_OnRawInputKey, &__OnRawInputKey__Delegate, &Params);
		bHandled = Params.bHandled;
		if (bHandled)
		{
			Params.bHandled = FALSE;
			ProcessEvent(FindFunctionChecked(ENGINE_PlayInputKeyNotification), &Params);
		}
	}
	return bHandled || InputMode != INPUTMODE_MatchingOnly;
}

UBOOL UUIScene::InputAxis(INT ControllerId, FName Key, FLOAT Delta, FLOAT DeltaTime, UBOOL)
{
	const UBOOL bCursorConsumesAxis = bDisplayCursor;
	EScreenInputMode InputMode;
	INT PlayerIndex;
	if (!ResolveInputPlayer(ControllerId, InputMode, PlayerIndex))
	{
		return InputMode != INPUTMODE_None && InputMode != INPUTMODE_MatchingOnly;
	}

	if (const FInputEventSubscription* Subscription = FindInputEventSubscription(Key, PlayerIndex))
	{
		const FSceneInputModifiers Modifiers(*this);
		const FInputEventParameters Params(PlayerIndex, ControllerId, Key, Delta, DeltaTime,
			Modifiers.bAlt, Modifiers.bCtrl, Modifiers.bShift);
		if (DispatchInputSubscriptions(*Subscription, Params))
		{
			return TRUE;
		}
	}

	UBOOL bHandled = bCursorConsumesAxis;
	if (!bHandled && __OnRawInputAxis__Delegate.IsCallable(this))
	{
		const FSceneInputModifiers Modifiers(*this);
		FSceneRawInputParameters Params = {
			FInputEventParameters(PlayerIndex, ControllerId, Key, Delta, DeltaTime,
				Modifiers.bAlt, Modifiers.bCtrl, Modifiers.bShift),
			FALSE
		};
		ProcessDelegate(ENGINE_OnRawInputAxis, &__OnRawInputAxis__Delegate, &Params);
		bHandled = Params.bHandled;
	}
	return bHandled || InputMode != INPUTMODE_MatchingOnly;
}

UBOOL UGameUISceneClient::InputKey(INT ControllerId, FName Key, EInputEvent Event, FLOAT AmountDepressed, UBOOL bGamepad)
{
	if (InitialPressedKeys.Num() && (Event == IE_Repeat || Event == IE_Released))
	{
		if (TArray<FName>* PlayerKeys = InitialPressedKeys.Find(ControllerId))
		{
			const INT KeyIndex = PlayerKeys->FindItemIndex(Key);
			if (KeyIndex != INDEX_NONE)
			{
				if (Event == IE_Released)
				{
					PlayerKeys->Remove(KeyIndex);
				}
				return TRUE;
			}
		}
	}
	if (bEnableDebugInput && IsUIActive(SCENEFILTER_Any) && DebugInputKey(Key, Event))
	{
		return TRUE;
	}
	for (INT Index = ActiveScenes.Num() - 1; Index >= 0; --Index)
	{
		if (ActiveScenes(Index)->InputKey(ControllerId, Key, Event, AmountDepressed, bGamepad))
		{
			return TRUE;
		}
	}
	return FALSE;
}

UBOOL UGameUISceneClient::InputAxis(INT ControllerId, FName Key, FLOAT Delta, FLOAT DeltaTime, UBOOL)
{
	for (INT Index = ActiveScenes.Num() - 1; Index >= 0; --Index)
	{
		if (ActiveScenes(Index)->InputAxis(ControllerId, Key, Delta, DeltaTime, FALSE))
		{
			return TRUE;
		}
	}
	return FALSE;
}

namespace
{
const Native* FindGameSceneClientNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUGameUISceneClientexecSetActiveControl"), static_cast<Native>(&UGameUISceneClient::execSetActiveControl) },
		{ TEXT("intUGameUISceneClientexecCanUnpauseInternalUI"), static_cast<Native>(&UGameUISceneClient::execCanUnpauseInternalUI) },
		{ TEXT("intUGameUISceneClientexecRequestPausedUpdate"), static_cast<Native>(&UGameUISceneClient::execRequestPausedUpdate) },
		{ TEXT("intUGameUISceneClientexecRequestCursorRenderUpdate"), static_cast<Native>(&UGameUISceneClient::execRequestCursorRenderUpdate) },
		{ TEXT("intUGameUISceneClientexecRequestInputProcessingUpdate"), static_cast<Native>(&UGameUISceneClient::execRequestInputProcessingUpdate) },
		{ TEXT("intUGameUISceneClientexecFindSceneByTag"), static_cast<Native>(&UGameUISceneClient::execFindSceneByTag) },
		{ TEXT("intUGameUISceneClientexecCreateTransientWidget"), static_cast<Native>(&UGameUISceneClient::execCreateTransientWidget) },
		{ TEXT("intUGameUISceneClientexecCreateScene"), static_cast<Native>(&UGameUISceneClient::execCreateScene) },
		{ TEXT("intUGameUISceneClientexecGetTransientScene"), static_cast<Native>(&UGameUISceneClient::execGetTransientScene) },
		{ TEXT("intUGameUISceneClientexecGetCurrentNetMode"), static_cast<Native>(&UGameUISceneClient::execGetCurrentNetMode) },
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

void InitializeRetailGameUISceneClientRegistrant(INT& Lookup)
{
	UGameUISceneClient::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindGameSceneClientNative);
}
#endif
