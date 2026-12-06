#include "EnginePrivate.h"
#include "UICompDrawImage.h"
#include "UIScrollbar.h"
#include "UIState.h"
#include "UIStyle.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_TD

static_assert(sizeof(UUIComp_DrawComponents) == 0x6c);
static_assert(sizeof(FUIImageStyleOverride) == 0x54);
static_assert(sizeof(UUIComp_DrawImage) == 0xf8);
static_assert(offsetof(UUIComp_DrawImage, StyleResolverTag) == 0x74);
static_assert(offsetof(UUIComp_DrawImage, ImageStyle) == 0xd8);
static_assert(sizeof(UUIButton) == 0x3f0);
static_assert(offsetof(UUIButton, BackgroundImageComponent) == 0x3dc);
static_assert(sizeof(UUIScrollbarButton) == 0x3f0);
static_assert(sizeof(UUIScrollbarMarkerButton) == 0x400);
static_assert(sizeof(UUIScrollbar) == 0x4b0);
static_assert(offsetof(UUIScrollbar, BackgroundImageComponent) == 0x3dc);
static_assert(offsetof(UUIScrollbar, IncrementButton) == 0x3e0);
static_assert(offsetof(UUIScrollbar, DecrementButton) == 0x3e4);
static_assert(offsetof(UUIScrollbar, MarkerButton) == 0x3e8);
static_assert(offsetof(UUIScrollbar, IncrementStyle) == 0x3ec);
static_assert(offsetof(UUIScrollbar, DecrementStyle) == 0x40c);
static_assert(offsetof(UUIScrollbar, MarkerStyle) == 0x42c);
static_assert(offsetof(UUIScrollbar, NudgeValue) == 0x44c);
static_assert(offsetof(UUIScrollbar, BarWidth) == 0x460);
static_assert(offsetof(UUIScrollbar, MinimumMarkerSize) == 0x468);
static_assert(offsetof(UUIScrollbar, ButtonsExtent) == 0x470);
static_assert(offsetof(UUIScrollbar, ScrollbarOrientation) == 0x478);
static_assert(offsetof(UUIScrollbar, MousePosition) == 0x480);
static_assert(offsetof(UUIScrollbar, MousePositionDelta) == 0x48c);
static_assert(offsetof(UUIScrollbar, __OnScrollActivity__Delegate) == 0x490);

IMPLEMENT_CLASS(UUIScrollbarButton)
IMPLEMENT_CLASS(UUIScrollbarMarkerButton)
IMPLEMENT_CLASS(UUIScrollbar)

namespace
{
void AddBackgroundStyleSubscriber(UUIObject& Widget, UUIComp_DrawImage* BackgroundImageComponent)
{
	if (BackgroundImageComponent)
	{
		Widget.StyleSubscribers.AddUniqueItem(
			TScriptInterface<IUIStyleResolver>(BackgroundImageComponent));
	}
}
}

void UUIScrollbar::InitializeWidgetComponents()
{
	AddBackgroundStyleSubscriber(*this, BackgroundImageComponent);
}

void UUIScrollbar::Initialize(UUIScene* InOwnerScene, UUIObject* InOwner)
{
	if (!IncrementButton)
	{
		IncrementButton = Cast<UUIScrollbarButton>(CreateWidget(this, UUIScrollbarButton::StaticClass(),
			NULL, FName(TEXT("IncrementButton"))));
		IncrementButton->BackgroundImageComponent->StyleResolverTag = FName(TEXT("IncrementStyle"));
	}

	if (!DecrementButton)
	{
		DecrementButton = Cast<UUIScrollbarButton>(CreateWidget(this, UUIScrollbarButton::StaticClass(),
			NULL, FName(TEXT("DecrementButton"))));
		DecrementButton->BackgroundImageComponent->StyleResolverTag = FName(TEXT("DecrementStyle"));
	}

	if (!MarkerButton)
	{
		MarkerButton = Cast<UUIScrollbarMarkerButton>(CreateWidget(this, UUIScrollbarMarkerButton::StaticClass(),
			NULL, FName(TEXT("Marker"))));
		const UBOOL bVertical = ScrollbarOrientation == UIORIENT_Vertical;
		MarkerButton->Position.SetValue(bVertical ? UIFACE_Top : UIFACE_Left, 0.f, EVALPOS_PixelOwner);
		MarkerButton->Position.SetValue(bVertical ? UIFACE_Bottom : UIFACE_Right,
			MinimumMarkerSize.GetValue(this), EVALPOS_PixelOwner);
	}

	InsertChild(IncrementButton, INDEX_NONE, TRUE);
	InsertChild(DecrementButton, INDEX_NONE, TRUE);
	InsertChild(MarkerButton, INDEX_NONE, TRUE);

	Super::Initialize(InOwnerScene, InOwner);
}

