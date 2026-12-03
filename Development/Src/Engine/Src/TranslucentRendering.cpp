/*=============================================================================
	TranslucentRendering.cpp: Translucent rendering implementation.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ScenePrivate.h"

#if UE3_RETAIL_TD

#include "SceneFilterRendering.h"

class FLDRExtractPixelShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(FLDRExtractPixelShader, Global);

public:
	FLDRExtractPixelShader() {}
	FLDRExtractPixelShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer)
	{
		SceneTextures.BindRetail(Initializer.ParameterMap);
		SceneColorScratch.Bind(Initializer.ParameterMap, TEXT("SceneColorScratchTexture"), TRUE);
	}

	static UBOOL ShouldCache(EShaderPlatform Platform) { return Platform == SP_PCD3D_SM2; }

	UBOOL Serialize(FArchive& Ar) override
	{
		const UBOOL bOutdated = FGlobalShader::Serialize(Ar);
		SceneTextures.SerializeRetail(Ar);
		Ar << SceneColorScratch;
		return bOutdated;
	}

	void SetScratchTexture(const FTexture2DRHIRef& Texture)
	{
		SetTextureParameterDirectly(GetPixelShader(), SceneColorScratch,
			TStaticSamplerState<SF_Point, AM_Clamp, AM_Clamp>::GetRHI(), Texture);
	}

private:
	FSceneTextureShaderParameters SceneTextures;
	FShaderResourceParameter SceneColorScratch;
};

IMPLEMENT_SHADER_TYPE(, FLDRExtractVertexShader, TEXT("LDRExtractVertexShader"), TEXT("Main"), SF_Vertex, 502, 40);
IMPLEMENT_SHADER_TYPE(, FLDRExtractPixelShader, TEXT("LDRExtractPixelShader"), TEXT("Main"), SF_Pixel, 502, 40);

void FSceneRenderer::RenderLDRExtract()
{
	GSceneRenderTargets.ResolveSceneColorScratch(FResolveRect(0, 0, FamilySizeX, FamilySizeY));
	GSceneRenderTargets.BeginRenderingSceneColor();
	TShaderMapRef<FLDRExtractVertexShader> VertexShader(GetGlobalShaderMap());
	TShaderMapRef<FLDRExtractPixelShader> PixelShader(GetGlobalShaderMap());
	static FGlobalBoundShaderState State;
	SetGlobalBoundShaderState(State, GFilterVertexDeclaration.VertexDeclarationRHI,
		*VertexShader, *PixelShader, sizeof(FFilterVertex));
	PixelShader->SetScratchTexture(GSceneRenderTargets.GetSceneColorScratchTexture());

	RHISetBlendState(TStaticBlendState<>::GetRHI());
	RHISetDepthState(TStaticDepthState<FALSE, CF_Always>::GetRHI());
	RHISetRasterizerState(TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());

	const UINT Width = GSceneRenderTargets.GetBufferSizeX();
	const UINT Height = GSceneRenderTargets.GetBufferSizeY();
	for (INT ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex)
	{
		const FViewInfo& View = Views(ViewIndex);
		RHISetViewParameters(View);
		RHISetViewport(View.RenderTargetX, View.RenderTargetY, 0.f,
			View.RenderTargetX + View.RenderTargetSizeX, View.RenderTargetY + View.RenderTargetSizeY, 1.f);
		DrawDenormalizedQuad(View.RenderTargetX, View.RenderTargetY, View.RenderTargetSizeX, View.RenderTargetSizeY,
			0.f, 0.f, View.RenderTargetSizeX, View.RenderTargetSizeY,
			View.RenderTargetSizeX, View.RenderTargetSizeY, Width, Height);
	}
	GSceneRenderTargets.FinishRenderingSceneColor();
}

UBOOL FTranslucencyDrawingPolicyFactory::DrawStaticMesh(
	const FViewInfo& View, ContextType DrawingContext, const FStaticMesh& Mesh, UBOOL bPreFog,
	const FPrimitiveSceneInfo* PrimitiveSceneInfo, FHitProxyId HitProxyId)
{
	const UBOOL bSeparateBackface = Mesh.MaterialRenderProxy->GetMaterial()->RequiresTwoSidedBackfacePass();
	UBOOL bDirty = DrawDynamicMesh(View, DrawingContext, Mesh, FALSE, bPreFog, PrimitiveSceneInfo, HitProxyId);
	if (bSeparateBackface)
	{
		bDirty |= DrawDynamicMesh(View, DrawingContext, Mesh, TRUE, bPreFog, PrimitiveSceneInfo, HitProxyId);
	}
	return bDirty;
}

void FTranslucentPrimSet::AddScenePrimitive(FPrimitiveSceneInfo* Primitive, const FViewInfo& View, UBOOL bUsesSceneColor)
{
	const FBoxSphereBounds& Bounds = Primitive->Bounds;
	FLOAT SortKey = View.ViewMatrix.TransformFVector(Bounds.Origin).Z;
	const TMap<const UPrimitiveComponent*, FFogVolumeDensitySceneInfo*>& FogVolumes = Primitive->Scene->FogVolumes;
	if (FogVolumes.Find(Primitive->Component))
	{
		SortKey += 0.7f * Bounds.SphereRadius;
	}
	else
	{
		Primitive->FogVolumeSceneInfo = NULL;
		FLOAT LargestRadius = 0.0f;
		for (TMap<const UPrimitiveComponent*, FFogVolumeDensitySceneInfo*>::TConstIterator It(FogVolumes); It; ++It)
		{
			const UPrimitiveComponent* FogComponent = It.Key();
			if (FogComponent)
			{
				const FBoxSphereBounds& FogBounds = FogComponent->Bounds;
				if (FogBounds.SphereRadius > LargestRadius &&
					(FogBounds.Origin - Bounds.Origin).SizeSquared() <
						Square(FogBounds.SphereRadius) + Square(Bounds.SphereRadius))
				{
					LargestRadius = FogBounds.SphereRadius;
					Primitive->FogVolumeSceneInfo = It.Value();
				}
			}
		}
	}

	TArray<FSortedPrim,SceneRenderingAllocator>& Prims = bUsesSceneColor ? SceneColorPrims : SortedPrims;
	new(Prims) FSortedPrim(Primitive, Primitive->TranslucencySortPriority, SortKey);
}

void FTranslucentPrimSet::SortPrimitives()
{
	Sort<USE_COMPARE_CONSTREF(FSortedPrim,TranslucentRender)>(SortedPrims.GetData(), SortedPrims.Num());
}

UBOOL FTranslucentPrimSet::Draw(const FViewInfo& View, UINT DPGIndex, UBOOL bUsesSceneColor) const
{
	const TArray<FSortedPrim,SceneRenderingAllocator>& Prims = bUsesSceneColor ? SceneColorPrims : SortedPrims;
	if (!Prims.Num())
	{
		return FALSE;
	}

	const FTranslucencyDrawingPolicyFactory::ContextType Context;
	TDynamicPrimitiveDrawer<FTranslucencyDrawingPolicyFactory> Drawer(&View, DPGIndex, Context, FALSE);
	UBOOL bDirty = FALSE;
	for (INT Index = 0; Index < Prims.Num(); ++Index)
	{
		FPrimitiveSceneInfo* Primitive = Prims(Index).PrimitiveSceneInfo;
		if (!View.PrimitiveVisibilityMap(Primitive->Id) ||
			(Primitive->Component->bOwnerNoSeeWithShadow && Primitive->Proxy->IsOwnedBy(View.ViewActor)))
		{
			continue;
		}

		const FPrimitiveViewRelevance& Relevance = View.PrimitiveViewRelevanceMap(Primitive->Id);
		if (Relevance.bDynamicRelevance)
		{
			Drawer.SetPrimitive(Primitive);
			Primitive->Proxy->DrawDynamicElements(&Drawer, &View, DPGIndex);
		}
		if (Relevance.bStaticRelevance)
		{
			for (INT MeshIndex = 0; MeshIndex < Primitive->StaticMeshes.Num(); ++MeshIndex)
			{
				const FStaticMesh& Mesh = Primitive->StaticMeshes(MeshIndex);
				if (Mesh.IsTranslucent())
				{
					bDirty |= FTranslucencyDrawingPolicyFactory::DrawStaticMesh(
						View, Context, Mesh, FALSE, Primitive, Mesh.HitProxyId);
				}
			}
		}
	}

	return bDirty || Drawer.IsDirty();
}

UBOOL FSceneRenderer::RenderTranslucency(UINT DPGIndex)
{
	UBOOL bHasTranslucency = FALSE;
	for (INT ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex)
	{
		const FViewInfo& View = Views(ViewIndex);
		if (View.TranslucentPrimSet[DPGIndex].NumPrims() ||
			(View.bHasTranslucentViewMeshElements & (1 << DPGIndex)))
		{
			bHasTranslucency = TRUE;
			break;
		}
	}
	if (!bHasTranslucency)
	{
		return FALSE;
	}

	GSceneRenderTargets.BeginRenderingSceneColor();
	RHISetDepthState(TStaticDepthState<FALSE,CF_LessEqual>::GetRHI());
	ResetFogVolumeIndex();

	UBOOL bDirty = FALSE;
	for (INT ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex)
	{
		const FViewInfo& View = Views(ViewIndex);
		const FTranslucentPrimSet& Prims = View.TranslucentPrimSet[DPGIndex];
		RHISetViewport(View.RenderTargetX, View.RenderTargetY, 0.0f,
			View.RenderTargetX + View.RenderTargetSizeX, View.RenderTargetY + View.RenderTargetSizeY, 1.0f);
		RHISetViewParameters(View);

		bDirty |= DrawViewElements<FTranslucencyDrawingPolicyFactory>(
			View, FTranslucencyDrawingPolicyFactory::ContextType(), DPGIndex, FALSE);
		bDirty |= Prims.Draw(View, DPGIndex, FALSE);
		if (Prims.NumSceneColorPrims())
		{
			if (bDirty)
			{
				GSceneRenderTargets.ResolveSceneColor(FResolveRect(0, 0, FamilySizeX, FamilySizeY));
				GSceneRenderTargets.BeginRenderingSceneColor();
				RHISetViewport(View.RenderTargetX, View.RenderTargetY, 0.0f,
					View.RenderTargetX + View.RenderTargetSizeX, View.RenderTargetY + View.RenderTargetSizeY, 1.0f);
				RHISetDepthState(TStaticDepthState<FALSE,CF_LessEqual>::GetRHI());
			}
			bDirty |= Prims.Draw(View, DPGIndex, TRUE);
		}
	}
	return bDirty;
}

#else
#include "SceneFilterRendering.h"
#include "ScreenRendering.h"

IMPLEMENT_SHADER_TYPE(,FLDRExtractVertexShader,TEXT("LDRExtractVertexShader"),TEXT("Main"),SF_Vertex,0,0);

/** Controls whether translucents resolve to the raw format or not */
UBOOL GRenderMinimalTranslucency = TRUE;

