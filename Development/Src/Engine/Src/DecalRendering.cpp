/*=============================================================================
	DecalRendering.cpp: High-level decal rendering implementation.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ScenePrivate.h"

DECLARE_STATS_GROUP(TEXT("DECALS"),STATGROUP_Decals);
DECLARE_CYCLE_STAT(TEXT("Attach Time"),STAT_DecalAttachTime,STATGROUP_Decals);
DECLARE_CYCLE_STAT(TEXT("  BSP Attach Time"),STAT_DecalBSPAttachTime,STATGROUP_Decals);
DECLARE_CYCLE_STAT(TEXT("  Static Mesh Attach Time"),STAT_DecalStaticMeshAttachTime,STATGROUP_Decals);
DECLARE_CYCLE_STAT(TEXT("  Terrain Attach Time"),STAT_DecalTerrainAttachTime,STATGROUP_Decals);
DECLARE_CYCLE_STAT(TEXT("  Skeletal Mesh Attach Time"),STAT_DecalSkeletalMeshAttachTime,STATGROUP_Decals);
DECLARE_CYCLE_STAT(TEXT(" HitComponent Attach Time"),STAT_DecalHitComponentAttachTime,STATGROUP_Decals);
DECLARE_CYCLE_STAT(TEXT(" HitNode Attach Time"),STAT_DecalHitNodeAttachTime,STATGROUP_Decals);
DECLARE_CYCLE_STAT(TEXT(" MultiComponent Attach Time"),STAT_DecalMultiComponentAttachTime,STATGROUP_Decals);
DECLARE_CYCLE_STAT(TEXT(" ReceiverImages Attach Time"),STAT_DecalReceiverImagesAttachTime,STATGROUP_Decals);

/** Decal stats */
DECLARE_DWORD_COUNTER_STAT(TEXT("Decal Triangles"),STAT_DecalTriangles,STATGROUP_Decals);
DECLARE_DWORD_COUNTER_STAT(TEXT("Decal Draw Calls"),STAT_DecalDrawCalls,STATGROUP_Decals);
DECLARE_CYCLE_STAT(TEXT("Decal Render Time Unlit Total"),STAT_DecalRenderUnlitTime,STATGROUP_Decals);
DECLARE_CYCLE_STAT(TEXT("Decal Render Time Lit Total"),STAT_DecalRenderLitTime,STATGROUP_Decals);
DECLARE_CYCLE_STAT(TEXT("Decal Render Time BSP Dynamic"),STAT_DecalRenderDynamicBSPTime,STATGROUP_Decals);
DECLARE_CYCLE_STAT(TEXT("Decal Render Time SM Dynamic"),STAT_DecalRenderDynamicSMTime,STATGROUP_Decals);
DECLARE_CYCLE_STAT(TEXT("Decal Render Time Terrain Dynamic"),STAT_DecalRenderDynamicTerrainTime,STATGROUP_Decals);
DECLARE_CYCLE_STAT(TEXT("Decal Render Time Skel Mesh Dynamic"),STAT_DecalRenderDynamicSkelTime,STATGROUP_Decals);

void FDecalState::TransformFrustumVerts(const FMatrix& FrustumVertexTransform)
{
	for (INT Index = 0; Index < ARRAY_COUNT(FrustumVerts); ++Index)
	{
		FrustumVerts[Index] = FrustumVertexTransform.TransformFVector(FrustumVerts[Index]);
	}
}

/**
 * Computes an axis-aligned bounding box of the decal frustum vertices projected to the screen.
 *
 * @param		SceneView				Scene projection
 * @param		OutMin					[out] Min vertex of the screen AABB.
 * @param		OutMax					[out] Max vertex of the screen AABB.
 * @param		FrustumVertexTransform	A transform applied to the frustum verts before screen projection.
 * @return								FALSE if the AABB has zero area, TRUE otherwise.
 */
