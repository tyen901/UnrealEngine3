#include "EnginePrivate.h"
#include "UIScrollFrame.h"

#if UE3_RETAIL_TD
#include "UICompDrawImage.h"
#include "UIScene.h"
#include "UnCoreNative.h"

IMPLEMENT_CLASS(UUIScrollFrame)

static_assert(sizeof(UUIScrollFrame) == 0x420);
static_assert(offsetof(UUIScrollFrame, StaticBackgroundImage) == 0x3e0);
static_assert(offsetof(UUIScrollFrame, ScrollbarHorizontal) == 0x3e4);
static_assert(offsetof(UUIScrollFrame, ScrollbarVertical) == 0x3e8);
static_assert(offsetof(UUIScrollFrame, HorizontalClientRegion) == 0x3ec);
static_assert(offsetof(UUIScrollFrame, VerticalClientRegion) == 0x3f4);
static_assert(offsetof(UUIScrollFrame, ClientRegionPosition) == 0x3fc);
static_assert(offsetof(UUIScrollFrame, FrameBounds) == 0x404);

namespace
{
constexpr FLOAT ClientPositionTolerance = 0.00001f;

FLOAT NormalizeClientDisplacement(FLOAT Displacement, FLOAT ClientSize, FLOAT VisibleSize)
{
	return ClientSize > VisibleSize && ClientSize > 0.f
		? -Clamp(Displacement, VisibleSize - ClientSize, 0.f) / ClientSize : 0.f;
}

struct FScrollClip
{
	FLOAT Left, Top, Right, Bottom;

	explicit FScrollClip(UUIScrollFrame& Frame)
	{
		Frame.GetClipRegion(Left, Top, Right, Bottom);
	}
};
}

UBOOL UUIScrollFrame::IsScrollbar(const UUIObject* Child) const
{
	return Child && (Child == ScrollbarHorizontal || Child == ScrollbarVertical);
}

void UUIScrollFrame::Initialize(UUIScene* InOwnerScene, UUIObject* InOwner)
{
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		UUIScrollbar* Child = Cast<UUIScrollbar>(Children(Index));
		if (Child && Child->GetOuter() == this)
		{
			if (Child->ScrollbarOrientation == UIORIENT_Horizontal)
			{
				ScrollbarHorizontal = Child;
			}
			else if (Child->ScrollbarOrientation == UIORIENT_Vertical)
			{
				ScrollbarVertical = Child;
			}
		}
	}

	const UUIScrollFrame* Defaults = CastChecked<UUIScrollFrame>(GetClass()->GetDefaultObject());
	auto InitializeBar = [this](UUIScrollbar*& Bar, UUIScrollbar* Template)
	{
		if (Bar && Bar->GetOuter() == this && Bar->GetArchetype() != Template)
		{
			RemoveChild(Bar);
			Bar = NULL;
		}
		if ((!Bar || Bar->GetOuter() != this) && Template)
		{
			Bar = CastChecked<UUIScrollbar>(CreateWidget(this, Template->GetClass(), Template));
		}
		if (Bar && Bar->GetOuter() == this)
		{
			Bar->__OnScrollActivity__Delegate.Object = this;
			Bar->__OnScrollActivity__Delegate.FunctionName = FName(TEXT("ScrollRegion"));
			Bar->__OnClickedScrollZone__Delegate.Object = this;
			Bar->__OnClickedScrollZone__Delegate.FunctionName = FName(TEXT("ScrollZoneClicked"));
			if (!ContainsChild(Bar, FALSE))
			{
				InsertChild(Bar, INDEX_NONE, TRUE);
			}
		}
	};
	InitializeBar(ScrollbarVertical, Defaults->ScrollbarVertical);
	InitializeBar(ScrollbarHorizontal, Defaults->ScrollbarHorizontal);
	Super::Initialize(InOwnerScene, InOwner);
}

