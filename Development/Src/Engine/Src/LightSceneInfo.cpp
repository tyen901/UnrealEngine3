/*=============================================================================
	LightSceneInfo.cpp: Light scene info implementation.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ScenePrivate.h"

void FLightSceneInfoCompact::Init(FLightSceneInfo* InLightSceneInfo)
{
	LightSceneInfo = InLightSceneInfo;
	LightEnvironment = InLightSceneInfo->LightEnvironment;
	LightingChannels = InLightSceneInfo->LightingChannels;
	FSphere BoundingSphere(
		InLightSceneInfo->GetOrigin(),
		InLightSceneInfo->GetRadius() > 0.0f ?
			InLightSceneInfo->GetRadius() :
#if UE3_RETAIL_TD
			appSqrt(3.0f * Square((FLOAT)HALF_WORLD_MAX))
#else
			FLT_MAX
#endif
		);
	appMemcpy(&BoundingSphereVector,&BoundingSphere,sizeof(BoundingSphereVector));
	Color = InLightSceneInfo->Color;

	bStaticShadowing = InLightSceneInfo->bStaticShadowing;
	bCastDynamicShadow = InLightSceneInfo->bCastDynamicShadow;
	bCastStaticShadow = InLightSceneInfo->bCastStaticShadow;
	bProjectedShadows = InLightSceneInfo->bProjectedShadows;
	bStaticLighting = InLightSceneInfo->bStaticLighting;
	bCastCompositeShadow = InLightSceneInfo->bCastCompositeShadow;
}

FLinearColor FLightSceneInfo::GetDirectIntensity(const FVector& Point) const
{
	return Color;
}

#if !UE3_RETAIL_TD
/** Composites the light's influence into an SH vector. */
void FLightSceneInfo::CompositeInfluence(const FVector& Point, FSHVectorRGB& CompositeSH) const
{
	const FLinearColor DirectIntensity = GetDirectIntensity(Point);
	const FVector LightVector = ((FVector)Position - Point * Position.W).SafeNormal();
	const FSHVectorRGB LightEnvironment = SHBasisFunction(LightVector) * DirectIntensity;
	CompositeSH += LightEnvironment;
}
#endif

FLightSceneInfo::FLightSceneInfo(const ULightComponent* Component)
	: LightComponent(Component)
	, LightGuid(Component->LightGuid)
	, LightmapGuid(Component->LightmapGuid)
	, WorldToLight(Component->WorldToLight)
	, LightToWorld(Component->LightToWorld)
	, Position(Component->GetPosition())
	, Color(FLinearColor(Component->LightColor) * Component->Brightness)
	, LightingChannels(Component->LightingChannels)
	, StaticPrimitiveList(NULL)
	, DynamicPrimitiveList(NULL)
#if UE3_RETAIL_TD
	, ModulatedShadowReceivers(NULL)
#endif
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	, NumShadowVolumeInteractions(0)
#endif
	, Id(INDEX_NONE)
	, bProjectedShadows(Component->HasProjectedShadowing())
#if UE3_RETAIL_TD
	, bStaticLighting(Component->HasStaticShadowing())
#else
	, bStaticLighting(Component->HasStaticLighting())
#endif
	, bStaticShadowing(Component->HasStaticShadowing())
	, bCastDynamicShadow(Component->CastShadows && Component->CastDynamicShadows)
	, bCastCompositeShadow(Component->bCastCompositeShadow)
	, bCastStaticShadow(Component->CastShadows && Component->CastStaticShadows)
#if !UE3_RETAIL_TD
	, bNonModulatedSelfShadowing(Component->bNonModulatedSelfShadowing)
	, bSelfShadowOnly(Component->bSelfShadowOnly)
	, bAllowPreShadow(Component->bAllowPreShadow)
#endif
	, bOwnerSelected(Component->IsOwnerSelected())
#if !UE3_RETAIL_TD
	, bPrecomputedLightingIsValid(Component->bPrecomputedLightingIsValid)
	, bExplicitlyAssignedLight(Component->bExplicitlyAssignedLight)
	, bAllowCompositingIntoDLE(Component->bAllowCompositingIntoDLE)
	, bRenderLightShafts(Component->bRenderLightShafts)