UBOOL FDecalState::QuadToClippedScreenSpaceAABB(const FSceneView* SceneView, FVector2D& OutMin, FVector2D& OutMax, const FMatrix& FrustumVertexTransform) const
{
#if UE3_RETAIL_TD
	const FVector2D MinView(0.0f, 0.0f);
#else
	const FVector2D MinView(SceneView->ClipX, SceneView->ClipY);
#endif
	const FVector2D MaxView(MinView.X + SceneView->SizeX, MinView.Y + SceneView->SizeY);

	enum {
		Front        = 0x01,
		Back         = 0x02,
		FrontAndBack = Front | Back,
	};

	FVector4 ScreenPoints[8];
	INT Sides[8];
	INT TotalSide = 0;

	// Transform decal frustum verts to screen space and classify sidedness w.r.t the near clipping plane.
	for ( INT Index = 0 ; Index < 8 ; ++Index )
	{
		ScreenPoints[Index] = SceneView->WorldToScreen( FrustumVertexTransform.TransformFVector(FrustumVerts[Index]) );
		Sides[Index] = (ScreenPoints[Index].W > SceneView->NearClippingDistance) ? Front : Back;
		TotalSide |= Sides[Index];
	}

	// Return if all verts project behind the near clipping plane.
	if ( TotalSide == Back )
	{
		return FALSE;
	}

	FVector2D MinCorner(FLT_MAX, FLT_MAX);
	FVector2D MaxCorner(-FLT_MAX, -FLT_MAX);

	const FLOAT HalfWidth  = SceneView->SizeX * 0.5f;
	const FLOAT HalfHeight = SceneView->SizeY * 0.5f;

	const FLOAT X = MinView.X + HalfWidth;
	const FLOAT Y = MinView.Y + HalfHeight;

	// If all verts project in front of the near clipping plane . . .
	if (TotalSide == Front)
	{
		for ( INT Index = 0 ; Index < 8 ; ++Index )
		{
			const FLOAT InvW = 1.0f / ScreenPoints[Index].W;
			const FVector2D Pixel(
			X + ScreenPoints[Index].X * InvW * HalfWidth,
			Y - ScreenPoints[Index].Y * InvW * HalfHeight );

			MinCorner.X = Min(Pixel.X, MinCorner.X);
			MinCorner.Y = Min(Pixel.Y, MinCorner.Y);
			MaxCorner.X = Max(Pixel.X, MaxCorner.X);
			MaxCorner.Y = Max(Pixel.Y, MaxCorner.Y);
		}
	}
	else
	// If some verts verts project in front and some project in back . . .
	if (TotalSide == FrontAndBack)
	{
		// decal frustum verts (near)
		// 0 1
		// 3 2

		// decal frustum verts (far)
		// 4 5
		// 7 6

		for ( INT Index = 0 ; Index < 8 ; ++Index )
		{
			// 8 individual points
			if ( Sides[Index] == Front )
			{
				// project from clip space to pixel
				const FLOAT InvW = 1.0f / ScreenPoints[Index].W;
				const FVector2D Pixel(
					X + ScreenPoints[Index].X * InvW * HalfWidth,
					Y - ScreenPoints[Index].Y * InvW * HalfHeight );

				// get min,max screen bounds
				MinCorner.X = Min(Pixel.X, MinCorner.X);
				MinCorner.Y = Min(Pixel.Y, MinCorner.Y);
				MaxCorner.X = Max(Pixel.X, MaxCorner.X);
				MaxCorner.Y = Max(Pixel.Y, MaxCorner.Y);
			}

			const INT NextIndex = (Index & ~3) | ((Index + 1) & 3);

			// 8 edges normal to the projection direction
			if ( (Sides[Index] | Sides[NextIndex]) == FrontAndBack )
			{
				// find intersection point on the near plane for the two points
				const FLOAT T = (SceneView->NearClippingDistance -
					ScreenPoints[Index].W) / (ScreenPoints[NextIndex].W -
					ScreenPoints[Index].W);
				const FVector2D ClipPoint(
					ScreenPoints[Index].X * (1 - T) + ScreenPoints[NextIndex].X * T,
					ScreenPoints[Index].Y * (1 - T) + ScreenPoints[NextIndex].Y * T );

				// project from clip space to pixel
				const FLOAT InvW = 1.0f / SceneView->NearClippingDistance;
				const FVector2D Pixel(
					X + ClipPoint.X * InvW * HalfWidth,
					Y - ClipPoint.Y * InvW * HalfHeight );

				// get min,max screen bounds
				MinCorner.X = Min(Pixel.X, MinCorner.X);
				MinCorner.Y = Min(Pixel.Y, MinCorner.Y);
				MaxCorner.X = Max(Pixel.X, MaxCorner.X);
				MaxCorner.Y = Max(Pixel.Y, MaxCorner.Y);
			}
		}

		for ( INT Index = 0 ; Index < 4 ; ++Index )
		{
			const INT NextIndex = (Index + 4) & 7;

			// 4 remaining edges
			if ( (Sides[Index] | Sides[NextIndex]) == FrontAndBack )
			{
				// find intersection point on the near plane for the two points
				const FLOAT T = (SceneView->NearClippingDistance - ScreenPoints[Index].W) / (ScreenPoints[NextIndex].W - ScreenPoints[Index].W);
				const FVector2D ClipPoint(
					ScreenPoints[Index].X * (1 - T) + ScreenPoints[NextIndex].X * T,
					ScreenPoints[Index].Y * (1 - T) + ScreenPoints[NextIndex].Y * T );

				// project from clip space to pixel
				const FLOAT InvW = 1.0f / SceneView->NearClippingDistance;
				const FVector2D Pixel(
					X + ClipPoint.X * InvW * HalfWidth,
					Y - ClipPoint.Y * InvW * HalfHeight );

				// get min,max screen bounds
				MinCorner.X = Min(Pixel.X, MinCorner.X);
				MinCorner.Y = Min(Pixel.Y, MinCorner.Y);
				MaxCorner.X = Max(Pixel.X, MaxCorner.X);
				MaxCorner.Y = Max(Pixel.Y, MaxCorner.Y);
			}
		}
	}

	OutMin.X = Clamp( MinCorner.X, MinView.X, MaxView.X );
	OutMin.Y = Clamp( MinCorner.Y, MinView.Y, MaxView.Y );

	OutMax.X = Clamp( MaxCorner.X, MinView.X, MaxView.X );
	OutMax.Y = Clamp( MaxCorner.Y, MinView.Y, MaxView.Y );

	return (OutMin.X < OutMax.X) && (OutMin.Y < OutMax.Y);
}