void UUIScrollFrame::InitializeWidgetComponents()
{
	Super::InitializeWidgetComponents();
	if (StaticBackgroundImage)
	{
		TScriptInterface<IUIStyleResolver> Subscriber;
		Subscriber.SetObject(StaticBackgroundImage);
		Subscriber.SetInterface(StaticBackgroundImage);
		StyleSubscribers.AddUniqueItem(Subscriber);
	}
}

INT UUIScrollFrame::InsertChild(UUIObject* NewChild, INT InsertIndex, UBOOL bRenameExisting)
{
	if (!IsScrollbar(NewChild))
	{
		if (InsertIndex == INDEX_NONE)
		{
			InsertIndex = Children.Num();
		}
		for (INT Index = 0; Index < InsertIndex && Index < Children.Num(); ++Index)
		{
			if (IsScrollbar(Children(Index)))
			{
				InsertIndex = Index;
				break;
			}
		}
	}
	return Super::InsertChild(NewChild, InsertIndex, bRenameExisting);
}

void UUIScrollFrame::NotifyAddedChild(UUIScreenObject* WidgetOwner, UUIObject* NewChild)
{
	Super::NotifyAddedChild(WidgetOwner, NewChild);
	if (WidgetOwner == this && !IsScrollbar(NewChild))
	{
		ReapplyFormatting(FALSE);
	}
}

void UUIScrollFrame::NotifyRemovedChild(UUIScreenObject* WidgetOwner, UUIObject* OldChild,
	const TArray<UUIObject*>* ExclusionSet)
{
	Super::NotifyRemovedChild(WidgetOwner, OldChild, ExclusionSet);
	if (WidgetOwner == this && !IsScrollbar(OldChild))
	{
		ReapplyFormatting(FALSE);
	}
}

UBOOL UUIScrollFrame::IsFrameResolved() const
{
	for (BYTE bResolved : DockTargets.bResolved)
	{
		if (!bResolved)
		{
			return FALSE;
		}
	}
	return TRUE;
}

void UUIScrollFrame::ReapplyFormatting(UBOOL bImmediately)
{
	bRecalculateClientRegion = TRUE;
	if (bImmediately)
	{
		UpdateClientRegion();
		RefreshScrollbars(TRUE);
	}
	else
	{
		RequestSceneUpdate(FALSE, TRUE, FALSE, FALSE);
	}
}

void UUIScrollFrame::RefreshScrollbars(UBOOL bImmediately)
{
	bRefreshScrollbars = TRUE;
	if (bImmediately && IsFrameResolved())
	{
		UpdateScrollbars();
	}
}

void UUIScrollFrame::ResolveFacePosition(EUIWidgetFace Face)
{
	if (bRecalculateClientRegion && !DockTargets.bResolved[UIFACE_Left]
		&& !DockTargets.bResolved[UIFACE_Top] && !DockTargets.bResolved[UIFACE_Right]
		&& !DockTargets.bResolved[UIFACE_Bottom])
	{
		UpdateClientRegion();
	}
	Super::ResolveFacePosition(Face);
	if (bRefreshScrollbars && IsFrameResolved())
	{
		UpdateScrollbars();
	}
}

void UUIScrollFrame::GetClipRegion(FLOAT& MinX, FLOAT& MinY, FLOAT& MaxX, FLOAT& MaxY)
{
	GetPositionExtents(MinX, MaxX, MinY, MaxY, FALSE);
	if (ScrollbarVertical && !ScrollbarVertical->bHidden)
	{
		MaxX -= ScrollbarVertical->GetScrollZoneWidth();
	}
	if (ScrollbarHorizontal && !ScrollbarHorizontal->bHidden)
	{
		MaxY -= ScrollbarHorizontal->GetScrollZoneWidth();
	}
}

FLOAT UUIScrollFrame::GetClientRegionSize(EUIOrientation Orientation)
{
	switch (Orientation)
	{
	case UIORIENT_Horizontal: return HorizontalClientRegion.GetValue(this);
	case UIORIENT_Vertical: return VerticalClientRegion.GetValue(this);
	default: return 0.f;
	}
}

FVector2D UUIScrollFrame::GetClientRegionSizeVector()
{
	return FVector2D(GetClientRegionSize(UIORIENT_Horizontal), GetClientRegionSize(UIORIENT_Vertical));
}

