#include "EnginePrivate.h"
#include "UIScene.h"
#include "UIToolTip.h"
#include "UICompDrawString.h"
#include "UnCoreNative.h"
#include "EngineUIPrivateClasses.h"
#include "UITexture.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIToolTip)

static_assert(sizeof(UUIToolTip) == 0x450);
static_assert(offsetof(UUIToolTip, SecondsActive) == 0x420);
static_assert(offsetof(UUIToolTip, __ActivateToolTip__Delegate) == 0x424);
static_assert(offsetof(UUIToolTip, __DeactivateToolTip__Delegate) == 0x430);
static_assert(offsetof(UUIToolTip, __CanShowToolTip__Delegate) == 0x43c);

namespace
{
constexpr FLOAT CursorClearance = 10.f;
constexpr FLOAT AboveCursorThreshold = 0.125f;

UBOOL GetCursorPosition(FVector2D& Position, const UUIScene* Scene)
{
	if (const UGameUISceneClient* Client = UUIRoot::GetSceneClient())
	{
		Position = FVector2D(Client->MousePosition.X, Client->MousePosition.Y);
		return TRUE;
	}
	if (Scene && Scene->SceneClient && Scene->SceneClient->RenderViewport)
	{
		FViewport* Viewport = Scene->SceneClient->RenderViewport;
		Position = FVector2D(Viewport->GetMouseX(), Viewport->GetMouseY());
		return TRUE;
	}
	return FALSE;
}

UBOOL GetCursorSize(FVector2D& Size)
{
	const UGameUISceneClient* Client = UUIRoot::GetSceneClient();
	if (!Client || !Client->bRenderCursor || !Client->CurrentMouseCursor)
	{
		return FALSE;
	}
	Client->CurrentMouseCursor->GetSurfaceSize(Size.X, Size.Y);
	return TRUE;
}
}

UUIToolTip* UUIToolTip::ActivateToolTip(UUIToolTip* Sender)
{
	struct
	{
		UUIToolTip* Sender;
		UUIToolTip* ReturnValue;
	} Params = { Sender, NULL };
	ProcessDelegate(ENGINE_ActivateToolTip, &__ActivateToolTip__Delegate, &Params);
	return Params.ReturnValue;
}

void UUIToolTip::SetToolTipBinding(const FUIDataStoreBinding& Binding)
{
	if (DataSource.Subscriber.GetObject() != Binding.Subscriber.GetObject() ||
		DataSource.Subscriber.GetInterface() != Binding.Subscriber.GetInterface() ||
		DataSource.RequiredFieldType != Binding.RequiredFieldType ||
		DataSource.MarkupString != Binding.MarkupString ||
		DataSource.DataStoreName != Binding.DataStoreName ||
		DataSource.DataStoreField != Binding.DataStoreField ||
		DataSource.ResolvedDataStore != Binding.ResolvedDataStore)
	{
		DataSource = Binding;
		RefreshSubscriberValue(INDEX_NONE);
	}
}

UBOOL UUIToolTip::DeactivateToolTip()
{
	UBOOL bDeactivated = FALSE;
	ProcessDelegate(ENGINE_DeactivateToolTip, &__DeactivateToolTip__Delegate, &bDeactivated);
	return bDeactivated;
}

UUIToolTip* UUIToolTip::BeginTracking()
{
	SecondsActive = 0.f;
	if (UUIScene* Scene = GetScene())
	{
		if (UUIToolTip* PreviousToolTip = Scene->ActiveToolTip)
		{
			if (PreviousToolTip != this && !PreviousToolTip->bHidden)
			{
				if (const UUIInteraction* Controller = GetCurrentUIController())
				{
					SecondsActive = Controller->ToolTipInitialDelaySeconds;
				}
			}
		}
	}
	bPendingPositionUpdate = TRUE;
	return this;
}

UBOOL UUIToolTip::EndTracking()
{
	SecondsActive = -1.f;
	UBOOL bVisible = FALSE;
	ProcessEvent(FindFunctionChecked(ENGINE_SetVisibility), &bVisible);
	if (UUIScene* Scene = GetScene())
	{
		if (Scene->ActiveToolTip == this)
		{
			Scene->ActiveToolTip = NULL;
		}
	}
	bPendingPositionUpdate = FALSE;
	bResolveToolTipPosition = FALSE;
	return TRUE;
}

void UUIToolTip::TickToolTip(FLOAT DeltaTime)
{
	const UUIInteraction* Controller = GetCurrentUIController();
	if (!Controller)
	{
		return;
	}

	SecondsActive += DeltaTime;
	const FLOAT Expiration = Controller->ToolTipExpirationSeconds;
	if (bHidden)
	{
		if (SecondsActive > Controller->ToolTipInitialDelaySeconds &&
			(Expiration == 0.f || SecondsActive <= Expiration))
		{
			if (__CanShowToolTip__Delegate.IsCallable(this))
			{
				struct
				{
					UUIToolTip* Sender;
					UBOOL ReturnValue;
				} Params = { this, FALSE };
				ProcessDelegate(ENGINE_CanShowToolTip, &__CanShowToolTip__Delegate, &Params);
				if (!Params.ReturnValue)
				{
					SecondsActive = 0.f;
					return;
				}
			}
			UBOOL bVisible = TRUE;
			ProcessEvent(FindFunctionChecked(ENGINE_SetVisibility), &bVisible);
			UpdateToolTipPosition();
		}
	}
	else if (Expiration > 0.f && SecondsActive > Expiration)
	{
		UBOOL bVisible = FALSE;
		ProcessEvent(FindFunctionChecked(ENGINE_SetVisibility), &bVisible);
		bPendingPositionUpdate = FALSE;
	}
}