#if UE3_RETAIL_TD
UBOOL FSceneRenderer::RenderDecals(UINT DPGIndex, UBOOL bTranslucentReceiver, UBOOL bPreFog)
{
	UBOOL bHaveDecals = FALSE;
	for (INT ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex)
	{
		if (Views(ViewIndex).VisibleDecalPrimitives[DPGIndex].Num())
		{
			bHaveDecals = TRUE;
			break;
		}
	}
	if (!bHaveDecals)
	{
		return FALSE;
	}

	RHISetDepthState(TStaticDepthState<FALSE,CF_LessEqual>::GetRHI());

	UBOOL bDirty = FALSE;
	for (INT ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex)
	{
		const FViewInfo& View = Views(ViewIndex);
		RHISetViewport(View.RenderTargetX, View.RenderTargetY, 0.0f,
			View.RenderTargetX + View.RenderTargetSizeX, View.RenderTargetY + View.RenderTargetSizeY, 1.0f);
		RHISetViewParameters(View);

		const TArray<const FPrimitiveSceneInfo*,SceneRenderingAllocator>& Primitives = View.VisibleDecalPrimitives[DPGIndex];
		if (!Primitives.Num())
		{
			continue;
		}

		TDynamicPrimitiveDrawer<FBasePassOpaqueDrawingPolicyFactory> BasePassDrawer(
			&View, DPGIndex, FBasePassOpaqueDrawingPolicyFactory::ContextType(), bPreFog);
		TDynamicPrimitiveDrawer<FTranslucencyDrawingPolicyFactory> TranslucencyDrawer(
			&View, DPGIndex, FTranslucencyDrawingPolicyFactory::ContextType(), bPreFog);

		for (INT PrimitiveIndex = 0; PrimitiveIndex < Primitives.Num(); ++PrimitiveIndex)
		{
			const FPrimitiveSceneInfo* Primitive = Primitives(PrimitiveIndex);
			if (!View.PrimitiveVisibilityMap(Primitive->Id) ||
				View.PrimitiveViewRelevanceMap(Primitive->Id).bTranslucentRelevance != bTranslucentReceiver)
			{
				continue;
			}

			BasePassDrawer.SetPrimitive(Primitive);
			TranslucencyDrawer.SetPrimitive(Primitive);
			Primitive->Proxy->DrawDecalElements(&BasePassDrawer, &TranslucencyDrawer, &View, DPGIndex, bTranslucentReceiver);
		}
		bDirty |= BasePassDrawer.IsDirty() || TranslucencyDrawer.IsDirty();
	}
	return bDirty;
}
#else