FLOAT UUIScrollFrame::GetVisibleRegionPercentage(EUIOrientation Orientation)
{
	if (Orientation >= UIORIENT_MAX)
	{
		return 0.f;
	}
	const FScrollClip Clip(*this);
	const FLOAT VisibleSize = Orientation == UIORIENT_Horizontal ? Clip.Right - Clip.Left : Clip.Bottom - Clip.Top;
	const FLOAT ClientSize = GetClientRegionSize(Orientation);
	return ClientSize > 0.f ? Clamp(VisibleSize / ClientSize, 0.f, 1.f) : 0.f;
}

FLOAT UUIScrollFrame::GetClientRegionPosition(EUIOrientation Orientation)
{
	switch (Orientation)
	{
	case UIORIENT_Horizontal:
		return GetPosition(UIFACE_Left, EVALPOS_PixelViewport, FALSE, FALSE)
			- ClientRegionPosition.X * GetClientRegionSize(Orientation);
	case UIORIENT_Vertical:
		return GetPosition(UIFACE_Top, EVALPOS_PixelViewport, FALSE, FALSE)
			- ClientRegionPosition.Y * GetClientRegionSize(Orientation);
	default: return 0.f;
	}
}

FVector2D UUIScrollFrame::GetClientRegionPositionVector()
{
	return FVector2D(GetClientRegionPosition(UIORIENT_Horizontal), GetClientRegionPosition(UIORIENT_Vertical));
}

UBOOL UUIScrollFrame::SetClientRegionPosition(EUIOrientation Orientation, FLOAT NewPosition)
{
	if (Orientation >= UIORIENT_MAX)
	{
		return FALSE;
	}
	const FScrollClip Clip(*this);
	const UBOOL bHorizontal = Orientation == UIORIENT_Horizontal;
	const FLOAT Near = bHorizontal ? Clip.Left : Clip.Top;
	const FLOAT Far = bHorizontal ? Clip.Right : Clip.Bottom;
	const FLOAT NewFraction = NormalizeClientDisplacement(NewPosition - Near,
		GetClientRegionSize(Orientation), Far - Near);
	FLOAT& Fraction = bHorizontal ? ClientRegionPosition.X : ClientRegionPosition.Y;
	if (Abs(NewFraction - Fraction) <= ClientPositionTolerance)
	{
		return FALSE;
	}
	Fraction = NewFraction;
	RefreshScrollbars(TRUE);
	return TRUE;
}

UBOOL UUIScrollFrame::SetClientRegionPositionVector(const FVector2D& NewPosition)
{
	const FScrollClip Clip(*this);
	const FVector2D Size = GetClientRegionSizeVector();
	const FVector2D Fraction(
		NormalizeClientDisplacement(NewPosition.X, Size.X, Clip.Right - Clip.Left),
		NormalizeClientDisplacement(NewPosition.Y, Size.Y, Clip.Bottom - Clip.Top));
	if (Abs(Fraction.X - ClientRegionPosition.X) <= ClientPositionTolerance
		&& Abs(Fraction.Y - ClientRegionPosition.Y) <= ClientPositionTolerance)
	{
		return FALSE;
	}
	ClientRegionPosition = Fraction;
	RefreshScrollbars(TRUE);
	return TRUE;
}

UBOOL UUIScrollFrame::ScrollRegion(UUIScrollbar* Sender, FLOAT PositionChange, UBOOL bPositionMaxed)
{
	if (!IsScrollbar(Sender))
	{
		return FALSE;
	}
	const UBOOL bHorizontal = Sender == ScrollbarHorizontal;
	FLOAT& Fraction = bHorizontal ? ClientRegionPosition.X : ClientRegionPosition.Y;
	if (bPositionMaxed)
	{
		const EUIOrientation Axis = bHorizontal ? UIORIENT_Horizontal : UIORIENT_Vertical;
		Fraction = PositionChange >= 0.f ? 1.f - GetVisibleRegionPercentage(Axis) : 0.f;
	}
	else
	{
		const FLOAT Zone = Sender->GetScrollZoneExtent();
		const FLOAT Delta = Zone > 0.f ? PositionChange * Sender->NudgeValue / Zone : 0.f;
		Fraction = Clamp(Fraction + Delta, 0.f, 1.f);
	}
	return TRUE;
}