#endif
	, LightEnvironment(Component->LightEnvironment)
	, LightType(Component->GetLightType())
	, LightShadowMode(Component->LightShadowMode)
	, ShadowProjectionTechnique(Component->ShadowProjectionTechnique)
	, ShadowFilterQuality(Component->ShadowFilterQuality)
	, MinShadowResolution(Component->MinShadowResolution)
	, MaxShadowResolution(Component->MaxShadowResolution)
#if !UE3_RETAIL_TD
	, ShadowFadeResolution(Component->ShadowFadeResolution)
#endif
	, NumUnbuiltInteractions(0)
	, LevelName(Component->GetOutermost()->GetFName())
#if UE3_RETAIL_TD
	, bOnlyAffectSameAndSpecifiedLevels(Component->bOnlyAffectSameAndSpecifiedLevels)
	, bUseVolumes(Component->bUseVolumes)
	, OtherLevelsToAffect(Component->OtherLevelsToAffect)
	, InclusionConvexVolumes(Component->InclusionConvexVolumes)
	, ExclusionConvexVolumes(Component->ExclusionConvexVolumes)
#endif
	, ModShadowColor(Component->ModShadowColor)
	, ModShadowFadeoutTime(Component->ModShadowFadeoutTime)
	, ModShadowFadeoutExponent(Component->ModShadowFadeoutExponent)
	, DistanceFieldShadowMapPenumbraSize(0.01f)
	, DistanceFieldShadowMapShadowExponent(1.0f)
#if !UE3_RETAIL_TD
	, OcclusionDepthRange(Component->OcclusionDepthRange)
	, BloomScale(Component->BloomScale)
	, BloomThreshold(Component->BloomThreshold)
	, BloomScreenBlendThreshold(Component->BloomScreenBlendThreshold)
	, BloomTint(Component->BloomTint)
	, RadialBlurPercent(Component->RadialBlurPercent)
	, OcclusionMaskDarkness(Component->OcclusionMaskDarkness)
#endif
	, LightComponentName(Component->GetOwner() ? Component->GetOwner()->GetFName() : Component->GetFName())
	, Scene(Component->GetScene()->GetRenderScene())
{
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// LightShadow_ModulateBetter is deprecated
	if (Component->LightShadowMode == LightShadow_ModulateBetter)
	{
		LightShadowMode = LightShadow_Modulate;
	}

	// In order to allow interactive manipulation of shadow casting lights they turn into a more proper mode (e.g. normal shadows
	// instead of the cheaper modulated shadows) to better match the precomputed result.
	if(!Component->bPrecomputedLightingIsValid && (Component->HasStaticShadowing() || Component->HasStaticLighting()))
	{
		LightShadowMode = LightShadow_Normal;
	}
#endif

	if ( Component->Function && Component->Function->SourceMaterial && Component->Function->SourceMaterial->GetMaterial()->bUsedAsLightFunction )
	{
		LightFunctionScale = Component->Function->Scale;
#if !UE3_RETAIL_TD
		LightFunctionDisabledBrightness = Component->Function->DisabledBrightness;
#endif
		LightFunction = Component->Function->SourceMaterial->GetRenderProxy(FALSE);
	}
	else
	{
		LightFunctionScale = FVector(1,1,1);
#if !UE3_RETAIL_TD
		LightFunctionDisabledBrightness = 1.0f;
#endif
		LightFunction = NULL;
	}
}

#if UE3_RETAIL_TD
UBOOL FLightSceneInfo::UsesSeparateModulatedShadowReceivers() const
{
	return LightShadowMode == LightShadow_ModulateBetter && GEngine->bAllowBetterModulatedShadows;
}
#endif