void UUIScrollbar::OnStyleResolved(UUIStyle* Style, const FName& StylePropertyName, INT StyleIndex, UBOOL)
{
	if (StyleIndex != INDEX_NONE && StyleIndex != 0)
	{
		return;
	}

	static const FName IncrementStyleName(TEXT("IncrementStyle"));
	static const FName DecrementStyleName(TEXT("DecrementStyle"));
	static const FName MarkerStyleName(TEXT("MarkerStyle"));
	UUIScrollbarButton* Button = NULL;
	if (StylePropertyName == IncrementStyleName)
	{
		Button = IncrementButton;
	}
	else if (StylePropertyName == DecrementStyleName)
	{
		Button = DecrementButton;
	}
	else if (StylePropertyName == MarkerStyleName)
	{
		Button = MarkerButton;
	}
	if (!Button || !Button->BackgroundImageComponent)
	{
		return;
	}

	FUIStyleReference& Reference = Button->BackgroundImageComponent->ImageStyle;
	if (Style && (!Style->StyleDataClass ||
		(Reference.RequiredStyleClass && !Style->StyleDataClass->IsChildOf(Reference.RequiredStyleClass))))
	{
		return;
	}
	if (Style || Reference.AssignedStyleID.IsValid())
	{
		Reference.ResolvedStyle = Style;
	}
	Reference.AssignedStyleID.Invalidate();
}


FLOAT UUIScrollbar::GetScrollZoneExtent(FLOAT* OutStart)
{
	const UBOOL bVertical = ScrollbarOrientation != UIORIENT_Horizontal;
	const EUIWidgetFace Near = bVertical ? UIFACE_Top : UIFACE_Left;
	const EUIWidgetFace Far = bVertical ? UIFACE_Bottom : UIFACE_Right;
	const FLOAT Start = DecrementButton->GetPositionInViewport(Far);
	const FLOAT End = IncrementButton->GetPositionInViewport(Near);
	if (OutStart)
	{
		*OutStart = Min(Start, End);
	}
	return Max(End - Start, 0.f);
}

UBOOL UUIScrollbar::RequestMarkerInitialization()
{
	const UBOOL bVertical = ScrollbarOrientation != UIORIENT_Horizontal;
	const EUIWidgetFace Near = bVertical ? UIFACE_Top : UIFACE_Left;
	const EUIWidgetFace Far = bVertical ? UIFACE_Bottom : UIFACE_Right;
	if (!bInitializeMarker &&
		(!DecrementButton || DecrementButton->DockTargets.bResolved[Far]) &&
		(!IncrementButton || IncrementButton->DockTargets.bResolved[Near]))
	{
		bInitializeMarker = TRUE;
		for (INT Face = 0; Face < UIFACE_MAX; ++Face)
		{
			if (DockTargets.bResolved[Face])
			{
				RequestSceneUpdate(FALSE, TRUE, FALSE, FALSE);
				break;
			}
		}
	}
	return bInitializeMarker;
}

void UUIScrollbar::RefreshMarkerPosition()
{
	const EUIWidgetFace Near = ScrollbarOrientation == UIORIENT_Vertical ? UIFACE_Top : UIFACE_Left;
	FLOAT Start;
	const FLOAT ZoneExtent = GetScrollZoneExtent(&Start);
	const FLOAT MarkerExtent = MarkerButton->GetBounds(ScrollbarOrientation, EVALPOS_PixelViewport, FALSE);
	const FLOAT Relative = Start + Max(ZoneExtent - MarkerExtent, 0.f) * MarkerPosPercent
		- GetPositionInViewport(Near);
	MarkerButton->Position.SetValue(Near, Relative, EVALPOS_PixelOwner);
}