FVector UUIScrollFrame::GetChildScrollOffset(const UUIObject* Child)
{
	if (IsScrollbar(Child))
	{
		return FVector(0.f, 0.f, 0.f);
	}
	const FVector2D Size = GetClientRegionSizeVector();
	return FVector(-Size.X * ClientRegionPosition.X, -Size.Y * ClientRegionPosition.Y, 0.f);
}

void UUIScrollFrame::UpdateClientRegion()
{
	const FVector2D PreviousSize = GetClientRegionSizeVector();
	const FVector Offset(-PreviousSize.X * ClientRegionPosition.X, -PreviousSize.Y * ClientRegionPosition.Y, 0.f);
	GetPositionExtents(FrameBounds[UIFACE_Left], FrameBounds[UIFACE_Right],
		FrameBounds[UIFACE_Top], FrameBounds[UIFACE_Bottom], FALSE);

	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		UUIObject* Child = Children(Index);
		if (IsScrollbar(Child))
		{
			continue;
		}

		FLOAT Left, Right, Top, Bottom;
		Child->GetPositionExtents(Left, Right, Top, Bottom, FALSE);
		FrameBounds[UIFACE_Left] = Min(FrameBounds[UIFACE_Left], Left);
		FrameBounds[UIFACE_Top] = Min(FrameBounds[UIFACE_Top], Top);
		FrameBounds[UIFACE_Right] = Max(FrameBounds[UIFACE_Right], Right);
		FrameBounds[UIFACE_Bottom] = Max(FrameBounds[UIFACE_Bottom], Bottom);
	}

	HorizontalClientRegion = {FrameBounds[UIFACE_Right] - FrameBounds[UIFACE_Left],
		UIEXTENTEVAL_Pixels, UIORIENT_Horizontal};
	VerticalClientRegion = {FrameBounds[UIFACE_Bottom] - FrameBounds[UIFACE_Top],
		UIEXTENTEVAL_Pixels, UIORIENT_Vertical};
	ClientRegionPosition.X = HorizontalClientRegion.Value > 0.f ? -Offset.X / HorizontalClientRegion.Value : 0.f;
	ClientRegionPosition.Y = VerticalClientRegion.Value > 0.f ? -Offset.Y / VerticalClientRegion.Value : 0.f;
	bRecalculateClientRegion = FALSE;
	bRefreshScrollbars = TRUE;
}

void UUIScrollFrame::UpdateScrollbars()
{
	bRefreshScrollbars = FALSE;
	const FVector2D Size = GetClientRegionSizeVector();
	const FLOAT Width = GetBounds(UIORIENT_Horizontal, EVALPOS_PixelViewport, FALSE);
	const FLOAT Height = GetBounds(UIORIENT_Vertical, EVALPOS_PixelViewport, FALSE);
	UBOOL bHorizontal = ScrollbarHorizontal && Size.X > Width;
	UBOOL bVertical = ScrollbarVertical && Size.Y > Height;
	if (bVertical && ScrollbarHorizontal)
	{
		bHorizontal = Size.X > Width - ScrollbarVertical->GetScrollZoneWidth();
	}
	if (bHorizontal && ScrollbarVertical)
	{
		bVertical = Size.Y > Height - ScrollbarHorizontal->GetScrollZoneWidth();
	}

	auto RefreshScrollbar = [this](UUIScrollbar* Bar, EUIOrientation Axis, UBOOL bPadCorner, FLOAT& Fraction)
	{
		if (!Bar)
		{
			return;
		}
		Bar->EnableCornerPadding(bPadCorner);
		if (Bar->bHidden)
		{
			Fraction = 0.f;
			return;
		}
		const FLOAT MarkerSize = GetVisibleRegionPercentage(Axis);
		const FLOAT TravelFraction = 1.f - MarkerSize;
		Fraction = Clamp(Fraction, 0.f, TravelFraction);
		Bar->SetMarkerSize(MarkerSize);
		Bar->SetMarkerPosition(TravelFraction > 0.f ? Fraction / TravelFraction : 0.f);
	};
	// Set both visibilities before either marker measures the shared clip.
	if (ScrollbarHorizontal)
	{
		ScrollbarHorizontal->AnimSetVisibility(bHorizontal);
	}
	if (ScrollbarVertical)
	{
		ScrollbarVertical->AnimSetVisibility(bVertical);
	}
	RefreshScrollbar(ScrollbarHorizontal, UIORIENT_Horizontal, bVertical, ClientRegionPosition.X);
	RefreshScrollbar(ScrollbarVertical, UIORIENT_Vertical, bHorizontal, ClientRegionPosition.Y);
}