void FLightSceneInfo::AddToScene()
{
	const FLightSceneInfoCompact& LightSceneInfoCompact = Scene->Lights(Id);

#if UE3_RETAIL_TD
	if (!LightEnvironment || UsesSeparateModulatedShadowReceivers())
	{
		for (TSparseArray<FPrimitiveSceneInfo*>::TConstIterator It(Scene->Primitives); It; ++It)
		{
			CreateLightPrimitiveInteraction(LightSceneInfoCompact, FPrimitiveSceneInfoCompact(*It));
		}
	}
	else
	{
		FLightEnvironmentSceneInfo& EnvironmentSceneInfo = Scene->GetLightEnvironmentSceneInfo(LightEnvironment);
		for (INT Index = 0; Index < EnvironmentSceneInfo.Primitives.Num(); ++Index)
		{
			CreateLightPrimitiveInteraction(LightSceneInfoCompact, FPrimitiveSceneInfoCompact(EnvironmentSceneInfo.Primitives(Index)));
		}
	}

	if (LightEnvironment)
	{
		Scene->GetLightEnvironmentSceneInfo(LightEnvironment).Lights.AddItem(this);
	}
#else
	if (GetNumViewDependentWholeSceneShadows() > 0)
	{
		Scene->NumWholeSceneShadowLights++;
	}
	if (IsDirectionLightWithLightFunction())
	{
		Scene->NumDirectionalLightFunctions++;
	}

    if(LightEnvironment)
    {
		FLightEnvironmentSceneInfo& LightEnvironmentSceneInfo = Scene->GetLightEnvironmentSceneInfo(LightEnvironment);

		// For a light in a light environment, attach it to primitives which are in the same light environment.
		for(INT PrimitiveIndex = 0;PrimitiveIndex < LightEnvironmentSceneInfo.Primitives.Num();PrimitiveIndex++)
		{
			FPrimitiveSceneInfo* PrimitiveSceneInfo = LightEnvironmentSceneInfo.Primitives(PrimitiveIndex);
			if(LightSceneInfoCompact.AffectsPrimitive(FPrimitiveSceneInfoCompact(PrimitiveSceneInfo)))
			{
				// create light interaction and add to light/primitive lists
				FLightPrimitiveInteraction::Create(this,PrimitiveSceneInfo);
			}
		}

	    // Add the light to the light environment's light list.
	    LightEnvironmentSceneInfo.Lights.AddItem(this);
    }
	else
	{
		// Add the light to the scene's light octree.
		Scene->LightOctree.AddElement(LightSceneInfoCompact);

		// Find primitives that the light affects in the primitive octree.
		FMemMark MemStackMark(GRenderingThreadMemStack);
		for(FScenePrimitiveOctree::TConstElementBoxIterator<SceneRenderingAllocator> PrimitiveIt(
				Scene->PrimitiveOctree,
				GetBoundingBox()
				);
			PrimitiveIt.HasPendingElements();
			PrimitiveIt.Advance())
		{
			CreateLightPrimitiveInteraction(LightSceneInfoCompact, PrimitiveIt.GetCurrentElement());
		}
	}
#endif
}

/**
 * If the light affects the primitive, create an interaction, and process children 
 * 
 * @param LightSceneInfoCompact Compact representation of the light
 * @param PrimitiveSceneInfoCompact Compact representation of the primitive
 */
void FLightSceneInfo::CreateLightPrimitiveInteraction(const FLightSceneInfoCompact& LightSceneInfoCompact, const FPrimitiveSceneInfoCompact& PrimitiveSceneInfoCompact)
{
#if UE3_RETAIL_TD
	const UBOOL bSeparateReceiver = UsesSeparateModulatedShadowReceivers()
		&& PrimitiveSceneInfoCompact.Component->bCullModulatedShadowOnBackfaces;
	if (bSeparateReceiver)
	{
		if (!LightSceneInfoCompact.AffectsModShadowPrimitive(PrimitiveSceneInfoCompact))
		{
			return;
		}
		new FModulatedShadowInteraction(this, PrimitiveSceneInfoCompact.PrimitiveSceneInfo);
	}

	if (LightSceneInfoCompact.AffectsPrimitive(PrimitiveSceneInfoCompact, !bSeparateReceiver))
#else
	if (LightSceneInfoCompact.AffectsPrimitive(PrimitiveSceneInfoCompact))
#endif
	{
		// create light interaction and add to light/primitive lists
		FLightPrimitiveInteraction::Create(this,PrimitiveSceneInfoCompact.PrimitiveSceneInfo);
	}

#if USE_MASSIVE_LOD && !UE3_RETAIL_TD
	// recursively check for interactions with child primitives
	for (INT ChildIndex = 0; ChildIndex < PrimitiveSceneInfoCompact.ChildPrimitives.Num(); ChildIndex++)
	{
		CreateLightPrimitiveInteraction(LightSceneInfoCompact, *PrimitiveSceneInfoCompact.ChildPrimitives(ChildIndex));
	}
#endif
}


