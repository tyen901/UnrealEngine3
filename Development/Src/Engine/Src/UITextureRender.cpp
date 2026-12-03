#include "EnginePrivate.h"
#include "UITexture.h"
#include "EngineUIPrivateClasses.h"

#if UE3_RETAIL_TD

static_assert(sizeof(FRenderParameters) == 0x58);
static_assert(offsetof(FRenderParameters, DrawCoords) == 0x28);
static_assert(offsetof(FRenderParameters, ViewportHeight) == 0x40);
static_assert(offsetof(FRenderParameters, ForcedColor) == 0x48);
static_assert(offsetof(UUITexture, ImageTexture) == 0xc8);
static_assert(offsetof(UUITexture, ImageStyleData) + offsetof(FUICombinedStyleData, FallbackImage) == 0x70);

namespace
{
const DOUBLE ImageCoordinateTolerance = 0.0001;

enum EImageAdjustment
{
	AdjustNone,
	AdjustNormal,
	AdjustJustified,
	AdjustBound,
	AdjustStretch
};

enum EImageAlignment
{
	AlignNear,
	AlignCenter,
	AlignFar
};

FLOAT GetAlignmentOffset(BYTE Alignment, FLOAT Difference)
{
	if (Alignment == AlignCenter)
	{
		return Difference * 0.5f;
	}
	return Alignment == AlignFar ? Difference : 0.f;
}

void AdjustImageAxis(USurface& Surface, const FUICombinedStyleData& Style,
	const FRenderParameters& Input, FRenderParameters& Draw, UBOOL bVertical)
{
	FLOAT ImageSize = bVertical ? Input.ImageExtent.Y : Input.ImageExtent.X;
	if (!(ImageSize > 0.f))
	{
		ImageSize = bVertical ? Surface.GetSurfaceHeight() : Surface.GetSurfaceWidth();
	}

	const BYTE Axis = bVertical ? 1 : 0;
	const FUIImageAdjustmentData& Adjustment = Style.AdjustmentType[Axis];
	const FLOAT Bounds = bVertical ? Input.DrawYL : Input.DrawXL;
	FLOAT& DrawPosition = bVertical ? Draw.DrawY : Draw.DrawX;
	FLOAT& DrawExtent = bVertical ? Draw.DrawYL : Draw.DrawXL;
	FLOAT& TexturePosition = bVertical ? Draw.DrawCoords.V : Draw.DrawCoords.U;
	FLOAT& TextureExtent = bVertical ? Draw.DrawCoords.VL : Draw.DrawCoords.UL;
	if (TextureExtent == 0.f)
	{
		TextureExtent = ImageSize;
	}

	switch (Adjustment.AdjustmentType)
	{
	case AdjustNone:
	{
		const FLOAT Difference = Abs(ImageSize - Bounds);
		if (ImageSize > Bounds)
		{
			TextureExtent *= Bounds / ImageSize;
			TexturePosition += GetAlignmentOffset(Adjustment.Alignment, Difference);
		}
		else
		{
			DrawExtent = ImageSize;
			DrawPosition += GetAlignmentOffset(Adjustment.Alignment, Difference);
		}
		break;
	}
	case AdjustBound:
		DrawExtent = ImageSize;
		DrawPosition += GetAlignmentOffset(Adjustment.Alignment, Bounds - ImageSize);
		break;
	case AdjustJustified:
		if (!bVertical)
		{
			const FLOAT ImageHeight = Input.ImageExtent.Y > 0.f ? Input.ImageExtent.Y : Surface.GetSurfaceHeight();
			const FLOAT SourceAspect = ImageHeight / ImageSize;
			const FLOAT TargetAspect = Draw.DrawYL / Draw.DrawXL;
			if (SourceAspect > TargetAspect)
			{
				Draw.DrawXL = Draw.DrawXL / SourceAspect * TargetAspect;
				Draw.DrawX += GetAlignmentOffset(Adjustment.Alignment, Abs(Draw.DrawXL - Input.DrawXL));
			}
			else if (TargetAspect > SourceAspect)
			{
				Draw.DrawYL = Draw.DrawYL / TargetAspect * SourceAspect;
				Draw.DrawY += GetAlignmentOffset(Style.AdjustmentType[1].Alignment, Abs(Draw.DrawYL - Input.DrawYL));
			}
		}
		break;
	}
}

class FUIImageTileDrawer
{
public:
	FUIImageTileDrawer(FCanvas* InCanvas, USurface& InSurface, const FUICombinedStyleData& InStyle)
		: Canvas(InCanvas), Surface(InSurface), Style(InStyle) {}