/**
* Renders the scene's decals
*
* @param DPGIndex - current depth priority group index
* @param bTranslucentPass - if TRUE render translucent decals on opqaue receivers
*							if FALSE render opqaue decals on opaque/translucent receivers
* @return TRUE if anything was rendered to scene color
*/
UBOOL FSceneRenderer::RenderDecals(const FViewInfo& View, UINT DPGIndex, UBOOL bTranslucentPass)
{
	SCOPED_DRAW_EVENT(EventDecals)(DEC_SCENE_ITEMS,TEXT("Decals%s"),bTranslucentPass ? TEXT("Translucent") : TEXT("Opaque"));
	SCOPE_CYCLE_COUNTER(STAT_DecalRenderUnlitTime);	

	UBOOL bDirty = FALSE;

	if( bTranslucentPass )
	{
		// no depth writes for translucent decals
		RHISetDepthState(TStaticDepthState<FALSE,CF_LessEqual>::GetRHI());
	}
	else
	{
		// depth writes enabled for opaque decals
		RHISetDepthState(TStaticDepthState<TRUE,CF_LessEqual>::GetRHI());
	}

	// only render translucent decals on opaque receivers or opaque decals on opaque/translucent receivers
	const FDepthPriorityGroup::EBasePassDrawListType DrawType = 
		bTranslucentPass ? FDepthPriorityGroup::EBasePass_Decals_Translucent : FDepthPriorityGroup::EBasePass_Decals;

	// draw the static draw lists
	bDirty |= Scene->DPGs[DPGIndex].BasePassNoLightMapDrawList[DrawType].DrawVisible(View,View.DecalStaticMeshVisibilityMap);
	bDirty |= Scene->DPGs[DPGIndex].BasePassDirectionalVertexLightMapDrawList[DrawType].DrawVisible(View,View.DecalStaticMeshVisibilityMap);
	bDirty |= Scene->DPGs[DPGIndex].BasePassSimpleVertexLightMapDrawList[DrawType].DrawVisible(View,View.DecalStaticMeshVisibilityMap);
	bDirty |= Scene->DPGs[DPGIndex].BasePassShadowedDynamicLightDirectionalVertexLightMapDrawList[DrawType].DrawVisible(View,View.DecalStaticMeshVisibilityMap);
	bDirty |= Scene->DPGs[DPGIndex].BasePassDirectionalLightMapTextureDrawList[DrawType].DrawVisible(View,View.DecalStaticMeshVisibilityMap);
	bDirty |= Scene->DPGs[DPGIndex].BasePassSimpleLightMapTextureDrawList[DrawType].DrawVisible(View,View.DecalStaticMeshVisibilityMap);
	bDirty |= Scene->DPGs[DPGIndex].BasePassShadowedDynamicLightDirectionalLightMapTextureDrawList[DrawType].DrawVisible(View,View.DecalStaticMeshVisibilityMap);
	bDirty |= Scene->DPGs[DPGIndex].BasePassDistanceFieldShadowedDynamicLightDirectionalLightMapTextureDrawList[DrawType].DrawVisible(View,View.DecalStaticMeshVisibilityMap);
	bDirty |= Scene->DPGs[DPGIndex].BasePassDynamicallyShadowedDynamicLightDrawList[DrawType].DrawVisible(View,View.DecalStaticMeshVisibilityMap);
	bDirty |= Scene->DPGs[DPGIndex].BasePassSHLightAndDynamicLightDrawList[DrawType].DrawVisible(View,View.DecalStaticMeshVisibilityMap);

	if( bTranslucentPass)
	{
		const TArray<const FPrimitiveSceneInfo*,SceneRenderingAllocator>& DPGVisibleDynamicDecalPrimitives = View.VisibleTranslucentDynamicDecalPrimitives[DPGIndex];
		if (DPGVisibleDynamicDecalPrimitives.Num())
		{
			UBOOL bRenderingToLowResTranslucencyBuffer = FALSE;
			UBOOL bAllowDownsampling = FALSE;
			UBOOL bRenderingToDoFBlurBuffer = FALSE;
			const FProjectedShadowInfo* TranslucentPreShadowInfo = NULL;
			// Draw dynamic translucent decals for non-occluded primitives using a translucent drawing policy.
			TDynamicPrimitiveDrawer<FTranslucencyDrawingPolicyFactory> TranslucentDrawer(
				&View,DPGIndex,FTranslucencyDrawingPolicyFactory::ContextType(bRenderingToLowResTranslucencyBuffer,bAllowDownsampling,bRenderingToDoFBlurBuffer,TranslucentPreShadowInfo),TRUE);

			for(INT PrimitiveIndex = 0;PrimitiveIndex < DPGVisibleDynamicDecalPrimitives.Num();PrimitiveIndex++)
			{
				const FPrimitiveSceneInfo* PrimitiveSceneInfo = DPGVisibleDynamicDecalPrimitives(PrimitiveIndex);
				const FPrimitiveViewRelevance& PrimitiveViewRelevance = View.PrimitiveViewRelevanceMap(PrimitiveSceneInfo->Id);

				const UBOOL bVisible = View.PrimitiveVisibilityMap(PrimitiveSceneInfo->Id);
				const UBOOL bRelevantDPG = PrimitiveViewRelevance.GetDPG(DPGIndex) != 0;

				// Only draw decals if the primitive is visible and relevant in the current DPG.				
				if( bVisible && bRelevantDPG)
				{
					UBOOL bDrawOpaqueDecals;
					UBOOL bDrawTransparentDecals;
					GetDrawDecalFilters (PrimitiveViewRelevance.bOpaqueRelevance, PrimitiveViewRelevance.bTranslucentRelevance, FALSE, bDrawOpaqueDecals, bDrawTransparentDecals);

					TranslucentDrawer.SetPrimitive(PrimitiveSceneInfo);
					PrimitiveSceneInfo->Proxy->DrawDynamicDecalElements(
						&TranslucentDrawer,
						&View,
						DPGIndex,
						FALSE,
						bDrawOpaqueDecals,
						bDrawTransparentDecals,
						FALSE
						);
				}
			}

			bDirty |= TranslucentDrawer.IsDirty(); 
		}
	}
	else
	{
		const TArray<const FPrimitiveSceneInfo*,SceneRenderingAllocator>& DPGVisibleDynamicDecalPrimitives = View.VisibleOpaqueDynamicDecalPrimitives[DPGIndex];
		if (DPGVisibleDynamicDecalPrimitives.Num())
		{
			// Draw dynamic decals for non-occluded primitives using a base pass drawing policy.
			TDynamicPrimitiveDrawer<FBasePassOpaqueDrawingPolicyFactory> OpaqueDrawer(
				&View,DPGIndex,FBasePassOpaqueDrawingPolicyFactory::ContextType(),TRUE);

			for(INT PrimitiveIndex = 0;PrimitiveIndex < DPGVisibleDynamicDecalPrimitives.Num();PrimitiveIndex++)
			{
				const FPrimitiveSceneInfo* PrimitiveSceneInfo = DPGVisibleDynamicDecalPrimitives(PrimitiveIndex);
				const FPrimitiveViewRelevance& PrimitiveViewRelevance = View.PrimitiveViewRelevanceMap(PrimitiveSceneInfo->Id);

				const UBOOL bVisible = View.PrimitiveVisibilityMap(PrimitiveSceneInfo->Id);
				const UBOOL bRelevantDPG = PrimitiveViewRelevance.GetDPG(DPGIndex) != 0;

				// Only draw decals if the primitive is visible and relevant in the current DPG.
				if(bVisible && bRelevantDPG)
				{
					UBOOL bDrawOpaqueDecals;
					UBOOL bDrawTransparentDecals;
					GetDrawDecalFilters (PrimitiveViewRelevance.bOpaqueRelevance, PrimitiveViewRelevance.bTranslucentRelevance, FALSE, bDrawOpaqueDecals, bDrawTransparentDecals);

					OpaqueDrawer.SetPrimitive(PrimitiveSceneInfo);
					PrimitiveSceneInfo->Proxy->DrawDynamicDecalElements(
						&OpaqueDrawer,
						&View,
						DPGIndex,
						FALSE,
						bDrawOpaqueDecals,
						bDrawTransparentDecals,
						FALSE
						);
				}
			}

			bDirty |= OpaqueDrawer.IsDirty(); 
		}
	}

	if( bTranslucentPass )
	{
		// Restore opaque blending, depth tests and writes.
		RHISetBlendState(TStaticBlendState<>::GetRHI());
		RHISetDepthState(TStaticDepthState<TRUE,CF_LessEqual>::GetRHI());
	}

	return bDirty;
}


#endif