void FLightSceneInfo::RemoveFromScene()
{
#if !UE3_RETAIL_TD
	if (GetNumViewDependentWholeSceneShadows() > 0)
	{
		Scene->NumWholeSceneShadowLights--;
	}
	if (IsDirectionLightWithLightFunction())
	{
		Scene->NumDirectionalLightFunctions--;
	}
#endif
	if(LightEnvironment)
	{
		FLightEnvironmentSceneInfo& LightEnvironmentSceneInfo = Scene->GetLightEnvironmentSceneInfo(LightEnvironment);

		// Remove the light from its light environment's light list.
		LightEnvironmentSceneInfo.Lights.RemoveItem(this);

		// If the light environment scene info is now empty, free it.
		if(!LightEnvironmentSceneInfo.Lights.Num() && !LightEnvironmentSceneInfo.Primitives.Num())
		{
			Scene->LightEnvironments.Remove(LightEnvironment);
		}
	}
#if !UE3_RETAIL_TD
	else
	{
		// Remove the light from the octree.
		Scene->LightOctree.RemoveElement(OctreeId);
	}
#endif

	// Detach the light from the primitives it affects.
	Detach();
}

void FLightSceneInfo::Detach()
{
	check(IsInRenderingThread());

	// implicit linked list. The destruction will update this "head" pointer to the next item in the list.
	while(StaticPrimitiveList)
	{
		FLightPrimitiveInteraction::Destroy(StaticPrimitiveList);
	}
	// implicit linked list. The destruction will update this "head" pointer to the next item in the list.
	while(DynamicPrimitiveList)
	{
		FLightPrimitiveInteraction::Destroy(DynamicPrimitiveList);
	}
#if UE3_RETAIL_TD
	while (ModulatedShadowReceivers)
	{
		delete ModulatedShadowReceivers;
	}
#endif

#if USE_MASSIVE_LOD
	// clear all orphaned actors, but it may cause problems with a hierarchy because they could have children
	// that will be tacked onto the orphaned primitive map, so we make a duplicate, and repeat until no
	// more were added
	while (OrphanedPrimitiveMap.Num())
	{
		TMultiMap<UPrimitiveComponent*, FLightPrimitiveInteraction*> OrphanedCopy = OrphanedPrimitiveMap;
		// clear out the orphaned/pending interactions (this will add and remove from the orphaned primitive map)
		for (TMultiMap<UPrimitiveComponent*, FLightPrimitiveInteraction*>::TIterator It(OrphanedCopy); It; ++It)
		{
			FLightPrimitiveInteraction::Destroy(It.Value());
		}
	}
#endif

	// Clear the light's static mesh draw lists.
	for(INT DPGIndex = 0;DPGIndex < SDPG_MAX_SceneRender;DPGIndex++)
	{
		GetDPGInfo(DPGIndex)->DetachStaticMeshes();
	}
}

