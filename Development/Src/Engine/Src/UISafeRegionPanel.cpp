#include "EnginePrivate.h"
#include "UISafeRegionPanel.h"
#include "UIScene.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUISafeRegionPanel)

static_assert(sizeof(UUISafeRegionPanel) == 0x400);
static_assert(offsetof(UUISafeRegionPanel, RegionType) == 0x3e0);
static_assert(offsetof(UUISafeRegionPanel, RegionPercentages) == 0x3e4);

void UUISafeRegionPanel::ResolveFacePosition(EUIWidgetFace Face)
{
	if (!DockTargets.bResolved[UIFACE_Left] && !DockTargets.bResolved[UIFACE_Top]
		&& !DockTargets.bResolved[UIFACE_Right] && !DockTargets.bResolved[UIFACE_Bottom])
	{
		UpdateSafeRegionBounds();
	}
	Super::ResolveFacePosition(Face);
}

void UUISafeRegionPanel::UpdateSafeRegionBounds()
{
	FVector2D ViewportSize;
	if (!OwnerScene || !OwnerScene->GetViewportSize(ViewportSize))
	{
		return;
	}

	constexpr FLOAT Aspect4x3 = 1.333333f;
	constexpr FLOAT InvAspect4x3 = 1.f / Aspect4x3;
	constexpr FLOAT Aspect16x9 = 1.777778f;
	constexpr FLOAT InvAspect16x9 = 1.f / Aspect16x9;
	constexpr FLOAT AspectTolerance = 1.e-5f;
	const FLOAT ViewportAspect = ViewportSize.Y != 0.f ? ViewportSize.X / ViewportSize.Y : Aspect4x3;
	const UBOOL bIs4x3 = Abs(ViewportAspect - Aspect4x3) < AspectTolerance;
	const ESafeRegionType EffectiveRegion = bUseFullRegionIn4x3 && (bForce4x3AspectRatio || bIs4x3)
		? ESRT_FullRegion : RegionType;
	const FLOAT Fraction = RegionPercentages(EffectiveRegion);

	FLOAT Width;
	FLOAT Height;
	if (bForce4x3AspectRatio && !bIs4x3)
	{
		if (ViewportAspect > Aspect4x3)
		{
			Height = ViewportSize.Y * Fraction;
			Width = Height * Aspect4x3;
		}
		else
		{
			Width = ViewportSize.X * Fraction;
			Height = Width * InvAspect4x3;
		}
	}
	else if (!bForce4x3AspectRatio && bForce16x9AspectRatio
		&& Abs(ViewportAspect - Aspect16x9) > AspectTolerance)
	{
		if (ViewportAspect > Aspect16x9)
		{
			Height = ViewportSize.Y * Fraction;
			Width = Height * Aspect16x9;
		}
		else
		{
			Width = ViewportSize.X * Fraction;
			Height = Width * InvAspect16x9;
		}
	}
	else
	{
		Width = ViewportSize.X * Fraction;
		Height = ViewportSize.Y * Fraction;
	}

	const FLOAT Left = ViewportSize.X * 0.5f - Width * 0.5f;
	const FLOAT Top = ViewportSize.Y * 0.5f - Height * 0.5f;
	SetPositionFromScale(UIFACE_Left, Left, EVALPOS_PixelViewport);
	SetPositionFromScale(UIFACE_Top, Top, EVALPOS_PixelViewport);
	SetPositionFromScale(UIFACE_Right, Left + Width, EVALPOS_PixelViewport);
	SetPositionFromScale(UIFACE_Bottom, Top + Height, EVALPOS_PixelViewport);
}

#if WITH_EDITOR
void UUISafeRegionPanel::PostEditChangeChainProperty(FPropertyChangedChainEvent& Event)
{
	const auto* Top = Event.PropertyChain.GetHead();
	if (Top && Top->GetValue())
	{
		const FName PropertyName = Top->GetValue()->GetFName();
		if (PropertyName == FName(TEXT("RegionType")) || PropertyName == FName(TEXT("RegionPercentages"))
			|| PropertyName == FName(TEXT("bForce4x3AspectRatio")) || PropertyName == FName(TEXT("bUseFullRegionIn4x3"))
			|| PropertyName == FName(TEXT("bForce16x9AspectRatio")))
		{
			NotifyPositionChanged();
		}
	}
	Super::PostEditChangeChainProperty(Event);
}
#endif

namespace UE3::RetailEngine
{
UClass* StaticClassUISafeRegionPanel() { return UUISafeRegionPanel::StaticClass(); }
}
#endif