	void Draw(FLOAT X, FLOAT Y, FLOAT XL, FLOAT YL, FLOAT U, FLOAT V, FLOAT UL, FLOAT VL) const
	{
		const FLOAT InvWidth = 1.f / Surface.GetSurfaceWidth();
		const FLOAT InvHeight = 1.f / Surface.GetSurfaceHeight();
		U *= InvWidth;
		V *= InvHeight;
		UL *= InvWidth;
		VL *= InvHeight;

		if (UTexture* Texture = Cast<UTexture>(&Surface))
		{
			DrawTile(Canvas, X, Y, XL, YL, U, V, UL, VL, Style.ImageColor, Texture->Resource, TRUE);
		}
		else if (UMaterialInterface* Material = Cast<UMaterialInterface>(&Surface))
		{
			UGameUISceneClient* SceneClient = UUIRoot::GetSceneClient();
			if (SceneClient && SceneClient->OpacityParameter)
			{
				UMaterialInstanceConstant* OpacityParameter = SceneClient->OpacityParameter;
				OpacityParameter->SetScalarParameterValue(SceneClient->OpacityParameterName,
					Style.ImageColor.A * Canvas->AlphaModulate);
				OpacityParameter->SetParent(Material);
				DrawTile(Canvas, X, Y, XL, YL, U, V, UL, VL, OpacityParameter->GetRenderProxy(FALSE));
				Canvas->Flush();
				OpacityParameter->SetParent(NULL);
			}
			else
			{
				DrawTile(Canvas, X, Y, XL, YL, U, V, UL, VL, Material->GetRenderProxy(FALSE));
			}
		}
	}

private:
	FCanvas* Canvas;
	USurface& Surface;
	const FUICombinedStyleData& Style;
};

void DrawProtectedImage(const FUIImageTileDrawer& Tile, const FRenderParameters& Draw,
	const FUICombinedStyleData& Style, FLOAT TextureWidth, FLOAT TextureHeight)
{
	const FLOAT Left = Style.AdjustmentType[0].ProtectedRegion.Value[0];
	const FLOAT Right = Style.AdjustmentType[0].ProtectedRegion.Value[1];
	const FLOAT Top = Style.AdjustmentType[1].ProtectedRegion.Value[0];
	const FLOAT Bottom = Style.AdjustmentType[1].ProtectedRegion.Value[1];
	const FLOAT InnerX = Draw.DrawX + Left;
	const FLOAT InnerY = Draw.DrawY + Top;
	const FLOAT InnerWidth = Draw.DrawXL - (Left + Right);
	const FLOAT InnerHeight = Draw.DrawYL - (Top + Bottom);
	const FLOAT InnerTextureWidth = TextureWidth - Left - Right;
	const FLOAT InnerTextureHeight = TextureHeight - Top - Bottom;

	Tile.Draw(InnerX, InnerY, InnerWidth, InnerHeight, Left, Top, InnerTextureWidth, InnerTextureHeight);
	if (Left != 0.f)
	{
		Tile.Draw(Draw.DrawX, Draw.DrawY, Left, Draw.DrawYL, 0.f, 0.f, Left, TextureHeight);
	}
	if (Right != 0.f)
	{
		Tile.Draw(InnerX + InnerWidth, Draw.DrawY, Right, Draw.DrawYL,
			Left + InnerTextureWidth, 0.f, Right, TextureHeight);
	}
	if (Top != 0.f)
	{
		Tile.Draw(Draw.DrawX, Draw.DrawY, Draw.DrawXL, Top, 0.f, 0.f, TextureWidth, Top);
	}
	if (Bottom != 0.f)
	{
		Tile.Draw(Draw.DrawX, InnerY + InnerHeight, Draw.DrawXL, Bottom,
			0.f, Top + InnerTextureHeight, TextureWidth, Bottom);
	}
}

void DrawStretchedImage(const FUIImageTileDrawer& Tile, const FRenderParameters& Draw,
	const FUICombinedStyleData& Style)
{
	const FTextureCoordinates& Source = Draw.DrawCoords;
	const FLOAT SourceHalfX = Source.UL * 0.5f;
	const FLOAT SourceHalfY = Source.VL * 0.5f;
	const UBOOL bStretchX = Abs(Draw.DrawXL) > Source.UL && Style.AdjustmentType[0].AdjustmentType == AdjustStretch;
	const UBOOL bStretchY = Abs(Draw.DrawYL) > Source.VL && Style.AdjustmentType[1].AdjustmentType == AdjustStretch;
	const FLOAT HalfX = bStretchX ? copysignf(SourceHalfX, Draw.DrawXL) : Draw.DrawXL * 0.5f;
	const FLOAT HalfY = bStretchY ? copysignf(SourceHalfY, Draw.DrawYL) : Draw.DrawYL * 0.5f;
	const FLOAT StretchX = Abs(Draw.DrawXL) - Abs(Source.UL);
	const FLOAT StretchY = Source.VL > 0.f ? Abs(Draw.DrawYL) - Source.VL : Abs(Draw.DrawXL) + Source.VL;
	const FLOAT NearX = Draw.DrawX;
	const FLOAT NearY = Draw.DrawY;
	const FLOAT FarX = NearX + Draw.DrawXL - HalfX;
	const FLOAT FarY = NearY + Draw.DrawYL - HalfY;
	const FLOAT NearU = Source.U;
	const FLOAT NearV = Source.V;
	const FLOAT FarU = NearU + Source.UL - SourceHalfX;
	const FLOAT FarV = NearV + Source.VL - SourceHalfY;
	const FLOAT StretchTexel = 1.f;

	if (bStretchX)
	{
		Tile.Draw(NearX + HalfX, NearY, StretchX, HalfY, NearU + SourceHalfX, NearV, StretchTexel, SourceHalfY);
		Tile.Draw(NearX + HalfX, FarY, StretchX, HalfY, NearU + SourceHalfX, FarV, StretchTexel, SourceHalfY);
	}
	if (bStretchY)
	{
		Tile.Draw(NearX, NearY + HalfY, HalfX, StretchY, NearU, NearV + SourceHalfY, SourceHalfX, StretchTexel);
		Tile.Draw(FarX, NearY + HalfY, HalfX, StretchY, FarU, NearV + SourceHalfY, SourceHalfX, StretchTexel);
	}
	if (bStretchX && bStretchY)
	{
		Tile.Draw(NearX + HalfX, NearY + HalfY, StretchX, StretchY,
			NearU + SourceHalfX, NearV + SourceHalfY, StretchTexel, StretchTexel);
	}
	Tile.Draw(NearX, NearY, HalfX, HalfY, NearU, NearV, SourceHalfX, SourceHalfY);
	Tile.Draw(FarX, NearY, HalfX, HalfY, FarU, NearV, SourceHalfX, SourceHalfY);
	Tile.Draw(NearX, FarY, HalfX, HalfY, NearU, FarV, SourceHalfX, SourceHalfY);
	Tile.Draw(FarX, FarY, HalfX, HalfY, FarU, FarV, SourceHalfX, SourceHalfY);
}
}

