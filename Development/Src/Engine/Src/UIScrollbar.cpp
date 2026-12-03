#include "EnginePrivate.h"
#include "UICompDrawImage.h"
#include "UIScrollbar.h"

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

#endif