FLOAT GDownsampledTransluencyDistanceThreshold = 0.0f;


extern TGlobalResource<FFilterVertexDeclaration> GFilterVertexDeclaration;

FGlobalBoundShaderState CompositeLowResolutionTranslucencyBoundShaderState;

/** Composites the low resolution translucency buffer with the full resolution translucency in scene color. */
static void CompositeLowResolutionTranslucency( const FViewInfo& View )
{
	GSceneRenderTargets.BeginRenderingSceneColor();
	SCOPED_DRAW_EVENT(Event)(DEC_SCENE_ITEMS,TEXT("CompositeLowResTranslucency"));

	// Set shaders and texture
	TShaderMapRef<FScreenVertexShader> ScreenVertexShader(GetGlobalShaderMap());
	TShaderMapRef<FScreenPixelShader> ScreenPixelShader(GetGlobalShaderMap());

	SetGlobalBoundShaderState( CompositeLowResolutionTranslucencyBoundShaderState, GFilterVertexDeclaration.VertexDeclarationRHI, *ScreenVertexShader, *ScreenPixelShader, sizeof(FFilterVertex) );
	
	FTexture TranslucencyBufferTexture;
	TranslucencyBufferTexture.TextureRHI = GSceneRenderTargets.GetTranslucencyBufferTexture();
	// Bilinear filtering for upsampling
	TranslucencyBufferTexture.SamplerStateRHI = TStaticSamplerState<SF_Bilinear,AM_Clamp,AM_Clamp,AM_Clamp>::GetRHI();
	ScreenPixelShader->SetParameters(&TranslucencyBufferTexture);

	// RGB of the translucency buffer contains the color to add to scene color, alpha contains the factor to multiply with scene color
	// Don't modify scene color alpha, as that contains scene depth on some platforms
	RHISetBlendState(TStaticBlendState<BO_Add,BF_One,BF_SourceAlpha,BO_Add,BF_Zero,BF_One>::GetRHI());
	RHISetRasterizerState(TStaticRasterizerState<FM_Solid,CM_None>::GetRHI());
	RHISetDepthState(TStaticDepthState<FALSE,CF_Always>::GetRHI());

	// Draw viewport covering quad
	RHISetViewport( View.RenderTargetX, View.RenderTargetY, 0.0f, View.RenderTargetX + View.RenderTargetSizeX, View.RenderTargetY + View.RenderTargetSizeY, 1.0f);
	RHISetViewParameters(View);
	RHISetMobileHeightFogParams(View.HeightFogParams);
	const UINT DownsampledSizeX = appTrunc(View.RenderTargetSizeX / GSceneRenderTargets.GetSmallColorDepthDownsampleFactor());
	const UINT DownsampledSizeY = appTrunc(View.RenderTargetSizeY / GSceneRenderTargets.GetSmallColorDepthDownsampleFactor());
	const UINT TranslucencyBufferSizeX = GSceneRenderTargets.GetTranslucencyBufferSizeX();
	const UINT TranslucencyBufferSizeY = GSceneRenderTargets.GetTranslucencyBufferSizeY();
	DrawDenormalizedQuad( 
		0, 0, 
		View.RenderTargetSizeX, View.RenderTargetSizeY,
		View.RenderTargetX / GSceneRenderTargets.GetSmallColorDepthDownsampleFactor(), View.RenderTargetY / GSceneRenderTargets.GetSmallColorDepthDownsampleFactor(), 
		DownsampledSizeX, DownsampledSizeY,
		View.RenderTargetSizeX, View.RenderTargetSizeY,
		TranslucencyBufferSizeX, TranslucencyBufferSizeY );
}

/** 
 * If not already rendering full resolution translucency, this function resolves the low resolution translucency buffer,
 * Composites it with scene color, and sets up render state to render full resolution translucency.
 */
/*static*/ void TransitionToFullResolutionTranslucency(const FViewInfo& View, UBOOL& bRenderingToLowResTranslucencyBuffer)
{
	if( bRenderingToLowResTranslucencyBuffer )
	{
		bRenderingToLowResTranslucencyBuffer = FALSE;
		const UINT DownsampledX = appTrunc(View.RenderTargetX / GSceneRenderTargets.GetSmallColorDepthDownsampleFactor());
		const UINT DownsampledY = appTrunc(View.RenderTargetY / GSceneRenderTargets.GetSmallColorDepthDownsampleFactor());
		const UINT DownsampledSizeX = appTrunc(View.RenderTargetSizeX / GSceneRenderTargets.GetSmallColorDepthDownsampleFactor());
		const UINT DownsampledSizeY = appTrunc(View.RenderTargetSizeY / GSceneRenderTargets.GetSmallColorDepthDownsampleFactor());
		GSceneRenderTargets.FinishRenderingTranslucency(
			FResolveParams(FResolveRect(
				DownsampledX,
				DownsampledY, 
				DownsampledX + DownsampledSizeX,
				DownsampledY + DownsampledSizeY
			)),
			TRUE);

		// Composite the translucency buffer back into the main scene
		CompositeLowResolutionTranslucency(View);

		// Restore states changed by the apply
		GSceneRenderTargets.BeginRenderingTranslucency(View, FALSE, TRUE);
	}
}