#if !UE3_RETAIL_TD
void FLightSceneInfo::DetachPrimitiveShared(const FLightPrimitiveInteraction& Interaction) 
{
	FPrimitiveSceneInfo* PrimitiveSceneInfo = Interaction.GetPrimitiveSceneInfo();
	if (PrimitiveSceneInfo->BrightestDominantLightSceneInfo == this)
	{
		// Note: Only handling switching to another dominant light when detaching a dominant light in the editor,
		// Because this should rarely be possible in game and is difficult to handle due to the dominant light being merged into the base pass.
		if (GIsEditor && !GIsGame)
		{
			FLOAT MaxBrightness = 0.0f;
			FLightSceneInfo* BrightestDominantLight = NULL;
			for( const FLightPrimitiveInteraction* CurrentInteraction = PrimitiveSceneInfo->LightList; 
				CurrentInteraction; 
				CurrentInteraction = CurrentInteraction->GetNextLight() )
			{
				if (CurrentInteraction->GetLight() != Interaction.GetLight() && IsDominantLightType(CurrentInteraction->GetLight()->LightType))
				{
					const FLinearColor CurrentIntensity = CurrentInteraction->GetLight()->GetDirectIntensity(PrimitiveSceneInfo->Bounds.Origin);
					if (!BrightestDominantLight || CurrentIntensity.GetMax() > MaxBrightness)
					{
						MaxBrightness = CurrentIntensity.GetMax();
						BrightestDominantLight = CurrentInteraction->GetLight();
					}
				}
			}

			PrimitiveSceneInfo->BrightestDominantLightSceneInfo = BrightestDominantLight;
			PrimitiveSceneInfo->BeginDeferredUpdateStaticMeshes();
			check(PrimitiveSceneInfo->BrightestDominantLightSceneInfo != this);
		}
		else
		{
			PrimitiveSceneInfo->BrightestDominantLightSceneInfo = NULL;
			PrimitiveSceneInfo->BeginDeferredUpdateStaticMeshes();
		}
	}
	if (PrimitiveSceneInfo->DynamicLightSceneInfo == this)
	{
		PrimitiveSceneInfo->DynamicLightSceneInfo = NULL;
		// Update the primitive's static meshes, to ensure they use the right version of the base pass shaders.
		PrimitiveSceneInfo->BeginDeferredUpdateStaticMeshes();
	}
}

void FLightSceneInfo::AttachPrimitiveShared(const FLightPrimitiveInteraction& Interaction)
{
	FPrimitiveSceneInfo* PrimitiveSceneInfo = Interaction.GetPrimitiveSceneInfo();
	if (IsDominantLightType(LightType))
	{
		check(!PrimitiveSceneInfo->AffectingDominantLight || LightComponent == PrimitiveSceneInfo->AffectingDominantLight);
		if (PrimitiveSceneInfo->BrightestDominantLightSceneInfo)
		{
			// If a dominant light is already affecting this primitive, replace it if the current domiant light is brighter at the bounds origin
			const FLinearColor OtherIntensity = PrimitiveSceneInfo->BrightestDominantLightSceneInfo->GetDirectIntensity(PrimitiveSceneInfo->Bounds.Origin);
			const FLinearColor CurrentIntensity = GetDirectIntensity(PrimitiveSceneInfo->Bounds.Origin);
			if (OtherIntensity.GetMax() < CurrentIntensity.GetMax())
			{
				PrimitiveSceneInfo->BrightestDominantLightSceneInfo = this;
				PrimitiveSceneInfo->BeginDeferredUpdateStaticMeshes();
			}
		}
		else
		{
			PrimitiveSceneInfo->BrightestDominantLightSceneInfo = this;
		}

		if (GOnePassDominantLight && PrimitiveSceneInfo->BrightestDominantLightSceneInfo == this)
		{
			// Apply the dominant light in the base pass if using one pass dominant lights
			PrimitiveSceneInfo->DynamicLightSceneInfo = this;

			// Update the primitive's static meshes, to ensure they use the right version of the base pass shaders.
			PrimitiveSceneInfo->BeginDeferredUpdateStaticMeshes();
		}
	}
}
#endif