void UUIScrollbar::RefreshMarkerSize()
{
	if (MarkerButton->HasActiveStateOfClass(UUIState_Pressed::StaticClass(), GetBestPlayerIndex(), NULL))
	{
		return;
	}

	const FLOAT RequiredSize = Max(GetScrollZoneExtent() * MarkerSizePercent, MinimumMarkerSize.GetValue(this));
	const FLOAT CurrentSize = MarkerButton->GetBounds(ScrollbarOrientation, EVALPOS_PixelViewport, FALSE);
	if (RequiredSize != CurrentSize)
	{
		RequestMarkerInitialization();
		const EUIWidgetFace Far = ScrollbarOrientation != UIORIENT_Horizontal ? UIFACE_Bottom : UIFACE_Right;
		MarkerButton->Position.SetValue(Far, RequiredSize, EVALPOS_PixelOwner);
	}
}

void UUIScrollbar::RefreshNudgeValue()
{
	const FLOAT Pixels = NudgePercent * GetScrollZoneExtent();
	if (Pixels != 0.f)
	{
		NudgeValue = Pixels;
	}
}

void UUIScrollbar::SetMarkerPosition(FLOAT NewPositionPercent)
{
	constexpr DOUBLE PositionTolerance = 0.0001;
	NewPositionPercent = NewPositionPercent >= 0.f ? Min(NewPositionPercent, 1.f) : 0.f;
	if (Abs(static_cast<DOUBLE>(MarkerPosPercent) - NewPositionPercent) > PositionTolerance)
	{
		MarkerPosPercent = NewPositionPercent;
		if (!RequestMarkerInitialization())
		{
			RefreshMarkerPosition();
		}
		MousePositionDelta = 0.f;
	}
}

void UUIScrollbar::ResolveFacePosition(EUIWidgetFace Face)
{
	Super::ResolveFacePosition(Face);
	if (!bInitializeMarker)
	{
		return;
	}
	for (INT Index = 0; Index < UIFACE_MAX; ++Index)
	{
		if (!DockTargets.bResolved[Index])
		{
			return;
		}
	}
	if (IncrementButton && DecrementButton)
	{
		for (INT Index = 0; Index < UIFACE_MAX; ++Index)
		{
			DecrementButton->ResolveFacePosition(static_cast<EUIWidgetFace>(Index));
			IncrementButton->ResolveFacePosition(static_cast<EUIWidgetFace>(Index));
		}
	}
	RefreshMarkerSize();
	RefreshMarkerPosition();
	RefreshNudgeValue();
	bInitializeMarker = FALSE;
}

namespace
{
constexpr DOUBLE ScrollTolerance = 0.0001;

UBOOL GetScrollCursor(FVector2D& Position)
{
	const UGameUISceneClient* SceneClient = UUIRoot::GetSceneClient();
	if (!SceneClient)
		return FALSE;
	Position = FVector2D(SceneClient->MousePosition.X, SceneClient->MousePosition.Y);
	return TRUE;
}
}

FLOAT UUIScrollbar::GetMarkerButtonPosition()
{
	return MarkerButton->GetPositionInViewport(ScrollbarOrientation == UIORIENT_Horizontal ? UIFACE_Left : UIFACE_Top);
}

FLOAT UUIScrollbar::GetScrollZoneWidth()
{
	return BarWidth.GetValue(this);
}

void UUIScrollbar::SetMarkerSize(FLOAT NewSizePercent)
{
	NewSizePercent = NewSizePercent >= 0.f ? Min(NewSizePercent, 1.f) : 0.f;
	if (Abs(static_cast<DOUBLE>(MarkerSizePercent) - NewSizePercent) > ScrollTolerance)
	{
		MarkerSizePercent = NewSizePercent;
		if (!RequestMarkerInitialization())
		{
			RefreshMarkerSize();
			RefreshMarkerPosition();
		}
	}
}