void UUIScrollFrame::Render_Widget(FCanvas* Canvas)
{
	if (StaticBackgroundImage)
	{
		FRenderParameters Parameters{};
		Parameters.DrawX = RenderBounds[UIFACE_Left];
		Parameters.DrawY = RenderBounds[UIFACE_Top];
		Parameters.DrawXL = RenderBounds[UIFACE_Right] - Parameters.DrawX;
		Parameters.DrawYL = RenderBounds[UIFACE_Bottom] - Parameters.DrawY;
		Parameters.Scaling = FVector2D(1.f, 1.f);
		Parameters.TextAlignment[UIORIENT_Horizontal] = UIALIGN_Default;
		Parameters.TextAlignment[UIORIENT_Vertical] = UIALIGN_Default;
		Parameters.ImageExtent = FVector2D(0.f, 0.f);
		Parameters.DrawCoords = FTextureCoordinates(0.f, 0.f, 0.f, 0.f);
		Parameters.SpacingAdjust = FVector2D(0.f, 0.f);
		Parameters.ViewportHeight = GetViewportHeight();
		StaticBackgroundImage->RenderComponent(Canvas, Parameters);
	}
}

void UUIScrollFrame::Render_Children(FCanvas* Canvas)
{
	if (bRecalculateClientRegion)
	{
		UpdateClientRegion();
	}
	if (bRefreshScrollbars)
	{
		UpdateScrollbars();
	}

	FScrollClip Clip(*this);
	const FMatrix ToFrame = GetRenderTransform().Inverse();
	const UUIObject* Branch = this;
	for (UUIObject* Parent = Owner; Parent; Branch = Parent, Parent = Parent->Owner)
	{
		UUIScrollFrame* Frame = Cast<UUIScrollFrame>(Parent);
		if (Frame && !Frame->IsScrollbar(Branch))
		{
			const FScrollClip ParentClip(*Frame);
			const FMatrix ParentToFrame = Frame->GetRenderTransform() * ToFrame;
			FLOAT Left = FLT_MAX, Top = FLT_MAX, Right = -FLT_MAX, Bottom = -FLT_MAX;
			const FVector Corners[] = {
				FVector(ParentClip.Left, ParentClip.Top, 0.f),
				FVector(ParentClip.Right, ParentClip.Top, 0.f),
				FVector(ParentClip.Left, ParentClip.Bottom, 0.f),
				FVector(ParentClip.Right, ParentClip.Bottom, 0.f)
			};
			for (const FVector& Corner : Corners)
			{
				const FVector Point = ParentToFrame.TransformFVector(Corner);
				Left = Min(Left, Point.X);
				Top = Min(Top, Point.Y);
				Right = Max(Right, Point.X);
				Bottom = Max(Bottom, Point.Y);
			}
			Clip.Left = Max(Clip.Left, Left);
			Clip.Top = Max(Clip.Top, Top);
			Clip.Right = Min(Clip.Right, Right);
			Clip.Bottom = Min(Clip.Bottom, Bottom);
		}
	}

	UUIScene* Scene = GetScene();
	auto Render = [this, Canvas, Scene](UUIObject& Child)
	{
		Scene->RenderStack.AddItem(&Child);
		Canvas->PushRelativeTransform(Child.GetLocalRenderTransform());
		Canvas->PushDepthSortKey(appCeil(Child.ZDepth));
		Render_Child(Canvas, Child);
		Canvas->PopDepthSortKey();
		Canvas->PopTransform();
	};
	if (Clip.Right > Clip.Left && Clip.Bottom > Clip.Top)
	{
		TArray<UUIObject*> Content(Children);
		for (INT Player = 0; Player < FocusControls.Num(); ++Player)
		{
			UUIObject* Focused = FocusControls(Player).FocusedControl;
			const INT Index = Focused ? Content.FindItemIndex(Focused) : INDEX_NONE;
			if (Index != INDEX_NONE)
			{
				Content.Remove(Index);
				Content.AddItem(Focused);
			}
		}
		Canvas->PushMaskRegion(Clip.Left, Clip.Top, Clip.Right - Clip.Left, Clip.Bottom - Clip.Top);
		Canvas->PushRelativeTransform(FTranslationMatrix(GetChildScrollOffset(NULL)));
		for (INT Index = 0; Index < Content.Num(); ++Index)
		{
			UUIObject* Child = Content(Index);
			if (!Child->bHidden && !IsScrollbar(Child))
			{
				Render(*Child);
			}
		}
		Canvas->PopTransform();
		Canvas->PopMaskRegion();
	}
	if (ScrollbarHorizontal && !ScrollbarHorizontal->bHidden)
	{
		Render(*ScrollbarHorizontal);
	}
	if (ScrollbarVertical && !ScrollbarVertical->bHidden)
	{
		Render(*ScrollbarVertical);
	}
}