/** Determines whether two bounding spheres intersect. */
FORCEINLINE UBOOL AreSpheresNotIntersecting(
	const VectorRegister& A_XYZ,
	const VectorRegister& A_Radius,
	const VectorRegister& B_XYZ,
	const VectorRegister& B_Radius
	)
{
	const VectorRegister DeltaVector = VectorSubtract(A_XYZ,B_XYZ);
	const VectorRegister DistanceSquared = VectorDot3(DeltaVector,DeltaVector);
	const VectorRegister MaxDistance = VectorAdd(A_Radius,B_Radius);
	const VectorRegister MaxDistanceSquared = VectorMultiply(MaxDistance,MaxDistance);
	return VectorAnyGreaterThan(DistanceSquared,MaxDistanceSquared);
}

/**
* Tests whether this light's modulated shadow affects the given primitive by doing a bounds check.
*
* @param CompactPrimitiveSceneInfo - The primitive to test.
* @return True if the modulated shadow affects the primitive.
*/
UBOOL FLightSceneInfoCompact::AffectsModShadowPrimitive(const FPrimitiveSceneInfoCompact& CompactPrimitiveSceneInfo) const
{
	// Check if the light's bounds intersect the primitive's bounds.
	if(AreSpheresNotIntersecting(
		BoundingSphereVector,
		VectorReplicate(BoundingSphereVector,3),
		VectorLoadFloat3(&CompactPrimitiveSceneInfo.Bounds.Origin),
		VectorLoadFloat1(&CompactPrimitiveSceneInfo.Bounds.SphereRadius)
		))
	{
		return FALSE;
	}

	if(!LightSceneInfo->AffectsBounds(CompactPrimitiveSceneInfo.Bounds))
	{
		return FALSE;
	}

	return TRUE;
}

