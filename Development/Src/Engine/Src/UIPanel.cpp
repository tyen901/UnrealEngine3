#include "EnginePrivate.h"
#include "UIPanel.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIPanel);

static_assert(sizeof(UUIPanel) == 0x3f0);
static_assert(offsetof(UUIPanel, BackgroundImageComponent) == 0x3e0);

namespace
{
TScriptInterface<IUIStyleResolver> BackgroundResolver(UUIComp_DrawImage* Component)
{
	TScriptInterface<IUIStyleResolver> Resolver;
	Resolver.SetObject(Component);
	Resolver.SetInterface(Component);
	return Resolver;
}
}

void UUIPanel::InitializeWidgetComponents()
{
	if (BackgroundImageComponent)
		StyleSubscribers.AddUniqueItem(BackgroundResolver(BackgroundImageComponent));
}

void UUIPanel::Render_Widget(FCanvas* Canvas)
{
	if (BackgroundImageComponent)
		BackgroundImageComponent->RenderWidgetImage(*this, Canvas);
}

void UUIPanel::Render_Children(FCanvas* Canvas)
{
	if (bEnforceClipping)
	{
		// The original passes the far-face coordinates as canvas extents.
		Canvas->ReplaceMaskRegion(RenderBounds[UIFACE_Left], RenderBounds[UIFACE_Top],
			RenderBounds[UIFACE_Right], RenderBounds[UIFACE_Bottom]);
	}
	Super::Render_Children(Canvas);
	if (bEnforceClipping)
		Canvas->PopMaskRegion();
}

#if WITH_EDITOR
namespace
{
UBOOL IsBackgroundEdit(const FEditPropertyChain& Chain)
{
	const auto* Member = Chain.GetActiveMemberNode();
	return Member && Member->GetValue() && Member->GetValue()->GetFName() == FName(TEXT("BackgroundImageComponent"));
}

UBOOL IsReplacingBackground(const FEditPropertyChain& Chain)
{
	return Chain.GetTail() && Chain.GetTail()->GetValue() == Chain.GetActiveMemberNode()->GetValue();
}

FName EditedProperty(const FEditPropertyChain& Chain)
{
	const auto* Tail = Chain.GetTail();
	return Tail && Tail->GetValue() ? Tail->GetValue()->GetFName() : NAME_None;
}
}

void UUIPanel::PreEditChange(FEditPropertyChain& Chain)
{
	Super::PreEditChange(Chain);
	if (BackgroundImageComponent && IsBackgroundEdit(Chain)
		&& IsReplacingBackground(Chain))
	{
		StyleSubscribers.RemoveItem(BackgroundResolver(BackgroundImageComponent));
	}
}

void UUIPanel::PostEditChangeChainProperty(FPropertyChangedChainEvent& Event)
{
	FEditPropertyChain& Chain = Event.PropertyChain;
	if (BackgroundImageComponent && IsBackgroundEdit(Chain))
	{
		if (IsReplacingBackground(Chain))
		{
			const UUIPanel* Template = Cast<UUIPanel>(GetArchetype());
			BackgroundImageComponent->StyleResolverTag = Template && Template->BackgroundImageComponent
				? Template->BackgroundImageComponent->StyleResolverTag
				: FName(TEXT("Panel Background Style"));
			StyleSubscribers.AddUniqueItem(BackgroundResolver(BackgroundImageComponent));
			BackgroundImageComponent->RefreshImageStyle();
		}
		else if (EditedProperty(Chain) == FName(TEXT("ImageRef")))
		{
			BackgroundImageComponent->RefreshImageStyle();
		}
	}
	Super::PostEditChangeChainProperty(Event);
}
#endif

namespace UE3::RetailEngine
{
UClass* StaticClassUIPanel() { return UUIPanel::StaticClass(); }
}
#endif