FLOAT UUIToolTip::GetToolTipLeft()
{
	FVector2D Cursor;
	UUIScene* Scene = GetScene();
	if (!GetCursorPosition(Cursor, Scene))
	{
		return 0.f;
	}
	FLOAT Left = Cursor.X;
	if (Scene && Scene->SceneClient)
	{
		const FLOAT Width = GetBounds(UIORIENT_Horizontal, EVALPOS_PixelViewport, FALSE);
		if (Left + Width > Scene->CurrentViewportSize.X)
		{
			Left -= Width + CursorClearance;
		}
	}
	return Left;
}

FLOAT UUIToolTip::GetToolTipTopAboveCursor()
{
	UUIScene* Scene = GetScene();
	FVector2D Cursor;
	FVector2D Origin;
	if (!GetCursorPosition(Cursor, Scene) || !Scene || !Scene->SceneClient
		|| !Scene->SceneClient->GetViewportOffset(Scene, Origin))
	{
		return 0.f;
	}
	const FLOAT Height = GetBounds(UIORIENT_Vertical, EVALPOS_PixelViewport, FALSE);
	const FLOAT Above = Cursor.Y - Height - CursorClearance;
	return Origin.Y > Above ? Max(Above, GetToolTipTopBelowCursor()) : Above;
}

FLOAT UUIToolTip::GetToolTipTopBelowCursor()
{
	UUIScene* Scene = GetScene();
	FVector2D Cursor;
	FVector2D Origin;
	FVector2D CursorSize(0.f, 0.f);
	if (!GetCursorPosition(Cursor, Scene) || !Scene || !Scene->SceneClient
		|| !Scene->SceneClient->GetViewportOffset(Scene, Origin) || !GetCursorSize(CursorSize))
	{
		return 0.f;
	}
	const FLOAT Below = Max(Cursor.Y, Origin.Y + CursorSize.Y) + CursorClearance;
	const FLOAT Height = GetBounds(UIORIENT_Vertical, EVALPOS_PixelViewport, FALSE);
	return Below + Height > Scene->CurrentViewportSize.Y ? Max(Below, GetToolTipTopAboveCursor()) : Below;
}

FLOAT UUIToolTip::GetToolTipTop()
{
	UUIScene* Scene = GetScene();
	FVector2D Cursor;
	if (!GetCursorPosition(Cursor, Scene))
	{
		return 0.f;
	}

	FLOAT Top = Cursor.Y;
	if (Scene && Scene->SceneClient)
	{
		Top = Cursor.Y > Scene->CurrentViewportSize.Y * AboveCursorThreshold
			? GetToolTipTopAboveCursor() : GetToolTipTopBelowCursor();
		FVector2D Origin;
		if (Scene->SceneClient->GetViewportOffset(Scene, Origin) && Origin.Y > Top)
		{
			Top = GetToolTipTopBelowCursor();
		}
	}
	return Top;
}

void UUIToolTip::UpdateToolTipPosition()
{
	bPendingPositionUpdate = FALSE;
	const FLOAT Left = GetToolTipLeft();
	const FLOAT Top = GetToolTipTop();
	Position.SetValue(UIFACE_Left, Left, EVALPOS_PixelViewport);
	Position.SetValue(UIFACE_Top, Top, EVALPOS_PixelViewport);
	Position.bInvalidated[UIFACE_Left] = TRUE;
	Position.bInvalidated[UIFACE_Top] = TRUE;
	if (StringRenderComponent)
	{
		StringRenderComponent->bReapplyFormatting = TRUE;
	}
	bResolveToolTipPosition = TRUE;
}

void UUIToolTip::ResolveOverlayPosition()
{
	if (bResolveToolTipPosition)
	{
		TArray<FUIDockingNode> Stack;
		AddDockingNodes(Stack);
		for (INT Index = 0; Index < Stack.Num(); ++Index)
		{
			const FUIDockingNode& Node = Stack(Index);
			Node.Widget->DockTargets.bResolved[Node.Face] = FALSE;
			Node.Widget->Position.bInvalidated[Node.Face] = TRUE;
		}
		for (INT Index = 0; Index < Stack.Num(); ++Index)
		{
			const FUIDockingNode& Node = Stack(Index);
			Node.Widget->ResolveFacePosition(static_cast<EUIWidgetFace>(Node.Face));
		}
		bResolveToolTipPosition = FALSE;
	}
}

void UUIToolTip::execUpdateToolTipPosition(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	UpdateToolTipPosition();
}

void UUIToolTip::execEndTracking(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UBOOL*>(Result) = EndTracking();
}

void UUIToolTip::execBeginTracking(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UUIToolTip**>(Result) = BeginTracking();
}

namespace
{
const Native* FindToolTipNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUIToolTipexecUpdateToolTipPosition"), static_cast<Native>(&UUIToolTip::execUpdateToolTipPosition) },
		{ TEXT("intUUIToolTipexecEndTracking"), static_cast<Native>(&UUIToolTip::execEndTracking) },
		{ TEXT("intUUIToolTipexecBeginTracking"), static_cast<Native>(&UUIToolTip::execBeginTracking) },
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

void InitializeRetailUIToolTipRegistrant(INT& Lookup)
{
	UUIToolTip::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindToolTipNative);
}
#endif
