/*=============================================================================
	RouteRenderingComponent.cpp: Unreal pathnode placement

	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAIClasses.h"
#include "DebugRenderSceneProxy.h"

IMPLEMENT_CLASS(URouteRenderingComponent);

/** Represents a RouteRenderingComponent to the scene manager. */
class FRouteRenderingSceneProxy : public FDebugRenderSceneProxy
{
public:

	FRouteRenderingSceneProxy(const URouteRenderingComponent* InComponent):
	  FDebugRenderSceneProxy(InComponent)
	{
		// draw reach specs
		check(InComponent);
		ARoute *Route = Cast<ARoute>(InComponent->GetOwner());
#if UE3_RETAIL_NATIVE_LOOKUP
		auto& RouteNodes = Route->NavList;
#else
		auto& RouteNodes = Route->RouteList;
#endif
		if( RouteNodes.Num() )
		{
			for( INT Idx = 1; Idx < RouteNodes.Num(); Idx++ )
			{
				AActor* A = ~RouteNodes(Idx-1);
				AActor* B = ~RouteNodes(Idx);
				if( A && B )
				{
					new(ArrowLines) FArrowLine(A->Location, B->Location + FVector(0,0,16), FColor(0,0,255));
				}

				// If this is the last one
				if( Route->RouteType == ERT_Circle && Idx == (RouteNodes.Num() - 1) )
				{
					A = ~RouteNodes(0);
					B = ~RouteNodes(Idx);
					if( A && B )
					{
						new(ArrowLines) FArrowLine(A->Location, B->Location + FVector(0,0,16), FColor(0,0,255));
					}
				}
			}

			AActor* Start = ~RouteNodes(0);
			AActor* End   = ~RouteNodes(RouteNodes.Num()-1);
			if( Start )
			{
				new(DashedLines) FDashedLine( Route->Location, Start->Location, FColor(0,255,0), 16.f );
			}

			if( End )
			{
				new(DashedLines) FDashedLine( Route->Location, End->Location, FColor(255,0,0), 16.f );
			}
		}
	}

	virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View)
	{
		FPrimitiveViewRelevance Result;

		const EShowFlags ShowFlags = View->Family->ShowFlags;
		Result.bDynamicRelevance = IsShown(View) && (bSelected || (ShowFlags & SHOW_Paths));

		Result.SetDPG(SDPG_World,TRUE);
		if (IsShadowCast(View))
		{
			Result.bShadowRelevance = TRUE;
		}
		return Result;
	}

	virtual DWORD GetMemoryFootprint( void ) const { return( sizeof( *this ) + GetAllocatedSize() ); }
	DWORD GetAllocatedSize( void ) const { return( FDebugRenderSceneProxy::GetAllocatedSize() ); }
};


void URouteRenderingComponent::UpdateBounds()
{
	FBox BoundingBox(0);

	ARoute *Route = Cast<ARoute>(Owner);
	if( Route )
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		auto& RouteNodes = Route->NavList;
#else
		auto& RouteNodes = Route->RouteList;
#endif
		if (!RouteNodes.Num())
		{
			Bounds = FBoxSphereBounds(BoundingBox);
			return;
		}
		BoundingBox += Route->Location;

		for( INT Idx = 0; Idx < RouteNodes.Num(); Idx++ )
		{
			AActor* A = ~RouteNodes(Idx);
			if( A )
			{
				BoundingBox += A->Location;
			}
		}
	}

	Bounds = FBoxSphereBounds( BoundingBox );
}


FPrimitiveSceneProxy* URouteRenderingComponent::CreateSceneProxy()
{
	return new FRouteRenderingSceneProxy(this);
}