UBOOL DWNewMerge = TRUE;


/**
 * Render a static mesh using a translucent draw policy
 * @return TRUE if the mesh rendered
 */
UBOOL FTranslucencyDrawingPolicyFactory::DrawStaticMesh(
	const FViewInfo& View,
	ContextType DrawingContext,
	const FStaticMesh& StaticMesh,
	UBOOL bPreFog,
	const FPrimitiveSceneInfo* PrimitiveSceneInfo,
	FHitProxyId HitProxyId
	)
{
	UBOOL bDirty = FALSE;

	const FMaterial* Material = StaticMesh.MaterialRenderProxy->GetMaterial();
	const EMaterialLightingModel LightingModel = Material->GetLightingModel();
	const UBOOL bNeedsBackfacePass =
		Material->IsTwoSided() &&
		(LightingModel != MLM_NonDirectional) &&
		Material->RenderTwoSidedSeparatePass();
	INT bBackFace = bNeedsBackfacePass ? 1 : 0;
	do
	{
		bDirty |= DrawDynamicMesh(
			View,
			DrawingContext,
			StaticMesh,
			bBackFace,
			bPreFog,
			PrimitiveSceneInfo,
			HitProxyId
			);
		--bBackFace;
	} while( bBackFace >= 0 );

	return bDirty;
}

/**
* Render a dynamic mesh using a dynamic lit translucent draw policy
* @return TRUE if the mesh rendered
*/
template<UBOOL bIsPostRenderDepthPass>
UBOOL TDynamicLitTranslucencyDepthDrawingPolicyFactory<bIsPostRenderDepthPass>::DrawDynamicMesh(
	const FViewInfo& View,
	ContextType DrawingContext,
	const FMeshBatch& Mesh,
	UBOOL bBackFace,
	UBOOL bPreFog,
	const FPrimitiveSceneInfo* PrimitiveSceneInfo,
	FHitProxyId HitProxyId	)
{
	UBOOL bDirty = FALSE;

	const FMaterialRenderProxy* MaterialRenderProxy = Mesh.MaterialRenderProxy;
	const FMaterial* Material = MaterialRenderProxy->GetMaterial();
	const EMaterialLightingModel LightingModel = Material->GetLightingModel();
	const UBOOL bRender = bIsPostRenderDepthPass ? Material->RenderLitTranslucencyDepthPostpass() : Material->RenderLitTranslucencyPrepass();
	if( bRender )
	{
		FDepthDrawingPolicy DrawingPolicy(Mesh.VertexFactory,MaterialRenderProxy,*Material,TRUE,FALSE,bIsPostRenderDepthPass);
		DrawingPolicy.DrawShared(&View,DrawingPolicy.CreateBoundShaderState(Mesh.GetDynamicVertexStride()));
		for( INT BatchElementIndex=0;BatchElementIndex < Mesh.Elements.Num();BatchElementIndex++ )
		{
			DrawingPolicy.SetMeshRenderState(View,PrimitiveSceneInfo,Mesh,BatchElementIndex,bBackFace,FMeshDrawingPolicy::ElementDataType());
			DrawingPolicy.DrawMesh(Mesh, BatchElementIndex);
		}
		bDirty = TRUE;
	}
	return bDirty;
}


/**
* Render a static mesh using a dynamic lit translucent draw policy
* @return TRUE if the mesh rendered
*/
template<UBOOL bIsPostRenderDepthPass>
UBOOL TDynamicLitTranslucencyDepthDrawingPolicyFactory<bIsPostRenderDepthPass>::DrawStaticMesh(
	const FViewInfo& View,
	ContextType DrawingContext,
	const FStaticMesh& StaticMesh,
	UBOOL bPreFog,
	const FPrimitiveSceneInfo* PrimitiveSceneInfo,
	FHitProxyId HitProxyId
	)
{
	UBOOL bDirty = FALSE;

	const FMaterial* Material = StaticMesh.MaterialRenderProxy->GetMaterial();
	const EMaterialLightingModel LightingModel = Material->GetLightingModel();
	if (LightingModel != MLM_Unlit)
	{
	    const UBOOL bNeedsBackfacePass = FALSE;
	    INT bBackFace = bNeedsBackfacePass ? 1 : 0;
	    do
	    {
		    bDirty |= DrawDynamicMesh(
			    View,
			    DrawingContext,
			    StaticMesh,
			    bBackFace,
			    bPreFog,
			    PrimitiveSceneInfo,
			    HitProxyId
			    );
		    --bBackFace;
	    } while( bBackFace >= 0 );
    }
	return bDirty;
}
						
/*-----------------------------------------------------------------------------
FTranslucentPrimSet
-----------------------------------------------------------------------------*/