/**
* Tests whether this light affects the given primitive.  This checks both the primitive and light settings for light relevance
* and also calls AffectsBounds.
*
* @param CompactPrimitiveSceneInfo - The primitive to test.
* @return True if the light affects the primitive.
*/
#if UE3_RETAIL_TD
UBOOL FLightSceneInfoCompact::AffectsPrimitive(const FPrimitiveSceneInfoCompact& CompactPrimitiveSceneInfo, UBOOL bCompareBoundsAndChannels) const
{
	if (bCompareBoundsAndChannels && AreSpheresNotIntersecting(
		BoundingSphereVector,
		VectorReplicate(BoundingSphereVector, 3),
		VectorLoadFloat3(&CompactPrimitiveSceneInfo.Bounds.Origin),
		VectorLoadFloat1(&CompactPrimitiveSceneInfo.Bounds.SphereRadius)))
	{
		return FALSE;
	}

	if (!CompactPrimitiveSceneInfo.bAcceptsLights)
	{
		return FALSE;
	}

	const FPrimitiveSceneInfo* PrimitiveSceneInfo = CompactPrimitiveSceneInfo.PrimitiveSceneInfo;
	PREFETCH(PrimitiveSceneInfo);
	PREFETCH(LightSceneInfo);

	const ULightEnvironmentComponent* PrimitiveLightEnvironment = CompactPrimitiveSceneInfo.LightEnvironment;
	if (!LightEnvironment && !bStaticShadowing && !GSystemSettings.bUseCompositeDynamicLights)
	{
		PrimitiveLightEnvironment = NULL;
	}
	if (PrimitiveLightEnvironment != LightEnvironment ||
		(bCompareBoundsAndChannels && !LightingChannels.OverlapsWith(CompactPrimitiveSceneInfo.LightingChannels)) ||
		!LightSceneInfo->AffectsBounds(CompactPrimitiveSceneInfo.Bounds) ||
		(!PrimitiveSceneInfo->bAcceptsDynamicLights && !bStaticShadowing))
	{
		return FALSE;
	}

	const FName PrimitiveLevel = PrimitiveSceneInfo->LevelName;
	if (PrimitiveLevel != LightSceneInfo->LevelName &&
		((PrimitiveSceneInfo->bOnlyAcceptStaticLightingFromSameLevel && bStaticShadowing) ||
		 (LightSceneInfo->bOnlyAffectSameAndSpecifiedLevels && !LightSceneInfo->OtherLevelsToAffect.ContainsItem(PrimitiveLevel))))
	{
		return FALSE;
	}

	if (LightSceneInfo->bUseVolumes)
	{
		const FBoxSphereBounds& Bounds = PrimitiveSceneInfo->Bounds;
		for (INT VolumeIndex = 0; VolumeIndex < LightSceneInfo->ExclusionConvexVolumes.Num(); ++VolumeIndex)
		{
			if (LightSceneInfo->ExclusionConvexVolumes(VolumeIndex).IntersectBox(Bounds.Origin, Bounds.BoxExtent))
			{
				return FALSE;
			}
		}
		const TArray<FConvexVolume>& Inclusion = LightSceneInfo->InclusionConvexVolumes;
		for (INT VolumeIndex = 0; VolumeIndex < Inclusion.Num(); ++VolumeIndex)
		{
			if (Inclusion(VolumeIndex).IntersectBox(Bounds.Origin, Bounds.BoxExtent))
			{
				return TRUE;
			}
		}
		return Inclusion.Num() == 0;
	}
	return TRUE;
}
#else
UBOOL FLightSceneInfoCompact::AffectsPrimitive(const FPrimitiveSceneInfoCompact& CompactPrimitiveSceneInfo) const
{
	// Check if the light's bounds intersect the primitive's bounds.
	if(AreSpheresNotIntersecting(
		BoundingSphereVector,
		VectorReplicate(BoundingSphereVector,3),
		VectorLoadFloat3(&CompactPrimitiveSceneInfo.Bounds.Origin),
		VectorLoadFloat1(&CompactPrimitiveSceneInfo.Bounds.SphereRadius)
		))
	{
		return FALSE;
	}

	if(!CompactPrimitiveSceneInfo.bAcceptsLights)
	{
		return FALSE;
	}

	const FPrimitiveSceneInfo* PrimitiveSceneInfo = CompactPrimitiveSceneInfo.PrimitiveSceneInfo;
	PREFETCH(PrimitiveSceneInfo);
	PREFETCH(LightSceneInfo);

	// Dynamic lights that affect the default light environment will also affect primitives in other light environments,
	// unless they're being composited into the light environments.
	const UBOOL bCompositeDynamicLight =
		!CompactPrimitiveSceneInfo.bLightEnvironmentForceNonCompositeDynamicLights
		&& GSystemSettings.bUseCompositeDynamicLights
		// Only composite lights that have compositing enabled (most lights. not Muzzle Flashes)
		&& LightSceneInfo->bAllowCompositingIntoDLE
		// Don't composite dominant lights on primitives that allow dominant light influence
		&& !(IsDominantLightType(LightSceneInfo->LightType) && LightSceneInfo->LightComponent == PrimitiveSceneInfo->AffectingDominantLight)
		// Don't composite lights that have a light function
		&& (LightSceneInfo->LightFunction == NULL)
		// Force dominant lights on primitives that don't allow dominant light influence to be composited (ie not rendered in a lighting pass)
		|| IsDominantLightType(LightSceneInfo->LightType) 
		&& (!PrimitiveSceneInfo->bAllowDominantLightInfluence || PrimitiveSceneInfo->AffectingDominantLight && LightSceneInfo->LightComponent != PrimitiveSceneInfo->AffectingDominantLight);

	const ULightEnvironmentComponent* PrimitiveLightEnvironment = CompactPrimitiveSceneInfo.LightEnvironment;
	if(!LightEnvironment && !bStaticLighting && !bCompositeDynamicLight)
	{
		PrimitiveLightEnvironment = NULL;
	}

	if( PrimitiveLightEnvironment != LightEnvironment )
	{
		return FALSE;
	}

	if( !LightingChannels.OverlapsWith( CompactPrimitiveSceneInfo.LightingChannels ) )
	{
		return FALSE;
	}

	// Cull based on information in the full scene infos.

	if(!LightSceneInfo->AffectsBounds(CompactPrimitiveSceneInfo.Bounds))
	{
		return FALSE;
	}

	if( !PrimitiveSceneInfo->bAcceptsDynamicLights && !bStaticShadowing )
	{
		return FALSE; 
	}

	// If the primitive has an OverrideLightComponent specified, only that light can affect it
	if (PrimitiveSceneInfo->OverrideLightComponent && PrimitiveSceneInfo->OverrideLightComponent != LightSceneInfo->LightComponent
		|| !PrimitiveSceneInfo->OverrideLightComponent && LightSceneInfo->bExplicitlyAssignedLight)
	{
		return FALSE;
	}

	return TRUE;
}
#endif