void UUIScrollbar::SetNudgeSizePercent(FLOAT NewNudgePercent)
{
	NewNudgePercent = NewNudgePercent >= 0.f ? Min(NewNudgePercent, 1.f) : 0.f;
	if (Abs(static_cast<DOUBLE>(NudgePercent) - NewNudgePercent) > ScrollTolerance)
	{
		NudgePercent = NewNudgePercent;
		const EUIWidgetFace Near = ScrollbarOrientation == UIORIENT_Horizontal ? UIFACE_Left : UIFACE_Top;
		const EUIWidgetFace Far = ScrollbarOrientation == UIORIENT_Horizontal ? UIFACE_Right : UIFACE_Bottom;
		if (DecrementButton->DockTargets.bResolved[Far] && IncrementButton->DockTargets.bResolved[Near])
			RefreshNudgeValue();
		else
			RequestMarkerInitialization();
	}
}

void UUIScrollbar::SetNudgeSizePixels(FLOAT NudgePixels)
{
	NudgeValue = Max(0.f, NudgePixels);
	if (RequestMarkerInitialization())
	{
		NudgePercent = 0.f;
		return;
	}
	const FLOAT Zone = GetScrollZoneExtent();
	SetNudgeSizePercent(Zone > static_cast<FLOAT>(ScrollTolerance) ? NudgeValue / Zone : 0.f);
}

void UUIScrollbar::IssuePreRenderCallback()
{
	RefreshDocking(TRUE);
	Super::IssuePreRenderCallback();
}

void UUIScrollbar::EnableCornerPadding(UBOOL bEnable)
{
	if (bAddCornerPadding != bEnable)
	{
		bAddCornerPadding = bEnable;
		RefreshDocking(FALSE);
	}
}

void UUIScrollbar::RefreshDocking(UBOOL bForce)
{
	const UBOOL bVertical = ScrollbarOrientation == UIORIENT_Vertical;
	ButtonsExtent.Orientation = ScrollbarOrientation;
	MinimumMarkerSize.Orientation = ScrollbarOrientation;
	BarWidth.Orientation = bVertical ? UIORIENT_Horizontal : UIORIENT_Vertical;
	UUIScreenObject* Parent = Cast<UUIScreenObject>(GetOuter());
	if (!Parent)
		return;

	const FLOAT Width = GetScrollZoneWidth();
	const FLOAT ButtonExtent = ButtonsExtent.GetValue(this);
	const FLOAT CornerPadding = bAddCornerPadding ? Width : 0.f;
	const EUIWidgetFace Near = bVertical ? UIFACE_Top : UIFACE_Left;
	const EUIWidgetFace Far = bVertical ? UIFACE_Bottom : UIFACE_Right;
	const EUIWidgetFace CrossNear = bVertical ? UIFACE_Left : UIFACE_Top;
	const EUIWidgetFace CrossFar = bVertical ? UIFACE_Right : UIFACE_Bottom;

	if (bForce || DockTargets.TargetFace[CrossNear] >= UIFACE_MAX)
		SetDockParameters(CrossNear, Parent, CrossFar, -Width);
	if (bForce || DockTargets.TargetFace[CrossFar] >= UIFACE_MAX)
		SetDockParameters(CrossFar, Parent, CrossFar, 0.f);
	if (bForce || DockTargets.TargetFace[Near] >= UIFACE_MAX)
		SetDockParameters(Near, Parent, Near, 0.f);
	if (bForce || DockTargets.TargetFace[Far] >= UIFACE_MAX || GetDockPaddingPixels(Far) != -CornerPadding)
		SetDockParameters(Far, Parent, Far, -CornerPadding);

	for (INT Face = 0; Face < UIFACE_MAX; ++Face)
	{
		const EUIWidgetFace Side = static_cast<EUIWidgetFace>(Face);
		if (bForce || DecrementButton->DockTargets.TargetFace[Face] >= UIFACE_MAX)
			DecrementButton->SetDockParameters(Side, this, Side == Far ? Near : Side, Side == Far ? ButtonExtent : 0.f);
		if (bForce || IncrementButton->DockTargets.TargetFace[Face] >= UIFACE_MAX)
			IncrementButton->SetDockParameters(Side, this, Side == Near ? Far : Side, Side == Near ? -ButtonExtent : 0.f);
	}
	if (MarkerButton->Position.ScaleType[Far] != EVALPOS_PixelOwner)
	{
		bInitializeMarker = TRUE;
		for (BYTE bResolved : DockTargets.bResolved)
			if (bResolved)
			{
				RequestSceneUpdate(FALSE, TRUE, FALSE, FALSE);
				break;
			}
	}
	MarkerButton->SetPositionScaleType(Far, EVALPOS_PixelOwner);
}