UBOOL UUIScrollFrame::ProcessInputKey(const FSubscribedInputEventParameters& Event)
{
	static const FName ScrollUp(TEXT("ScrollUp")), ScrollDown(TEXT("ScrollDown"));
	static const FName ScrollLeft(TEXT("ScrollLeft")), ScrollRight(TEXT("ScrollRight"));
	static const FName ScrollTop(TEXT("ScrollTop")), ScrollBottom(TEXT("ScrollBottom"));
	static const FName PageUp(TEXT("PageUp")), PageDown(TEXT("PageDown"));
	const FName Alias = Event.InputAliasName;
	UUIScrollbar* Bar;
	if (Alias == ScrollLeft || Alias == ScrollRight)
	{
		Bar = ScrollbarHorizontal;
	}
	else if (Alias == ScrollUp || Alias == ScrollDown || Alias == ScrollTop || Alias == ScrollBottom
		|| Alias == PageUp || Alias == PageDown)
	{
		Bar = ScrollbarVertical;
	}
	else
	{
		return Super::ProcessInputKey(Event);
	}

	if (Bar && (Event.EventType == IE_Pressed || Event.EventType == IE_Repeat || Event.EventType == IE_DoubleClick))
	{
		if (Alias == ScrollTop || Alias == ScrollBottom)
		{
			const FScrollClip Clip(*this);
			SetClientRegionPosition(UIORIENT_Vertical, Alias == ScrollTop ? 0.f : Clip.Bottom);
		}
		else if (Alias == PageUp || Alias == PageDown)
		{
			struct FScrollZoneClick
			{
				UUIScrollbar* Sender;
				FLOAT PositionPerc;
				INT PlayerIndex;
			};
			FScrollZoneClick Params = { Bar, Bar->MarkerPosPercent + (Alias == PageDown ? 1.f : -1.f),
				Event.PlayerIndex };
			ProcessEvent(FindFunctionChecked(FName(TEXT("ScrollZoneClicked"))), &Params);
		}
		else if (Alias == ScrollRight || Alias == ScrollDown)
		{
			Bar->ScrollIncrement(Bar, Event.PlayerIndex);
		}
		else
		{
			Bar->ScrollDecrement(Bar, Event.PlayerIndex);
		}
	}
	return TRUE;
}

void UUIScrollFrame::execGetVisibleRegionPercentage(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE(Orientation);
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetVisibleRegionPercentage(static_cast<EUIOrientation>(Orientation));
}