#if !UE3_RETAIL_TD
/** Sets the bReceiveDynamicShadowsParameter parameter only. */
void FForwardShadowingShaderParameters::SetReceiveShadows(FShader* PixelShader, UBOOL bReceiveDynamicShadows) const
{
	SetPixelShaderBool(PixelShader->GetPixelShader(), bReceiveDynamicShadowsParameter, bReceiveDynamicShadows);
}

/** Sets all parameters except bReceiveDynamicShadowsParameter. */
void FForwardShadowingShaderParameters::Set(
	const FSceneView& View,
	FShader* PixelShader,
	UBOOL bOverrideDynamicShadowsOnTranslucency,
	const FProjectedShadowInfo* TranslucentPreShadowInfo) const
{
	if (TranslucentPreShadowInfo)
	{
		// The shadow should have either rendered its depths this frame or have its depths in the preshadow cache
		checkSlow(TranslucentPreShadowInfo->bRendered || TranslucentPreShadowInfo->bDepthsCached);
		// If the shadow is in the preshadow cache it must have its depth buffer up to date
		checkSlow(!TranslucentPreShadowInfo->bAllocatedInPreshadowCache || TranslucentPreShadowInfo->bDepthsCached);

		// Set the transform from screen coordinates to shadow depth texture coordinates.
		const FMatrix ScreenToShadow = TranslucentPreShadowInfo->GetScreenToShadowMatrix(View, TRUE);
		SetPixelShaderValue(PixelShader->GetPixelShader(),ScreenToShadowMatrixParameter,ScreenToShadow);

		const FIntPoint ShadowBufferSize = GSceneRenderTargets.GetTranslucencyShadowDepthTextureResolution();
		SetPixelShaderValue(PixelShader->GetPixelShader(),ShadowBufferAndTexelSizeParameter,
			FVector4(ShadowBufferSize.X, ShadowBufferSize.Y, 1.0f / ShadowBufferSize.X, 1.0f / ShadowBufferSize.Y));

		SetPixelShaderValue(PixelShader->GetPixelShader(),ShadowOverrideFactorParameter, 1.0f);

		SetTextureParameter(
			PixelShader->GetPixelShader(),
			ShadowDepthTextureParameter,
			TStaticSamplerState<SF_Point,AM_Clamp,AM_Clamp,AM_Clamp>::GetRHI(),
			GSupportsDepthTextures ? 
				GSceneRenderTargets.GetTranslucencyShadowDepthZTexture(TranslucentPreShadowInfo->bAllocatedInPreshadowCache) : 
				GSceneRenderTargets.GetTranslucencyShadowDepthColorTexture(TranslucentPreShadowInfo->bAllocatedInPreshadowCache)
			);
	}
	else if (bOverrideDynamicShadowsOnTranslucency)
	{
		SetPixelShaderValue(PixelShader->GetPixelShader(),ScreenToShadowMatrixParameter,FMatrix::Identity);

		SetPixelShaderValue(PixelShader->GetPixelShader(),ShadowBufferAndTexelSizeParameter,
			FVector4(1.0f, 1.0f, 1.0f, 1.0f));

		// Set the override factor to 0 to force the whole object to be shadowed, as that is multiplied by the final shadow factor
		SetPixelShaderValue(PixelShader->GetPixelShader(),ShadowOverrideFactorParameter, 0.0f);

		SetTextureParameter(
			PixelShader->GetPixelShader(),
			ShadowDepthTextureParameter,
			TStaticSamplerState<SF_Point,AM_Clamp,AM_Clamp,AM_Clamp>::GetRHI(),
			GWhiteTexture->TextureRHI
			);
	}
}
#endif