/**
* Iterate over the sorted list of prims and draw them
* @param ViewInfo - current view used to draw items
* @param DPGIndex - current DPG used to draw items
* @param PassId 0:before SceneColor resolve 1:using SceneColor 2:separate translucency
* @return TRUE if anything was drawn
*/
UBOOL FTranslucentPrimSet::Draw(
	const FViewInfo& View,
	FSceneRenderer& Renderer,
	UINT DPGIndex,
	UINT PassId
	) const
{
	UBOOL bDirty = FALSE;

	const TArray<FSortedPrim,SceneRenderingAllocator>* PhaseSortedPrimitivesPtr = NULL;

	switch(PassId)
	{
		case 0:
			PhaseSortedPrimitivesPtr = &SortedPreSceneColorPrims;
			break;
		case 1:
			PhaseSortedPrimitivesPtr = &SortedPrims;
			break;
		case 2:
			PhaseSortedPrimitivesPtr = &SortedSceneColorPrims;
			break;
		case 3:
			PhaseSortedPrimitivesPtr = &SortedSeparateTranslucencyPrims;
			break;
		default:
			checkSlow(0);
	}

	// copy to reference for easier access
	const TArray<FSortedPrim,SceneRenderingAllocator>& PhaseSortedPrimitives = *PhaseSortedPrimitivesPtr;

	if( PhaseSortedPrimitives.Num() )
	{
		UBOOL bRenderingToLowResTranslucencyBuffer = FALSE;
		UBOOL bAllowDownsampling = TRUE;
		UBOOL bRenderingToDoFBlurBuffer = FALSE;
		const FProjectedShadowInfo* TranslucentPreShadowInfo = NULL;

		// For drawing scene prims with dynamic relevance.
		TDynamicPrimitiveDrawer<FTranslucencyDrawingPolicyFactory> TranslucencyDrawer(
			&View,
			DPGIndex,
			FTranslucencyDrawingPolicyFactory::ContextType(bRenderingToLowResTranslucencyBuffer,bAllowDownsampling,bRenderingToDoFBlurBuffer,TranslucentPreShadowInfo),
			FALSE
			);

		UBOOL bResolvedForOneLayerDistortion = FALSE;

		// Draw sorted scene prims
		for( INT PrimIdx=0; PrimIdx < PhaseSortedPrimitives.Num(); PrimIdx++ )
		{
			TranslucentPreShadowInfo = NULL;
			FPrimitiveSceneInfo* PrimitiveSceneInfo = PhaseSortedPrimitives(PrimIdx).PrimitiveSceneInfo;
			const FPrimitiveViewRelevance& ViewRelevance = View.PrimitiveViewRelevanceMap(PrimitiveSceneInfo->Id);

			if (PrimitiveSceneInfo)
			{
				bAllowDownsampling = View.ViewMatrix.TransformFVector(PrimitiveSceneInfo->Bounds.Origin).Z < GDownsampledTransluencyDistanceThreshold;
			}
			else
			{
				bAllowDownsampling = FALSE;
			}

			if (PrimitiveSceneInfo && PrimitiveSceneInfo->bCastDynamicShadow && PrimitiveSceneInfo->bAllowDynamicShadowsOnTranslucency)
			{
				// If the primitive receives dynamic shadows, search for the first light that casts a preshadow on the primitive
				for (const FLightPrimitiveInteraction* Interaction = PrimitiveSceneInfo->LightList; Interaction; Interaction = Interaction->GetNextLight())
				{
					if (Interaction->HasShadow() && Interaction->GetLight()->bAllowPreShadow && Interaction->GetLight() == PrimitiveSceneInfo->BrightestDominantLightSceneInfo)
					{
						// Can't use downsampling while receiving shadows as they share the same EDRAM on Xbox 360
						TransitionToFullResolutionTranslucency(View, bRenderingToLowResTranslucencyBuffer);
						bAllowDownsampling = FALSE;

						// Render depths for the translucent preshadow.
						// Preshadow depths for this primitive have probably already been rendered earlier in the frame, 
						// But the render target has already been reused for other purposes.
						TranslucentPreShadowInfo = Renderer.RenderTranslucentShadowDepths(Interaction->GetLight(), PrimitiveSceneInfo, DPGIndex);
						if (TranslucentPreShadowInfo)
						{
							// Restore states changed by shadow depth rendering
							GSceneRenderTargets.BeginRenderingTranslucency(View, FALSE, TRUE);
							// Enable depth test, disable depth writes.
							RHISetDepthState(TStaticDepthState<FALSE,CF_LessEqual>::GetRHI());
							break;
						}
					}
				}
			}

			if (ViewRelevance.bOneLayerDistortionRelevance && !bResolvedForOneLayerDistortion)
			{
				// One layer distortion does blending manually, so it can't be downsampled
				TransitionToFullResolutionTranslucency(View, bRenderingToLowResTranslucencyBuffer);
				bAllowDownsampling = FALSE;
				// Resolve scene color for the first one layer distortion primitive encountered
				GSceneRenderTargets.SaveSceneColorRaw(TRUE);
				bResolvedForOneLayerDistortion = TRUE;

				// Restore states changed by the resolve
				GSceneRenderTargets.BeginRenderingTranslucency(View, FALSE, TRUE);
			}

			if (ViewRelevance.bTranslucencyDoFRelevance && (View.Family->ShowFlags & SHOW_TranslucencyDoF) != 0 && DPGIndex == SDPG_World)
			{
				bAllowDownsampling = FALSE;
				if (!bRenderingToDoFBlurBuffer)
				{
					bRenderingToDoFBlurBuffer = TRUE;
					GSceneRenderTargets.BeginRenderingDoFBlurBuffer();
				}
			}
			else
			{
				if (bRenderingToDoFBlurBuffer)
				{
					GSceneRenderTargets.FinishRenderingDoFBlurBuffer();
					bRenderingToDoFBlurBuffer = FALSE;
				}
			}

			checkSlow(ViewRelevance.bTranslucentRelevance);
			
			// Render dynamic scene prim
			if( ViewRelevance.bDynamicRelevance )
			{
				TranslucencyDrawer.SetPrimitive(PrimitiveSceneInfo);
				PrimitiveSceneInfo->Proxy->DrawDynamicElements(
					&TranslucencyDrawer,
					&View,
					DPGIndex
					);
			}
			// Render static scene prim
			if( ViewRelevance.bStaticRelevance )
			{
				// Render static meshes from static scene prim
				for( INT StaticMeshIdx=0; StaticMeshIdx < PrimitiveSceneInfo->StaticMeshes.Num(); StaticMeshIdx++ )
				{
					FStaticMesh& StaticMesh = PrimitiveSceneInfo->StaticMeshes(StaticMeshIdx);
					if (View.StaticMeshVisibilityMap(StaticMesh.Id)
						// Only render static mesh elements using translucent materials
						&& StaticMesh.IsTranslucent() )
					{
						bDirty |= FTranslucencyDrawingPolicyFactory::DrawStaticMesh(
							View,
							FTranslucencyDrawingPolicyFactory::ContextType(bRenderingToLowResTranslucencyBuffer,bAllowDownsampling,bRenderingToDoFBlurBuffer,TranslucentPreShadowInfo),
							StaticMesh,
							FALSE,
							PrimitiveSceneInfo,
							StaticMesh.HitProxyId
							);
					}
				}
			}
			
			if( ViewRelevance.IsDecalRelevant() )
			{
				SCOPE_CYCLE_COUNTER(STAT_DecalRenderUnlitTime);

				bAllowDownsampling = FALSE;
				// render dynamic translucent decals on translucent receivers
				if( ViewRelevance.bDecalDynamicRelevance )
				{
					UBOOL bDrawOpaqueDecals;
					UBOOL bDrawTransparentDecals;
					GetDrawDecalFilters (ViewRelevance.bOpaqueRelevance, ViewRelevance.bTranslucentRelevance, TRUE, bDrawOpaqueDecals, bDrawTransparentDecals);

					TranslucencyDrawer.SetPrimitive(PrimitiveSceneInfo);
					PrimitiveSceneInfo->Proxy->DrawDynamicDecalElements(
						&TranslucencyDrawer,
						&View,
						DPGIndex,
						FALSE,
						bDrawOpaqueDecals,
						bDrawTransparentDecals,
						TRUE
						);
				}
				// render static translucent decals on translucent receivers
				if( ViewRelevance.bDecalStaticRelevance )
				{
					// Render static meshes from static scene prim
					for( INT DecalIdx=0; DecalIdx < PrimitiveSceneInfo->Proxy->Decals[FPrimitiveSceneProxy::STATIC_DECALS].Num(); DecalIdx++ )
					{
						FDecalInteraction* Decal = PrimitiveSceneInfo->Proxy->Decals[FPrimitiveSceneProxy::STATIC_DECALS](DecalIdx);
						if( Decal && 
							View.DecalStaticMeshVisibilityMap(Decal->DecalStaticMesh->Id) &&
							Decal->DecalStaticMesh->IsTranslucent() )
						{
							bDirty |= FTranslucencyDrawingPolicyFactory::DrawStaticMesh(
								View,
								FTranslucencyDrawingPolicyFactory::ContextType(bRenderingToLowResTranslucencyBuffer,bAllowDownsampling,bRenderingToDoFBlurBuffer,TranslucentPreShadowInfo),
								*Decal->DecalStaticMesh,
								FALSE,
								PrimitiveSceneInfo,
								Decal->DecalStaticMesh->HitProxyId
								);								
						}
					}
				}
			}
		}

		if (bRenderingToDoFBlurBuffer)
		{
			GSceneRenderTargets.FinishRenderingDoFBlurBuffer();
			bRenderingToDoFBlurBuffer = FALSE;
		}

		// If still rendering to the translucency buffer, resolve and apply it now
		TransitionToFullResolutionTranslucency(View, bRenderingToLowResTranslucencyBuffer);

		// Mark dirty if dynamic drawer rendered
		bDirty |= TranslucencyDrawer.IsDirty();
	}
	return bDirty;
}


