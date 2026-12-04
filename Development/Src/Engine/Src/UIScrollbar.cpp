#include "EnginePrivate.h"
#include "UICompDrawImage.h"
#include "UIScrollbar.h"
#include "UIState.h"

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

IMPLEMENT_CLASS(UUIButton)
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

void UUIButton::InitializeWidgetComponents()
{
	AddBackgroundStyleSubscriber(*this, BackgroundImageComponent);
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

	IncrementButton->InitializeWidgetComponents();
	DecrementButton->InitializeWidgetComponents();
	MarkerButton->InitializeWidgetComponents();

	Super::Initialize(InOwnerScene, InOwner);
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

#endif