void UUIScrollbar::ScrollIncrement(UUIScreenObject*, INT)
{
	MoveMarker(NudgeValue * NudgeMultiplier);
}

void UUIScrollbar::ScrollDecrement(UUIScreenObject*, INT)
{
	MoveMarker(-NudgeValue * NudgeMultiplier);
}

void UUIScrollbar::MoveMarker(FLOAT Delta)
{
	const UBOOL bVertical = ScrollbarOrientation != UIORIENT_Horizontal;
	const EUIWidgetFace Near = bVertical ? UIFACE_Top : UIFACE_Left;
	const EUIWidgetFace Far = bVertical ? UIFACE_Bottom : UIFACE_Right;
	FLOAT ZoneStart = 0.f;
	const FLOAT ZoneEnd = GetScrollZoneExtent(&ZoneStart) + ZoneStart;
	const FLOAT MarkerStart = MarkerButton->GetPositionInViewport(Near);
	const FLOAT MarkerEnd = MarkerButton->GetPositionInViewport(Far);
	const FLOAT Move = Delta > 0.f ? Min(Delta, ZoneEnd - MarkerEnd) : Max(Delta, ZoneStart - MarkerStart);
	MarkerButton->Position.SetValue(Near, MarkerButton->GetPositionInOwner(Near) + Move, EVALPOS_PixelOwner);
	MarkerButton->InvalidatePosition(Near);
	MarkerButton->ResolveFacePosition(Near);
	MarkerButton->ResolveFacePosition(Far);

	const UBOOL bAtStart = Abs(MarkerButton->GetPositionInViewport(Near) - ZoneStart) < ScrollTolerance;
	const UBOOL bAtEnd = Abs(MarkerButton->GetPositionInViewport(Far) - ZoneEnd) < ScrollTolerance;
	const UBOOL bPositionMaxed = bAtStart || bAtEnd;
	MousePositionDelta += Move;
	if (Abs(MousePositionDelta) + ScrollTolerance >= NudgeValue || (MousePositionDelta != 0.f && bPositionMaxed))
	{
		FLOAT Change = MousePositionDelta / NudgeValue;
		if ((bAtStart && Change > 0.f) || (bAtEnd && Change < 0.f))
			Change = -Change;
		if (__OnScrollActivity__Delegate.IsCallable(this))
		{
			struct
			{
				UUIScrollbar* Sender;
				FLOAT PositionChange;
				UBOOL bPositionMaxed;
				UBOOL ReturnValue;
			} Params{this, Change, bPositionMaxed ? FIRST_BITFIELD : 0, FALSE};
			ProcessDelegate(ENGINE_OnScrollActivity, &__OnScrollActivity__Delegate, &Params);
		}
		MousePositionDelta = 0.f;
	}

	constexpr DOUBLE DeltaTolerance = 1.0e-8;
	if (Abs(Move) - Abs(Delta) > DeltaTolerance)
		MousePositionDelta = 0.f;
}

void UUIScrollbar::DragScrollBegin(UUIScreenObject*, INT)
{
	FVector2D Cursor;
	if (!GetScrollCursor(Cursor))
		return;
	const FVector Point = PixelToWidget(Cursor) + FVector(GPixelCenterOffset, GPixelCenterOffset, 0.f);
	MousePosition.Value[UIORIENT_Horizontal] = Point.X;
	MousePosition.Value[UIORIENT_Vertical] = Point.Y;
	MousePosition.ScaleType[UIORIENT_Horizontal] = EVALPOS_None;
	MousePosition.ScaleType[UIORIENT_Vertical] = EVALPOS_None;
	if (UUIInteraction* Interaction = GetCurrentUIController())
		Interaction->GetOuterUGameViewportClient()->bUIMouseCaptureOverride = TRUE;
}

void UUIScrollbar::DragScrollEnd(UUIScreenObject*, INT)
{
	if (MousePositionDelta != 0.f)
		MoveMarker(-MousePositionDelta);
	appMemzero(&MousePosition, sizeof(MousePosition));
	if (UUIInteraction* Interaction = GetCurrentUIController())
		Interaction->GetOuterUGameViewportClient()->bUIMouseCaptureOverride = FALSE;
}

