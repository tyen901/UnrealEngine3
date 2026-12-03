/*=============================================================================
	UnDOFEffect.cpp: DOF (Depth of Field) post process effect implementation.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ScenePrivate.h"
#include "SceneFilterRendering.h"

IMPLEMENT_CLASS(UDOFEffect);

/*-----------------------------------------------------------------------------
UDOFEffect
-----------------------------------------------------------------------------*/

/** callback for changed property */
void UDOFEffect::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
#if UE3_RETAIL_NATIVE_LOOKUP
	MaxNearBlurAmount = MaxNearBlurAmount >= 0.f ? Min(MaxNearBlurAmount, 1.f) : 0.f;
	MaxFarBlurAmount = MaxFarBlurAmount >= 0.f ? Min(MaxFarBlurAmount, 1.f) : 0.f;
#else
	MaxNearBlurAmount = Clamp<FLOAT>( MaxNearBlurAmount, 0.f, 1.f );
	MaxFarBlurAmount = Clamp<FLOAT>( MaxFarBlurAmount, 0.f, 1.f );
#endif

	Super::PostEditChangeProperty(PropertyChangedEvent);
}

/**
 * Creates a proxy to represent the render info for a post process effect
 * @param WorldSettings - The world's post process settings for the view.
 * @return The proxy object.
 */
FPostProcessSceneProxy* UDOFEffect::CreateSceneProxy(const FPostProcessSettings* WorldSettings)
{
#if !UE3_RETAIL_NATIVE_LOOKUP
	//deprecated
#endif
	return NULL;
}

/**
 * @param View - current view
 * @return TRUE if the effect should be rendered
 */
UBOOL UDOFEffect::IsShown(const FSceneView* View) const
{
	return GSystemSettings.bAllowDepthOfField && Super::IsShown( View );
}


#if UE3_RETAIL_NATIVE_LOOKUP
static_assert(sizeof(UDOFEffect) == 0xa0);
static_assert(offsetof(UDOFEffect, FalloffExponent) == 0x64);
static_assert(offsetof(UDOFEffect, MaxFarBlurAmount) == 0x70);
static_assert(offsetof(UDOFEffect, ModulateBlurColor) == 0x74);
static_assert(offsetof(UDOFEffect, AutofocusSpeedUp) == 0x7c);
static_assert(offsetof(UDOFEffect, FocusType) == 0x88);
static_assert(offsetof(UDOFEffect, FocusPosition) == 0x94);

namespace UE3::RetailEngine
{
UClass* StaticClassDOFEffect()
{
	return UDOFEffect::StaticClass();
}
}
#endif