/**
* Render Lit Translucent prims that need a depth prepass
* @param ViewInfo - current view used to draw items
* @param DPGIndex - current DPG used to draw items
* @return TRUE if anything was drawn
*/
UBOOL FTranslucentPrimSet::DrawPrepass(
	const FViewInfo& View,
	UINT DPGIndex
	)
{
	UBOOL bDirty=FALSE;

	// For drawing depth prepass for dynamic lit translucent scene prims with dynamic relevance.
	TDynamicPrimitiveDrawer<TDynamicLitTranslucencyDepthDrawingPolicyFactory<FALSE> > LitTranslucencyDepthDrawer(
		&View,
		DPGIndex,
		TDynamicLitTranslucencyDepthDrawingPolicyFactory<FALSE>::ContextType(),
		FALSE,
		FALSE,
		FALSE,
		TRUE
		);		


	// Draw depth-only prims
	for( INT PrimIdx=0; PrimIdx < LitTranslucencyDepthPrepassPrims.Num(); PrimIdx++ )
	{
		FPrimitiveSceneInfo* PrimitiveSceneInfo = LitTranslucencyDepthPrepassPrims(PrimIdx);
		const FPrimitiveViewRelevance& ViewRelevance = View.PrimitiveViewRelevanceMap(PrimitiveSceneInfo->Id);

		// Render dynamic scene prim
		if( ViewRelevance.bDynamicRelevance )
		{
			LitTranslucencyDepthDrawer.SetPrimitive(PrimitiveSceneInfo);
			PrimitiveSceneInfo->Proxy->DrawDynamicElements(
				&LitTranslucencyDepthDrawer,
				&View,
				DPGIndex
				);
		}
		// Render static scene prim
		if( ViewRelevance.bStaticRelevance )
		{
			// Render static meshes from static scene prim
			for( INT StaticMeshIdx=0; StaticMeshIdx < PrimitiveSceneInfo->StaticMeshes.Num(); StaticMeshIdx++ )
			{
				FStaticMesh& StaticMesh = PrimitiveSceneInfo->StaticMeshes(StaticMeshIdx);
				if (View.StaticMeshVisibilityMap(StaticMesh.Id)
					// Only render static mesh elements using translucent materials
					&& StaticMesh.IsTranslucent() )
				{
					bDirty |= TDynamicLitTranslucencyDepthDrawingPolicyFactory<FALSE>::DrawStaticMesh(
						View,
						TDynamicLitTranslucencyDepthDrawingPolicyFactory<FALSE>::ContextType(),
						StaticMesh,
						FALSE,
						PrimitiveSceneInfo,
						StaticMesh.HitProxyId
						);
				}
			}
		}
	}

	return bDirty;
}

/**
* Render Lit Translucent prims that need a post-rendering depth pass
* @param ViewInfo - current view used to draw items
* @param DPGIndex - current DPG used to draw items
* @return TRUE if anything was drawn
*/
UBOOL FTranslucentPrimSet::DrawPostpass(
	const FViewInfo& View,
	UINT DPGIndex
	)
{
	UBOOL bDirty=FALSE;

	// For post-render drawing of depth for dynamic lit translucent scene prims with dynamic relevance.
	TDynamicPrimitiveDrawer<TDynamicLitTranslucencyDepthDrawingPolicyFactory<TRUE> > LitTranslucencyDepthDrawer(
		&View,
		DPGIndex,
		TDynamicLitTranslucencyDepthDrawingPolicyFactory<TRUE>::ContextType(),
		FALSE,
		FALSE,
		FALSE,
		TRUE
		);		


	// Draw depth-only prims
	for( INT PrimIdx=0; PrimIdx < LitTranslucencyDepthPostpassPrims.Num(); PrimIdx++ )
	{
		FPrimitiveSceneInfo* PrimitiveSceneInfo = LitTranslucencyDepthPostpassPrims(PrimIdx);
		const FPrimitiveViewRelevance& ViewRelevance = View.PrimitiveViewRelevanceMap(PrimitiveSceneInfo->Id);

		// Render dynamic scene prim
		if( ViewRelevance.bDynamicRelevance )
		{
			LitTranslucencyDepthDrawer.SetPrimitive(PrimitiveSceneInfo);
			PrimitiveSceneInfo->Proxy->DrawDynamicElements(
				&LitTranslucencyDepthDrawer,
				&View,
				DPGIndex
				);
		}
		// Render static scene prim
		if( ViewRelevance.bStaticRelevance )
		{
			// Render static meshes from static scene prim
			for( INT StaticMeshIdx=0; StaticMeshIdx < PrimitiveSceneInfo->StaticMeshes.Num(); StaticMeshIdx++ )
			{
				FStaticMesh& StaticMesh = PrimitiveSceneInfo->StaticMeshes(StaticMeshIdx);
				if (View.StaticMeshVisibilityMap(StaticMesh.Id)
					// Only render static mesh elements using translucent materials
					&& StaticMesh.IsTranslucent() )
				{
					bDirty |= TDynamicLitTranslucencyDepthDrawingPolicyFactory<TRUE>::DrawStaticMesh(
						View,
						TDynamicLitTranslucencyDepthDrawingPolicyFactory<TRUE>::ContextType(),
						StaticMesh,
						FALSE,
						PrimitiveSceneInfo,
						StaticMesh.HitProxyId
						);
				}
			}
		}
	}

	// Mark dirty if dynamic drawer rendered
	bDirty |= LitTranslucencyDepthDrawer.IsDirty();

	return bDirty;
}


/**
* Render Soft masked prims depth pass
* @param ViewInfo - current view used to draw items
* @param DPGIndex - current DPG used to draw items
* @return TRUE if anything was drawn
*/
UBOOL FTranslucentPrimSet::DrawSoftMaskedDepth(
	const FViewInfo& View,
	UINT DPGIndex 
	)
{
	UBOOL bDirty = FALSE;

	TDynamicPrimitiveDrawer<FDepthDrawingPolicyFactory> Drawer(&View, DPGIndex, FDepthDrawingPolicyFactory::ContextType(DDM_SoftMaskedOnly, TRUE), TRUE);

	for( INT PrimIdx=0; PrimIdx < SoftMaskedSortedPrims.Num(); PrimIdx++ )
	{
		FDepthSortedPrim &PrimRef = SoftMaskedSortedPrims(PrimIdx); 
		FPrimitiveSceneInfo* PrimitiveSceneInfo = PrimRef.PrimitiveSceneInfo;
		const FPrimitiveViewRelevance& ViewRelevance = View.PrimitiveViewRelevanceMap(PrimitiveSceneInfo->Id);

		// Render dynamic scene prim
		if( ViewRelevance.bDynamicRelevance )
		{
			Drawer.SetPrimitive(PrimitiveSceneInfo);
			PrimitiveSceneInfo->Proxy->DrawDynamicElements(
				&Drawer,
				&View,
				DPGIndex
				);
			bDirty |= Drawer.IsDirty();
		}
		// Render static scene prim
		if( ViewRelevance.bStaticRelevance )
		{
			// Render static meshes from static scene prim
			for( INT StaticMeshIdx=0; StaticMeshIdx < PrimitiveSceneInfo->StaticMeshes.Num(); StaticMeshIdx++ )
			{
				FStaticMesh& StaticMesh = PrimitiveSceneInfo->StaticMeshes(StaticMeshIdx);
				if (View.StaticMeshVisibilityMap(StaticMesh.Id)
					&& StaticMesh.IsSoftMasked() )
				{
					bDirty |= FDepthDrawingPolicyFactory::DrawStaticMesh(
						View,
						FDepthDrawingPolicyFactory::ContextType(DDM_AllOccluders,TRUE),
						StaticMesh,
						FALSE,
						PrimitiveSceneInfo,
						StaticMesh.HitProxyId
						);
				}
			}
		}
	}

	return bDirty;
}