void UUIScrollbar::DragScroll(UUIScrollbarMarkerButton*, INT)
{
	FVector2D Cursor;
	if (!GetScrollCursor(Cursor))
		return;
	const INT Axis = ScrollbarOrientation == UIORIENT_Horizontal ? UIORIENT_Horizontal : UIORIENT_Vertical;
	const FLOAT Previous = MousePosition.Value[Axis];
	const FVector Point = PixelToWidget(Cursor) + FVector(GPixelCenterOffset, GPixelCenterOffset, 0.f);
	MousePosition.Value[UIORIENT_Horizontal] = Point.X;
	MousePosition.Value[UIORIENT_Vertical] = Point.Y;
	MousePosition.ScaleType[UIORIENT_Horizontal] = EVALPOS_None;
	MousePosition.ScaleType[UIORIENT_Vertical] = EVALPOS_None;
	const FLOAT Near = Axis == UIORIENT_Horizontal
		? GetPositionInViewport(UIFACE_Left) : MarkerButton->RenderBounds[UIFACE_Top];
	const FLOAT Far = Axis == UIORIENT_Horizontal
		? GetPositionInViewport(UIFACE_Right) : MarkerButton->RenderBounds[UIFACE_Bottom];
	const FLOAT Change = MousePosition.Value[Axis] - Previous;
	if (Near < Previous && Previous < Far && Change != 0.f)
		MoveMarker(Change);
}

UBOOL UUIScrollbarMarkerButton::ProcessInputAxis(const FSubscribedInputEventParameters& EventParms)
{
	static const FName DragSlider(TEXT("DragSlider"));
	if (EventParms.InputAliasName != DragSlider)
		return Super::ProcessInputAxis(EventParms);

	if (__OnButtonDragged__Delegate.IsCallable(this))
	{
		struct { UUIScrollbarMarkerButton* Sender; INT PlayerIndex; } Params{this, EventParms.PlayerIndex};
		ProcessDelegate(ENGINE_OnButtonDragged, &__OnButtonDragged__Delegate, &Params);
	}
	return TRUE;
}

UBOOL UUIScrollbar::ProcessInputKey(const FSubscribedInputEventParameters& EventParms)
{
	static const FName Clicked(TEXT("Clicked"));
	if (EventParms.InputAliasName != Clicked || EventParms.EventType != IE_Pressed)
		return Super::ProcessInputKey(EventParms);

	if (__OnPressed__Delegate.IsCallable(this))
	{
		struct { UUIScreenObject* Sender; INT PlayerIndex; } Params{this, EventParms.PlayerIndex};
		ProcessDelegate(ENGINE_OnPressed, &__OnPressed__Delegate, &Params);
	}
	if (__OnClickedScrollZone__Delegate.IsCallable(this))
	{
		FVector2D Cursor;
		if (GetScrollCursor(Cursor))
		{
			const FVector Point = PixelToWidget(Cursor);
			const UBOOL bVertical = ScrollbarOrientation != UIORIENT_Horizontal;
			const FLOAT Start = DecrementButton->GetPositionInViewport(bVertical ? UIFACE_Bottom : UIFACE_Right);
			const FLOAT Position = bVertical ? Point.Y : Point.X;
			const FLOAT ZoneExtent = GetScrollZoneExtent();
			struct
			{
				UUIScrollbar* Sender;
				FLOAT PositionPercent;
				INT PlayerIndex;
			} Params{this, (Position - Start) / ZoneExtent, EventParms.PlayerIndex};
			ProcessDelegate(ENGINE_OnClickedScrollZone, &__OnClickedScrollZone__Delegate, &Params);
		}
	}
	return TRUE;
}

void UUIScrollbar::execGetMarkerButtonPosition(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetMarkerButtonPosition();
}

void UUIScrollbar::execGetScrollZoneExtent(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT_REF(ScrollZoneStart);
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetScrollZoneExtent(&ScrollZoneStart);
}

void UUIScrollbar::execGetScrollZoneWidth(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetScrollZoneWidth();
}

void UUIScrollbar::execSetMarkerSize(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(Value);
	P_FINISH;
	SetMarkerSize(Value);
}

void UUIScrollbar::execSetMarkerPosition(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(Value);
	P_FINISH;
	SetMarkerPosition(Value);
}