void UUIScrollFrame::execGetClipRegion(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT_REF(MinX);
	P_GET_FLOAT_REF(MinY);
	P_GET_FLOAT_REF(MaxX);
	P_GET_FLOAT_REF(MaxY);
	P_FINISH;
	GetClipRegion(MinX, MinY, MaxX, MaxY);
}

void UUIScrollFrame::execGetClientRegionSizeVector(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<FVector2D*>(Result) = GetClientRegionSizeVector();
}

void UUIScrollFrame::execGetClientRegionPositionVector(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<FVector2D*>(Result) = GetClientRegionPositionVector();
}

void UUIScrollFrame::execGetClientRegionSize(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE(Orientation);
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetClientRegionSize(static_cast<EUIOrientation>(Orientation));
}

void UUIScrollFrame::execGetClientRegionPosition(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE(Orientation);
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetClientRegionPosition(static_cast<EUIOrientation>(Orientation));
}

void UUIScrollFrame::execSetClientRegionPositionVector(FFrame& Stack, RESULT_DECL)
{
	P_GET_STRUCT(FVector2D, NewPosition);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetClientRegionPositionVector(NewPosition);
}

void UUIScrollFrame::execSetClientRegionPosition(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE(Orientation);
	P_GET_FLOAT(NewPosition);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetClientRegionPosition(static_cast<EUIOrientation>(Orientation), NewPosition);
}

void UUIScrollFrame::execScrollRegion(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScrollbar, Sender);
	P_GET_FLOAT(PositionChange);
	P_GET_UBOOL_OPTX(bPositionMaxed, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = ScrollRegion(Sender, PositionChange, bPositionMaxed);
}

void UUIScrollFrame::execReapplyFormatting(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bImmediately, FALSE);
	P_FINISH;
	ReapplyFormatting(bImmediately);
}

void UUIScrollFrame::execRefreshScrollbars(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bImmediately, FALSE);
	P_FINISH;
	RefreshScrollbars(bImmediately);
}

namespace
{
const Native* FindScrollFrameNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUIScrollFrameexecGetVisibleRegionPercentage"), static_cast<Native>(&UUIScrollFrame::execGetVisibleRegionPercentage) },
		{ TEXT("intUUIScrollFrameexecGetClipRegion"), static_cast<Native>(&UUIScrollFrame::execGetClipRegion) },
		{ TEXT("intUUIScrollFrameexecGetClientRegionSizeVector"), static_cast<Native>(&UUIScrollFrame::execGetClientRegionSizeVector) },
		{ TEXT("intUUIScrollFrameexecGetClientRegionPositionVector"), static_cast<Native>(&UUIScrollFrame::execGetClientRegionPositionVector) },
		{ TEXT("intUUIScrollFrameexecGetClientRegionSize"), static_cast<Native>(&UUIScrollFrame::execGetClientRegionSize) },
		{ TEXT("intUUIScrollFrameexecGetClientRegionPosition"), static_cast<Native>(&UUIScrollFrame::execGetClientRegionPosition) },
		{ TEXT("intUUIScrollFrameexecSetClientRegionPositionVector"), static_cast<Native>(&UUIScrollFrame::execSetClientRegionPositionVector) },
		{ TEXT("intUUIScrollFrameexecSetClientRegionPosition"), static_cast<Native>(&UUIScrollFrame::execSetClientRegionPosition) },
		{ TEXT("intUUIScrollFrameexecScrollRegion"), static_cast<Native>(&UUIScrollFrame::execScrollRegion) },
		{ TEXT("intUUIScrollFrameexecReapplyFormatting"), static_cast<Native>(&UUIScrollFrame::execReapplyFormatting) },
		{ TEXT("intUUIScrollFrameexecRefreshScrollbars"), static_cast<Native>(&UUIScrollFrame::execRefreshScrollbars) },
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

void InitializeRetailUIScrollFrameRegistrant(INT& Lookup)
{
	UUIScrollFrame::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindScrollFrameNative);
}

#endif