/**
* Render Soft masked prims after depth pass, sorted back to front
* @param ViewInfo - current view used to draw items
* @param DPGIndex - current DPG used to draw items
* @return TRUE if anything was drawn
*/
UBOOL FTranslucentPrimSet::DrawSoftMaskedBase(
	const FViewInfo& View,
	UINT DPGIndex
	)
{
	UBOOL bDirty = FALSE;
	UBOOL bRenderingToLowResTranslucencyBuffer = FALSE;
	UBOOL bAllowDownsampling = FALSE;
	UBOOL bRenderingToDoFBlurBuffer = FALSE;
	const FProjectedShadowInfo* TranslucentPreShadowInfo = NULL;

	// For post-render drawing of depth for dynamic lit translucent scene prims with dynamic relevance.
	TDynamicPrimitiveDrawer<FTranslucencyDrawingPolicyFactory> Drawer(
		&View,
		DPGIndex,
		FTranslucencyDrawingPolicyFactory::ContextType(bRenderingToLowResTranslucencyBuffer,bAllowDownsampling,bRenderingToDoFBlurBuffer,TranslucentPreShadowInfo),
		FALSE,
		FALSE,
		FALSE,
		TRUE
		);		

	for( INT PrimIdx=0; PrimIdx < SoftMaskedSortedPrims.Num(); PrimIdx++ )
	{
		FDepthSortedPrim &PrimRef = SoftMaskedSortedPrims(PrimIdx); 
		FPrimitiveSceneInfo* PrimitiveSceneInfo = PrimRef.PrimitiveSceneInfo;
		const FPrimitiveViewRelevance& ViewRelevance = View.PrimitiveViewRelevanceMap(PrimitiveSceneInfo->Id);

		// Render dynamic scene prim
		if( ViewRelevance.bDynamicRelevance )
		{
			Drawer.SetPrimitive(PrimitiveSceneInfo);
			PrimitiveSceneInfo->Proxy->DrawDynamicElements(
				&Drawer,
				&View,
				DPGIndex
				);
			bDirty |= Drawer.IsDirty();
		}
		// Render static scene prim
		if( ViewRelevance.bStaticRelevance )
		{
			// Render static meshes from static scene prim
			for( INT StaticMeshIdx=0; StaticMeshIdx < PrimitiveSceneInfo->StaticMeshes.Num(); StaticMeshIdx++ )
			{
				FStaticMesh& StaticMesh = PrimitiveSceneInfo->StaticMeshes(StaticMeshIdx);
				if (View.StaticMeshVisibilityMap(StaticMesh.Id)
					&& StaticMesh.IsSoftMasked() )
				{
					bDirty |= FTranslucencyDrawingPolicyFactory::DrawStaticMesh(
						View,
						FTranslucencyDrawingPolicyFactory::ContextType(bRenderingToLowResTranslucencyBuffer,bAllowDownsampling,bRenderingToDoFBlurBuffer,TranslucentPreShadowInfo),
						StaticMesh,
						TRUE,
						PrimitiveSceneInfo,
						StaticMesh.HitProxyId
						);
				}
			}
		}
	}

	return bDirty;
}

/**
* Add a new primitive to the list of sorted prims
* @param PrimitiveSceneInfo - primitive info to add. Origin of bounds is used for sort.
* @param ViewInfo - used to transform bounds to view space
* @param bUsesSceneColor - primitive samples from scene color
* @param bNeedsDepthPrepass - primitive needs a depth prepass (for Opacity=1.0 pixels)
* @param bNeedsDepthPostpass - primitive needs a post-render pass (for Opacity>0.0 pixels)
*/
void FTranslucentPrimSet::AddScenePrimitive(
	FPrimitiveSceneInfo* PrimitiveSceneInfo,
	const FViewInfo& ViewInfo, 
	UBOOL bUsesSceneColor, 
	UBOOL bSceneTextureRenderBehindTranslucency,
	UBOOL bNeedsDepthPrepass, 
	UBOOL bNeedsDepthPostpass, 
	UBOOL bUseSeparateTranslucency)
{
	FLOAT SortKey=0.f;
	FFogVolumeDensitySceneInfo** FogDensityInfoRef = PrimitiveSceneInfo->Scene->FogVolumes.Find(PrimitiveSceneInfo->Component);
	UBOOL bIsFogVolume = FogDensityInfoRef != NULL;
	if (bIsFogVolume)
	{
		const FFogVolumeDensitySceneInfo* FogDensityInfo = *FogDensityInfoRef;
		check(FogDensityInfo);
		if (FogDensityInfo->bAffectsTranslucency)
		{
			//sort by view space depth + primitive radius, so that intersecting translucent objects are drawn first,
			//which is needed for fogging the translucent object.
			SortKey = ViewInfo.ViewMatrix.TransformFVector(PrimitiveSceneInfo->Bounds.Origin).Z + 0.7f * PrimitiveSceneInfo->Bounds.SphereRadius;
		}
		else
		{
			//sort based on view space depth
			SortKey = ViewInfo.ViewMatrix.TransformFVector(PrimitiveSceneInfo->Bounds.Origin).Z;
		}
	}
	else
	{
		//sort based on view space depth
		SortKey = ViewInfo.ViewMatrix.TransformFVector(PrimitiveSceneInfo->Bounds.Origin).Z;

		PrimitiveSceneInfo->FogVolumeSceneInfo = NULL;
		INT DPGIndex = PrimitiveSceneInfo->Proxy->GetDepthPriorityGroup(&ViewInfo);
		FLOAT LargestFogVolumeRadius = 0.0f;
		//find the largest fog volume this translucent object is intersecting with
		for( TMap<const UPrimitiveComponent*, FFogVolumeDensitySceneInfo*>::TIterator FogVolumeIt(PrimitiveSceneInfo->Scene->FogVolumes); FogVolumeIt; ++FogVolumeIt )
		{
			const UPrimitiveComponent* FogVolumePrimComponent = FogVolumeIt.Key();
			FFogVolumeDensitySceneInfo* FogVolumeDensityInfo = FogVolumeIt.Value();
			if (FogVolumePrimComponent 
				&& FogVolumeDensityInfo 
				&& FogVolumeDensityInfo->bAffectsTranslucency
				&& FogVolumeDensityInfo->DPGIndex == DPGIndex)
			{
				const FLOAT FogVolumeRadius = FogVolumePrimComponent->Bounds.SphereRadius;
				const FLOAT TranslucentObjectRadius = PrimitiveSceneInfo->Bounds.SphereRadius;
				if (FogVolumeRadius > LargestFogVolumeRadius)
				{
					const FLOAT DistSquared = (FogVolumePrimComponent->Bounds.Origin - PrimitiveSceneInfo->Bounds.Origin).SizeSquared();
					if (DistSquared < FogVolumeRadius * FogVolumeRadius + TranslucentObjectRadius * TranslucentObjectRadius)
					{
						LargestFogVolumeRadius = FogVolumeRadius;
						PrimitiveSceneInfo->FogVolumeSceneInfo = FogVolumeDensityInfo;
					}
				}
			}
		}
	}

	if( bUseSeparateTranslucency )
	{
		// add to list of translucent prims that use scene color
		new(SortedSeparateTranslucencyPrims) FSortedPrim(PrimitiveSceneInfo,SortKey,PrimitiveSceneInfo->TranslucencySortPriority);
	}
	else
	{
		if( bUsesSceneColor )
		{
			if (bSceneTextureRenderBehindTranslucency)
			{
				// add to list of translucent prims that use scene color
				new(SortedPreSceneColorPrims) FSortedPrim(PrimitiveSceneInfo,SortKey,PrimitiveSceneInfo->TranslucencySortPriority);
			}
			else
			{
				// add to list of translucent prims that use scene color
				new(SortedSceneColorPrims) FSortedPrim(PrimitiveSceneInfo,SortKey,PrimitiveSceneInfo->TranslucencySortPriority);
			}
		}
		else
		{
			// add to list of translucent prims
			new(SortedPrims) FSortedPrim(PrimitiveSceneInfo,SortKey,PrimitiveSceneInfo->TranslucencySortPriority);
		}
	}

	if( bNeedsDepthPrepass )
	{
		LitTranslucencyDepthPrepassPrims.AddItem(PrimitiveSceneInfo);
	}

	if( bNeedsDepthPostpass )
	{
		LitTranslucencyDepthPostpassPrims.AddItem(PrimitiveSceneInfo);
	}
}

/**
* Add a new primitive to the list of sorted prims
* @param PrimitiveSceneInfo - primitive info to add. Origin of bounds is used for sort.
*/
void FTranslucentPrimSet::AddScenePrimitiveSoftMasked(FPrimitiveSceneInfo* PrimitiveSceneInfo, const FViewInfo& ViewInfo)
{
	//sort based on view space depth
	FLOAT SortKey = ViewInfo.ViewMatrix.TransformFVector(PrimitiveSceneInfo->Bounds.Origin).Z;

	new(SoftMaskedSortedPrims) FDepthSortedPrim(PrimitiveSceneInfo,SortKey);
}

