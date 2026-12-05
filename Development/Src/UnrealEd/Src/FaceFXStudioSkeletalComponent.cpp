/**
 * FaceFXStudioSkeletalComponent.cpp: AnimSet viewer main
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 **/

#if UE3_RETAIL_TD
#include "Editor.h"
#include "RetailFaceFXStudioComponent.h"
#else
#include "UnrealEd.h"
#endif

/*-----------------------------------------------------------------------------
	FFaceFXStudioSkelSceneProxy
-----------------------------------------------------------------------------*/

/**
* A skeletal mesh component scene proxy.
*/
class FFaceFXStudioSkelSceneProxy : public FSkeletalMeshSceneProxy
{
public:
	/** 
	* Constructor. 
	* @param	Component - skeletal mesh primitive being added
	*/
	FFaceFXStudioSkelSceneProxy( const UFaceFXStudioSkelComponent* InComponent ) 
		: FSkeletalMeshSceneProxy(InComponent) {}

	virtual ~FFaceFXStudioSkelSceneProxy() {}

	// FPrimitiveSceneProxy interface.
	/** Ensure its always in the foreground DPG. */
	virtual FPrimitiveViewRelevance GetViewRelevance( const FSceneView* View )
	{
		FPrimitiveViewRelevance Result = FSkeletalMeshSceneProxy::GetViewRelevance(View);
		Result.SetDPG(SDPG_Foreground, TRUE);
		return Result;
	}

	virtual DWORD GetMemoryFootprint( void ) const { return sizeof(*this) + GetAllocatedSize(); }
	DWORD GetAllocatedSize( void ) const { return FSkeletalMeshSceneProxy::GetAllocatedSize(); }
};

/*-----------------------------------------------------------------------------
	UFaceFXStudioSkelComponent
-----------------------------------------------------------------------------*/

/** Create the scene proxy needed for rendering a FaceFX Studio skeletal mesh */
FPrimitiveSceneProxy* UFaceFXStudioSkelComponent::CreateSceneProxy()
{
	FPrimitiveSceneProxy* Result = NULL;

	// Only create a scene proxy for rendering if properly initialized.
	if( SkeletalMesh && 
		SkeletalMesh->LODModels.IsValidIndex(PredictedLODLevel) &&
		!bHideSkin &&
		MeshObject )
	{
		Result = ::new FFaceFXStudioSkelSceneProxy(this);
	}

	return Result;
}

IMPLEMENT_CLASS(UFaceFXStudioSkelComponent);

#if UE3_RETAIL_TD
static_assert(sizeof(UFaceFXStudioSkelComponent) == 0x460);
static_assert(offsetof(UFaceFXStudioSkelComponent, RenderWidgetUE3Ptr) == 0x450);

namespace UE3::RetailUnrealEd
{
UClass* StaticClassFaceFXStudioSkelComponent()
{
	return UFaceFXStudioSkelComponent::StaticClass();
}
}
#endif
