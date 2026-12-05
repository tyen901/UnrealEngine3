#pragma once

#include "Engine.h"
#include "StaticBoundShaderState.h"

#define MAX_FILTER_SAMPLES 16

/** The vertex data used to filter a texture. */
struct FFilterVertex
{
	FVector4 Position;
	FVector2D UV;
};

/**
 * Draws a quad with the given vertex positions and UVs in denormalized pixel/texel coordinates.
 * The platform-dependent mapping from pixels to texels is done automatically.
 * Note that the positions are affected by the current viewport.
 * X, Y							Position in screen pixels of the top left corner of the quad
 * SizeX, SizeY					Size in screen pixels of the quad
 * U, V							Position in texels of the top left corner of the quad's UV's
 * SizeU, SizeV					Size in texels of the quad's UV's
 * TargetSizeX, TargetSizeY		Size in screen pixels of the target surface
 * TextureSizeX, TextureSizeY	Size in texels of the source texture
 */
extern void DrawDenormalizedQuad(
	FLOAT X,
	FLOAT Y,
	FLOAT SizeX,
	FLOAT SizeY,
	FLOAT U,
	FLOAT V,
	FLOAT SizeU,
	FLOAT SizeV,
	UINT TargetSizeX,
	UINT TargetSizeY,
	UINT TextureSizeX,
	UINT TextureSizeY,
	FLOAT ClipSpaceQuadZ = 0.0f
	);

#if UE3_RETAIL_NATIVE_LOOKUP
void SetFilterShaders(FSamplerStateRHIParamRef SamplerStateRHI, FTextureRHIParamRef TextureRHI,
	const FVector2D* SampleOffsets, const FLinearColor* SampleWeights, UINT NumSamples);
#endif

#if UE3_RETAIL_NATIVE_LOOKUP
void GaussianBlurFilterBuffer(UINT SizeX, UINT SizeY, FLOAT KernelRadius);
#endif

#if UE3_RETAIL_TD
void BindRetailFourTapGatherVertexShader(FGlobalBoundShaderState& State, FShader* PixelShader, UINT Width, UINT Height);
void BindRetailDOFBlendVertexShader(FGlobalBoundShaderState& State, FShader* PixelShader, const FVector4& ScaleBias);
FSceneView& GetPostProcessSceneView(FViewInfo& RendererView);
void SetFilterBoundShaderState(FGlobalBoundShaderState& State, FShader* VertexShader, FShader* PixelShader);

namespace PostProcessRendering
{
	FIntPoint GetSceneSize();
	FIntPoint GetFilterSize();
	UINT GetFilterDownsampleFactor();
	const FTexture2DRHIRef& GetSceneColor();
	const FTexture2DRHIRef& GetUITexture();
	const FTexture2DRHIRef& GetFilterTexture();
	void BeginSceneColor();
	void FinishSceneColor();
	void BeginLDR();
	void FinishLDR(const FResolveRect& Rect = FResolveRect());
	void BeginUI();
	void FinishUI();
	void BeginFilter();
	void FinishFilter();
}
#endif

#if UE3_RETAIL_NATIVE_LOOKUP
class FToneMappingRenderTargets
{
public:
	static FToneMappingRenderTargets& Get();
	enum { ToneMappingCurveEntries = 16, ToneMappingHistoryCount = 2, ToneMappingReadbackCount = 4, ToneMappingReductionCount = 5 };
	const FTexture2DRHIRef& GetToneMappingCurveTexture(UINT Slot, UINT Layer) const { return ToneMappingCurves[Slot][Layer]; }
	UINT GetToneMappingCurveSlot() const { return ToneMappingCurveSlot; }
	void AdvanceToneMappingCurves() { ToneMappingCurveSlot = (ToneMappingCurveSlot + 1) % ToneMappingHistoryCount; }
	const FTexture2DRHIRef& GetToneMappingCPUHistoryTexture(UINT Slot) const { return ToneMappingCPUHistory[Slot]; }
	const FTexture2DRHIRef& GetToneMappingHistoryTexture(UINT Slot) const { return ToneMappingHistory[Slot].Texture; }
	const FSurfaceRHIRef& GetToneMappingHistorySurface(UINT Slot) const { return ToneMappingHistory[Slot].Surface; }
	const FTexture2DRHIRef& GetToneMappingReadbackTexture(UINT Slot) const { return ToneMappingReadback[Slot].Texture; }
	const FSurfaceRHIRef& GetToneMappingReadbackSurface(UINT Slot) const { return ToneMappingReadback[Slot].Surface; }
	const FTexture2DRHIRef& GetToneMappingReductionTexture(UINT Stage) const { return ToneMappingReduction[Stage].Texture; }
	const FSurfaceRHIRef& GetToneMappingReductionSurface(UINT Stage) const { return ToneMappingReduction[Stage].Surface; }
	UBOOL NeedsToneMappingExposureReset() const { return bResetToneMappingExposure; }
	void ClearToneMappingExposureReset() { bResetToneMappingExposure = FALSE; }

private:
	friend class FSceneRenderTargets;
	void Init();
	void Release();
	struct FTarget
	{
		FTexture2DRHIRef Texture;
		FSurfaceRHIRef Surface;
	};
	FTexture2DRHIRef ToneMappingCurves[ToneMappingHistoryCount][2];
	UINT ToneMappingCurveSlot;
	FTexture2DRHIRef ToneMappingCPUHistory[ToneMappingHistoryCount];
	FTarget ToneMappingHistory[ToneMappingHistoryCount];
	FTarget ToneMappingReadback[ToneMappingReadbackCount];
	FTarget ToneMappingReduction[ToneMappingReductionCount];
	UBOOL bResetToneMappingExposure;
};
#endif