/**
* Sort any primitives that were added to the set back-to-front
*/
void FTranslucentPrimSet::SortPrimitives()
{
	// sort prims based on depth
	Sort<USE_COMPARE_CONSTREF(FSortedPrim,TranslucentRender)>(&SortedPreSceneColorPrims(0),SortedPreSceneColorPrims.Num());
	Sort<USE_COMPARE_CONSTREF(FSortedPrim,TranslucentRender)>(&SortedPrims(0),SortedPrims.Num());
	Sort<USE_COMPARE_CONSTREF(FSortedPrim,TranslucentRender)>(&SortedSceneColorPrims(0),SortedSceneColorPrims.Num());
	Sort<USE_COMPARE_CONSTREF(FSortedPrim,TranslucentRender)>(&SortedSeparateTranslucencyPrims(0),SortedSeparateTranslucencyPrims.Num());
	Sort<USE_COMPARE_CONSTREF(FDepthSortedPrim,TranslucentRender)>(&SoftMaskedSortedPrims(0),SoftMaskedSortedPrims.Num());
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
// FSceneRenderer::RenderTranslucency
//
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

/**
 * Renders the scene's translucency.
 *
 * @param	DPGIndex	Current DPG used to draw items.
 * @return				TRUE if anything was drawn.
 */
UBOOL FSceneRenderer::RenderTranslucency(UINT DPGIndex)
{
	SCOPED_DRAW_EVENT(EventTranslucent)(DEC_SCENE_ITEMS,TEXT("Translucency"));

#if PS3 && !USE_NULL_RHI
	extern UBOOL GEnableDrawCounter;
	extern UBOOL GTriggerDrawCounter;
	if ( GEnableDrawCounter )
	{
		GTriggerDrawCounter = TRUE;
	}
#endif

	UBOOL bRenderPrepass=FALSE;
	UBOOL bRender=FALSE;
	for(INT ViewIndex = 0;ViewIndex < Views.Num();ViewIndex++)
	{
		const FViewInfo& View = Views(ViewIndex);
		const UBOOL bViewHasTranslucentViewMeshElements = View.bHasTranslucentViewMeshElements & (1<<DPGIndex);
		if( View.TranslucentPrimSet[DPGIndex].NumPrims() > 0 || bViewHasTranslucentViewMeshElements )
		{
			bRender=TRUE;
			if( bRender && bRenderPrepass )
				break;
		}
		if( View.TranslucentPrimSet[DPGIndex].NumDepthPrepassPrims() > 0 )
		{
			bRenderPrepass=TRUE;
			if( bRender && bRenderPrepass )
				break;
		}
	}

	UBOOL bDirty = FALSE;
	if( bRender )
	{
		// Render prepass
		if( bRenderPrepass )
		{
			GSceneRenderTargets.BeginRenderingPrePass();

			for(INT ViewIndex = 0;ViewIndex < Views.Num();ViewIndex++)
			{
				FViewInfo& View = Views(ViewIndex);
				if( View.TranslucentPrimSet[DPGIndex].NumDepthPrepassPrims() == 0 )
				{
					continue;
				}

				SCOPED_CONDITIONAL_DRAW_EVENT(EventView,Views.Num() > 1)(DEC_SCENE_ITEMS,TEXT("PrePassView%d"),ViewIndex);

				// viewport to match view size
				RHISetViewport(View.RenderTargetX,View.RenderTargetY,0.0f,View.RenderTargetX + View.RenderTargetSizeX,View.RenderTargetY + View.RenderTargetSizeY,1.0f);
				RHISetViewParameters(View);
				RHISetMobileHeightFogParams(View.HeightFogParams);

				// Opaque blending, depth tests and writes.
				RHISetBlendState(TStaticBlendState<>::GetRHI());
				RHISetDepthState(TStaticDepthState<TRUE,CF_LessEqual>::GetRHI());

				bDirty |= View.TranslucentPrimSet[DPGIndex].DrawPrepass(View,DPGIndex);
			}

			GSceneRenderTargets.FinishRenderingPrePass();
		}

		//reset the fog apply stencil index for this frame
		ResetFogVolumeIndex();

		for(INT ViewIndex = 0;ViewIndex < Views.Num();ViewIndex++)
		{
			SCOPED_CONDITIONAL_DRAW_EVENT(EventView,Views.Num() > 1)(DEC_SCENE_ITEMS,TEXT("View%d"),ViewIndex);

			const FViewInfo& View = Views(ViewIndex);

			// begin by assuming we will resolve the entire view family
			FResolveRect ResolveRect = FResolveRect(0, 0, FamilySizeX, FamilySizeY);

			UBOOL bRenderSceneColorMaterials = FALSE;
			if (View.TranslucentPrimSet[DPGIndex].NumSceneColorPrims() > 0 || View.TranslucentPrimSet[DPGIndex].NumPreSceneColorPrims() > 0)
			{
				bRenderSceneColorMaterials = bRender;
				// when enabled, determine the minimal screen space area to work in
				if (GRenderMinimalTranslucency)
				{
					FIntRect PixelRect;
					if (ComputeTranslucencyResolveRectangle(DPGIndex, PixelRect))
					{
						// update the custom resolve parameters
						ResolveRect.X1 = PixelRect.Min.X;
						ResolveRect.X2 = PixelRect.Max.X;
						ResolveRect.Y1 = PixelRect.Min.Y;
						ResolveRect.Y2 = PixelRect.Max.Y;
					}
					else
					{
						// if no custom bounds were found, assume we do not need to do any further work
						bRenderSceneColorMaterials = FALSE;
					}
				}
			}

			if (View.TranslucentPrimSet[DPGIndex].NumPreSceneColorPrims() > 0
				&& bRenderSceneColorMaterials)
			{
				// resolve scene color
				GSceneRenderTargets.SaveSceneColorRaw(TRUE, ResolveRect);
			}

			GSceneRenderTargets.BeginRenderingTranslucency(View, FALSE, FALSE);

			if (View.TranslucentPrimSet[DPGIndex].NumPreSceneColorPrims() > 0
				&& bRenderSceneColorMaterials)
			{
				if (GRenderMinimalTranslucency)
				{
					// Add a scissor rect to match the previously resolved area
					// We do this to prevent primitives with innacurate bounds from rendering outside the resolved area.
					// In non-final builds, we allow the out-of-bounds rendering to occur, helping visually identify these primitives.
					RHISetScissorRect(TRUE, ResolveRect.X1, ResolveRect.Y1, ResolveRect.X2, ResolveRect.Y2);
				}

				// Draw only translucent prims that read from scene color, and that should be rendered before everything else
				bDirty |= View.TranslucentPrimSet[DPGIndex].Draw(View,*this,DPGIndex,0);

				if (GRenderMinimalTranslucency)
				{
					// clear the scissor rect
					RHISetScissorRect(FALSE, 0, 0, 0, 0);
				}
			}
			
			UBOOL bRenderingToLowResTranslucencyBuffer = FALSE;
			UBOOL bAllowDownsampling = FALSE;
			UBOOL bRenderingToDoFBlurBuffer = FALSE;
			const FProjectedShadowInfo* TranslucentPreShadowInfo = NULL;

			// Draw the view's mesh elements with the translucent drawing policy.
			bDirty |= DrawViewElements<FTranslucencyDrawingPolicyFactory>(View,FTranslucencyDrawingPolicyFactory::ContextType(bRenderingToLowResTranslucencyBuffer,bAllowDownsampling,bRenderingToDoFBlurBuffer,TranslucentPreShadowInfo),DPGIndex,FALSE);

			// Draw only translucent prims that don't read from scene color
			bDirty |= View.TranslucentPrimSet[DPGIndex].Draw(View,*this,DPGIndex,1);

			if (View.TranslucentPrimSet[DPGIndex].NumSceneColorPrims() > 0
				&& bRenderSceneColorMaterials)
			{
				// resolve scene color
				GSceneRenderTargets.SaveSceneColorRaw(TRUE, ResolveRect);
				
				// Restore states changed by the resolve
				GSceneRenderTargets.BeginRenderingTranslucency(View, FALSE, FALSE);

				if (GRenderMinimalTranslucency)
				{
					// Add a scissor rect to match the previously resolved area
					// We do this to prevent primitives with innacurate bounds from rendering outside the resolved area.
					// In non-final builds, we allow the out-of-bounds rendering to occur, helping visually identify these primitives.
					RHISetScissorRect(TRUE, ResolveRect.X1, ResolveRect.Y1, ResolveRect.X2, ResolveRect.Y2);
				}
				
				// Draw only translucent prims that read from scene color
				bDirty |= View.TranslucentPrimSet[DPGIndex].Draw(View,*this,DPGIndex,2);

				if (GRenderMinimalTranslucency)
				{
					// clear the scissor rect
					RHISetScissorRect(FALSE, 0, 0, 0, 0);
				}
			}

			if (View.TranslucentPrimSet[DPGIndex].NumSeparateTranslucencyPrims() > 0)
			{
				GSceneRenderTargets.BeginRenderingSeparateTranslucency(View);

				// Draw only translucent prims that are in the SeparateTranslucency pass
				bDirty |= View.TranslucentPrimSet[DPGIndex].Draw(View,*this,DPGIndex,3);

				GSceneRenderTargets.FinishRenderingSeparateTranslucency();
			}
		}
	}

	bDirty |= RenderPostTranslucencyDepths(DPGIndex);

#if PS3 && !USE_NULL_RHI
	GTriggerDrawCounter = FALSE;
#endif

#if XBOX
	if (DPGIndex == SDPG_World)
	{
		for (INT ViewIndex = 0;ViewIndex < Views.Num();ViewIndex++)
		{
			FViewInfo& View = Views(ViewIndex);
			if ((View.Family->ShowFlags & SHOW_TranslucencyDoF) != 0 && View.bRenderedToDoFBlurBuffer)
			{
				RHICopyToResolveTarget(GSceneRenderTargets.GetDoFBlurBufferSurface(), FALSE, FResolveParams());
				break;
			}
		}
	}
#endif

	return bDirty;
}


/** 
* Renders any depths for pixels touched by lit translucent objects, for correct fog and DoF.
*
* @param	DPGIndex	Current DPG used to draw items.
* @return				TRUE if anything was drawn.
*/
UBOOL FSceneRenderer::RenderPostTranslucencyDepths(UINT DPGIndex)
{
	UBOOL bRender=FALSE;
	for(INT ViewIndex = 0;ViewIndex < Views.Num();ViewIndex++)
	{
		const FViewInfo& View = Views(ViewIndex);
		if( View.TranslucentPrimSet[DPGIndex].NumDepthPostpassPrims() > 0 )
		{
			bRender=TRUE;
			break;
		}
	}

	UBOOL bDirty = FALSE;
	if( bRender )
	{
		GSceneRenderTargets.BeginRenderingPostTranslucencyDepth();

		for(INT ViewIndex = 0;ViewIndex < Views.Num();ViewIndex++)
		{
			FViewInfo& View = Views(ViewIndex);
			if( View.TranslucentPrimSet[DPGIndex].NumDepthPostpassPrims() == 0 )
			{
				continue;
			}

			SCOPED_CONDITIONAL_DRAW_EVENT(EventView,Views.Num() > 1)(DEC_SCENE_ITEMS,TEXT("PostTranslucencyDepthView%d"),ViewIndex);

			// viewport to match view size
			RHISetViewport(View.RenderTargetX,View.RenderTargetY,0.0f,View.RenderTargetX + View.RenderTargetSizeX,View.RenderTargetY + View.RenderTargetSizeY,1.0f);
			RHISetViewParameters(View);
			RHISetMobileHeightFogParams(View.HeightFogParams);

			// Opaque blending, depth tests and writes.
			RHISetBlendState(TStaticBlendState<>::GetRHI());
			RHISetDepthState(TStaticDepthState<TRUE,CF_LessEqual>::GetRHI());

			bDirty |= View.TranslucentPrimSet[DPGIndex].DrawPostpass(View,DPGIndex);
		}

		GSceneRenderTargets.FinishRenderingPostTranslucencyDepth(DPGIndex==SDPG_World && bDirty);
	}

	return bDirty;
}


/** 
* Renders soft masked objects depth pass (only required on hardware where we cannot access the native z buffer).
*
* @param	DPGIndex	Current DPG used to draw items.
* @return				TRUE if anything was drawn.
*/
UBOOL FSceneRenderer::RenderSoftMaskedDepth(UINT DPGIndex)
{
	// On PC we need to setup depth in the alpha channel and because we do blending
	// with the alpha value we need this additional pass.
	check(IsPCPlatform(GRHIShaderPlatform));

	UBOOL bDirty = FALSE;

	for(INT ViewIndex = 0;ViewIndex < Views.Num();ViewIndex++)
	{
		FViewInfo& View = Views(ViewIndex);
		if( View.TranslucentPrimSet[DPGIndex].NumSoftMaskedSortedPrims() == 0 )
		{
			continue;
		}

		SCOPED_CONDITIONAL_DRAW_EVENT(EventView,Views.Num() > 1)(DEC_SCENE_ITEMS,TEXT("SoftMaskedDepthView%d"),ViewIndex);

		// viewport to match view size
		RHISetViewport(View.RenderTargetX,View.RenderTargetY,0.0f,View.RenderTargetX + View.RenderTargetSizeX,View.RenderTargetY + View.RenderTargetSizeY,1.0f);
		RHISetViewParameters(View);
		RHISetMobileHeightFogParams(View.HeightFogParams);

		RHISetDepthState(TStaticDepthState<TRUE,CF_LessEqual>::GetRHI());
		bDirty |= View.TranslucentPrimSet[DPGIndex].DrawSoftMaskedDepth(View, DPGIndex);
	}

	return bDirty;
}



/** 
* Renders soft masked objects as alpha transparent, sorted back to front.
*
* @param	DPGIndex	Current DPG used to draw items.
* @return				TRUE if anything was drawn.
*/
UBOOL FSceneRenderer::RenderSoftMaskedBase(UINT DPGIndex)
{
	SCOPED_DRAW_EVENT(EventRenderSoftMasked)(DEC_SCENE_ITEMS,TEXT("RenderSoftMasked"));
	SCOPE_CONDITIONAL_CYCLE_COUNTER(STAT_SoftMaskedDrawTime, !bIsSceneCapture);

	UBOOL bDirty = FALSE;
	UBOOL bChangedGPRAllocation = FALSE;

	for(INT ViewIndex = 0;ViewIndex < Views.Num();ViewIndex++)
	{
		FViewInfo& View = Views(ViewIndex);
		if( View.TranslucentPrimSet[DPGIndex].NumSoftMaskedSortedPrims() == 0 )
		{
			continue;
		}

		SCOPED_CONDITIONAL_DRAW_EVENT(EventView,Views.Num() > 1)(DEC_SCENE_ITEMS,TEXT("SoftMaskedBaseView%d"),ViewIndex);

		// viewport to match view size
		RHISetViewport(View.RenderTargetX,View.RenderTargetY,0.0f,View.RenderTargetX + View.RenderTargetSizeX,View.RenderTargetY + View.RenderTargetSizeY,1.0f);
		RHISetViewParameters(View);
		RHISetMobileHeightFogParams(View.HeightFogParams);

		RHISetDepthState(TStaticDepthState<FALSE,CF_LessEqual>::GetRHI());

		if (!bChangedGPRAllocation && View.TranslucentPrimSet[DPGIndex].NumSoftMaskedSortedPrims() > 0)
		{
			extern INT GBasePassMaskedPixelGPRs;
			RHISetShaderRegisterAllocation(128 - GBasePassMaskedPixelGPRs, GBasePassMaskedPixelGPRs);
			bChangedGPRAllocation = TRUE;
		}

		bDirty |= View.TranslucentPrimSet[DPGIndex].DrawSoftMaskedBase(View, DPGIndex);
	}

	if (bChangedGPRAllocation)
	{
		RHISetShaderRegisterAllocation(64, 64);
	}

	return bDirty;
}

#endif
