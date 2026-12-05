#include "EnginePrivate.h"
#include "UIFrameBox.h"
#include "UITexture.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIFrameBox)

static_assert(sizeof(UUIFrameBox) == 0x440);
static_assert(offsetof(UUIFrameBox, BackgroundImageComponent) == 0x3e0);
static_assert(offsetof(UUIFrameBox, BackgroundCornerSizes) == 0x404);

void UUIFrameBox::InitializeWidgetComponents()
{
	for (UUIComp_DrawImage* Component : BackgroundImageComponent)
	{
		if (Component)
		{
			TScriptInterface<IUIStyleResolver> Resolver;
			Resolver.SetObject(Component);
			Resolver.SetInterface(Component);
			StyleSubscribers.AddUniqueItem(Resolver);
		}
	}
}

void UUIFrameBox::SetBackgroundImage(EFrameBoxImage ImageToSet, USurface* NewImage)
{
	if (UUIComp_DrawImage* Component = BackgroundImageComponent[ImageToSet])
	{
		Component->SetImage(NewImage);
	}
}

void UUIFrameBox::Render_Widget(FCanvas* Canvas)
{
	const FLOAT Left = RenderBounds[UIFACE_Left];
	const FLOAT Top = RenderBounds[UIFACE_Top];
	const FLOAT Right = RenderBounds[UIFACE_Right];
	const FLOAT Bottom = RenderBounds[UIFACE_Bottom];
	const FLOAT Width = Right - Left;
	const FLOAT Height = Bottom - Top;
	const FCornerSizes& S = BackgroundCornerSizes;

	FRenderParameters Parameters{};
	Parameters.Scaling = FVector2D(1.f, 1.f);
	Parameters.TextAlignment[UIORIENT_Horizontal] = UIALIGN_Default;
	Parameters.TextAlignment[UIORIENT_Vertical] = UIALIGN_Default;
	Parameters.ImageExtent = FVector2D(0.f, 0.f);
	Parameters.DrawCoords = FTextureCoordinates(0.f, 0.f, 0.f, 0.f);
	Parameters.SpacingAdjust = FVector2D(0.f, 0.f);
	Parameters.ForcedColor = FLinearColor(0.f, 0.f, 0.f, 0.f);
	Parameters.ViewportHeight = GetViewportHeight();
	const auto Draw = [&](EFrameBoxImage Image, FLOAT X, FLOAT Y, FLOAT W, FLOAT H)
	{
		Parameters.DrawX = X;
		Parameters.DrawY = Y;
		Parameters.DrawXL = W;
		Parameters.DrawYL = H;
		BackgroundImageComponent[Image]->RenderComponent(Canvas, Parameters);
	};

	Draw(FBI_TopLeft, Left, Top, S.TopLeft[0], S.TopLeft[1]);
	Draw(FBI_Top, Left + S.TopLeft[0], Top, Width - (S.TopLeft[0] + S.TopRight[0]), S.TopHeight);
	Draw(FBI_TopRight, Left + (Width - S.TopRight[0]), Top, S.TopRight[0], S.TopRight[1]);
	Draw(FBI_CenterLeft, Left, Top + S.TopLeft[1], S.CenterLeftWidth, Height - (S.TopLeft[1] + S.BottomLeft[1]));
	Draw(FBI_Center, Left + S.CenterLeftWidth, Top + S.TopHeight,
		Width - (S.CenterLeftWidth + S.CenterRightWidth), Height - (S.TopHeight + S.BottomHeight));
	Draw(FBI_CenterRight, Left + (Width - S.CenterRightWidth), Top + S.TopRight[1],
		S.CenterRightWidth, Height - (S.TopRight[1] + S.BottomRight[1]));
	Draw(FBI_BottomLeft, Left, Top + (Height - S.BottomLeft[1]), S.BottomLeft[0], S.BottomLeft[1]);
	Draw(FBI_Bottom, Left + S.BottomLeft[0], Top + (Height - S.BottomHeight),
		Width - (S.BottomLeft[0] + S.BottomRight[0]), S.BottomHeight);
	Draw(FBI_BottomRight, Left + (Width - S.BottomRight[0]), Top + (Height - S.BottomRight[1]),
		S.BottomRight[0], S.BottomRight[1]);
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIFrameBox() { return UUIFrameBox::StaticClass(); }
}
#endif