void UUIScrollbar::execSetNudgeSizePercent(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(Value);
	P_FINISH;
	SetNudgeSizePercent(Value);
}

void UUIScrollbar::execSetNudgeSizePixels(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(Value);
	P_FINISH;
	SetNudgeSizePixels(Value);
}

void UUIScrollbar::execEnableCornerPadding(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL(bEnable);
	P_FINISH;
	EnableCornerPadding(bEnable);
}

void UUIScrollbar::execScrollIncrement(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScreenObject, Sender);
	P_GET_INT(PlayerIndex);
	P_FINISH;
	ScrollIncrement(Sender, PlayerIndex);
}

void UUIScrollbar::execScrollDecrement(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScreenObject, Sender);
	P_GET_INT(PlayerIndex);
	P_FINISH;
	ScrollDecrement(Sender, PlayerIndex);
}

void UUIScrollbar::execDragScrollBegin(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScreenObject, Sender);
	P_GET_INT(PlayerIndex);
	P_FINISH;
	DragScrollBegin(Sender, PlayerIndex);
}

void UUIScrollbar::execDragScrollEnd(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScreenObject, Sender);
	P_GET_INT(PlayerIndex);
	P_FINISH;
	DragScrollEnd(Sender, PlayerIndex);
}

void UUIScrollbar::execDragScroll(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScrollbarMarkerButton, Sender);
	P_GET_INT(PlayerIndex);
	P_FINISH;
	DragScroll(Sender, PlayerIndex);
}


namespace
{
const Native* FindUIScrollbarNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{TEXT("intUUIScrollbarexecDragScroll"), static_cast<Native>(&UUIScrollbar::execDragScroll)},
		{TEXT("intUUIScrollbarexecDragScrollEnd"), static_cast<Native>(&UUIScrollbar::execDragScrollEnd)},
		{TEXT("intUUIScrollbarexecDragScrollBegin"), static_cast<Native>(&UUIScrollbar::execDragScrollBegin)},
		{TEXT("intUUIScrollbarexecScrollDecrement"), static_cast<Native>(&UUIScrollbar::execScrollDecrement)},
		{TEXT("intUUIScrollbarexecScrollIncrement"), static_cast<Native>(&UUIScrollbar::execScrollIncrement)},
		{TEXT("intUUIScrollbarexecEnableCornerPadding"), static_cast<Native>(&UUIScrollbar::execEnableCornerPadding)},
		{TEXT("intUUIScrollbarexecSetNudgeSizePixels"), static_cast<Native>(&UUIScrollbar::execSetNudgeSizePixels)},
		{TEXT("intUUIScrollbarexecSetNudgeSizePercent"), static_cast<Native>(&UUIScrollbar::execSetNudgeSizePercent)},
		{TEXT("intUUIScrollbarexecSetMarkerPosition"), static_cast<Native>(&UUIScrollbar::execSetMarkerPosition)},
		{TEXT("intUUIScrollbarexecSetMarkerSize"), static_cast<Native>(&UUIScrollbar::execSetMarkerSize)},
		{TEXT("intUUIScrollbarexecGetScrollZoneWidth"), static_cast<Native>(&UUIScrollbar::execGetScrollZoneWidth)},
		{TEXT("intUUIScrollbarexecGetScrollZoneExtent"), static_cast<Native>(&UUIScrollbar::execGetScrollZoneExtent)},
		{TEXT("intUUIScrollbarexecGetMarkerButtonPosition"), static_cast<Native>(&UUIScrollbar::execGetMarkerButtonPosition)},
	};
	static_assert(ARRAY_COUNT(Entries) == 13);
	for (const auto& Entry : Entries)
		if (appStrcmp(Name, Entry.Name) == 0)
			return &Entry.Function;
	return NULL;
}
}

void InitializeRetailUIScrollbarRegistrant(INT& Lookup)
{
	UUIScrollbar::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIScrollbarNative);
}

#endif

#if UE3_RETAIL_TD
namespace UE3::RetailEngine
{
UClass* StaticClassUIScrollbarButton() { return UUIScrollbarButton::StaticClass(); }
UClass* StaticClassUIScrollbarMarkerButton() { return UUIScrollbarMarkerButton::StaticClass(); }
}
#endif