UBOOL UUITexture::HasZeroImageCoordinates(const FTextureCoordinates& Coordinates)
{
	return Abs(Coordinates.U) < ImageCoordinateTolerance && Abs(Coordinates.V) < ImageCoordinateTolerance &&
		Abs(Coordinates.UL) < ImageCoordinateTolerance && Abs(Coordinates.VL) < ImageCoordinateTolerance;
}

void UUITexture::GetSurfaceSize(FLOAT& OutWidth, FLOAT& OutHeight) const
{
	USurface* Surface = Cast<UTexture>(ImageTexture);
	if (!Surface)
	{
		Surface = Cast<UMaterialInterface>(ImageTexture);
	}
	if (!Surface && HasValidStyleData())
	{
		Surface = ImageStyleData.FallbackImage;
	}
	if (Surface)
	{
		OutWidth = Surface->GetSurfaceWidth();
		OutHeight = Surface->GetSurfaceHeight();
	}
}

void UUITexture::Render_Texture(FCanvas* Canvas, const FRenderParameters& Parameters)
{
	const UBOOL bUseStyleImage = ImageTexture == NULL;
	USurface* Surface = bUseStyleImage ? ImageStyleData.FallbackImage : ImageTexture;
	if (!Surface || !HasValidStyleData())
	{
		return;
	}

	FRenderParameters Draw = Parameters;
	if (bUseStyleImage && HasZeroImageCoordinates(Draw.DrawCoords))
	{
		Draw.DrawCoords = ImageStyleData.AtlasCoords;
	}
	if (ImageStyleData.AdjustmentType[1].AdjustmentType == AdjustJustified)
	{
		ImageStyleData.AdjustmentType[0].AdjustmentType = AdjustJustified;
	}
	if (ImageStyleData.AdjustmentType[0].AdjustmentType == AdjustJustified)
	{
		ImageStyleData.AdjustmentType[1].AdjustmentType = AdjustNormal;
	}
	AdjustImageAxis(*Surface, ImageStyleData, Parameters, Draw, FALSE);
	AdjustImageAxis(*Surface, ImageStyleData, Parameters, Draw, TRUE);

	Draw.DrawX += ImageStyleData.ImagePadding[0];
	Draw.DrawY += ImageStyleData.ImagePadding[1];
	Draw.DrawXL -= 2.f * ImageStyleData.ImagePadding[0];
	Draw.DrawYL -= 2.f * ImageStyleData.ImagePadding[1];

	const FUIImageTileDrawer Tile(Canvas, *Surface, ImageStyleData);
	const FScreenPositionRange& Horizontal = ImageStyleData.AdjustmentType[0].ProtectedRegion;
	const FScreenPositionRange& Vertical = ImageStyleData.AdjustmentType[1].ProtectedRegion;
	if (Abs(Horizontal.Value[0]) > ImageCoordinateTolerance || Abs(Horizontal.Value[1]) > ImageCoordinateTolerance ||
		Abs(Vertical.Value[0]) > ImageCoordinateTolerance || Abs(Vertical.Value[1]) > ImageCoordinateTolerance)
	{
		DrawProtectedImage(Tile, Draw, ImageStyleData, Surface->GetSurfaceWidth(), Surface->GetSurfaceHeight());
	}
	else if (ImageStyleData.AdjustmentType[0].AdjustmentType == AdjustStretch ||
		ImageStyleData.AdjustmentType[1].AdjustmentType == AdjustStretch)
	{
		DrawStretchedImage(Tile, Draw, ImageStyleData);
	}
	else
	{
		const FLOAT X = Draw.bForcePixelAlignment ? static_cast<FLOAT>(floor(Draw.DrawX + 0.5)) : Draw.DrawX;
		const FLOAT Y = Draw.bForcePixelAlignment ? static_cast<FLOAT>(floor(Draw.DrawY + 0.5)) : Draw.DrawY;
		Tile.Draw(X, Y, Draw.DrawXL, Draw.DrawYL, Draw.DrawCoords.U, Draw.DrawCoords.V,
			Draw.DrawCoords.UL, Draw.DrawCoords.VL);
	}
}
#endif
