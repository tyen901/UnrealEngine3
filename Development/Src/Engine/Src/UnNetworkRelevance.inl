UBOOL AProjectile::IsNetRelevantFor(APlayerController* RealViewer, AActor* Viewer, const FVector& SrcLocation)
{
	if ((SrcLocation - Location).SizeSquared() > NetCullDistanceSquared)
	{
		return FALSE;
	}

	return Super::IsNetRelevantFor(RealViewer, Viewer, SrcLocation);
}

UBOOL APlayerController::IsNetRelevantFor(APlayerController* RealViewer, AActor* Viewer, const FVector& SrcLocation)
{
	return ( this==RealViewer );
}

UBOOL AVehicle::IsNetRelevantFor(APlayerController* RealViewer, AActor* Viewer, const FVector& SrcLocation)
{
	if ( bAlwaysRelevant )
		return TRUE;
	if ( (NetRelevancyTime == GWorld->GetTimeSeconds()) && (RealViewer == LastRealViewer) && (Viewer == LastViewer) )
		return bCachedRelevant;
	if( IsOwnedBy(Viewer) || IsOwnedBy(RealViewer) || this==Viewer || Viewer==Instigator
		|| IsBasedOn(Viewer) || (Viewer && Viewer->IsBasedOn(this))  || RealViewer->bReplicateAllPawns
		|| (Controller && ((Location - Viewer->Location).SizeSquared() < AlwaysRelevantDistanceSquared)) || HasAudibleAmbientSound(SrcLocation) )
		return CacheNetRelevancy(TRUE,RealViewer,Viewer);
	else if( (bHidden || bOnlyOwnerSee) && !bBlockActors )
		return CacheNetRelevancy(FALSE,RealViewer,Viewer);
	else
	{
#if defined(USE_DISTANCE_FOG_OCCLUSION) && !UE3_RETAIL_TD
		// check distance fog
		if ( RealViewer->BeyondFogDistance(SrcLocation, Location) )
			return CacheNetRelevancy(false,RealViewer,Viewer);
#endif
		if ( !CylinderComponent )
		{
			return CacheNetRelevancy(true,RealViewer,Viewer);
		}
		// check Location and collision bounds
		FCheckResult Hit(1.f);
		if ( GWorld->SingleLineCheck( Hit, this, Location + FVector(0.f,0.f,CylinderComponent->CollisionHeight), SrcLocation, TRACE_World|TRACE_StopAtAnyHit|TRACE_ComplexCollision, FVector(0.f,0.f,0.f) )
			|| GWorld->SingleLineCheck( Hit, this, Location, SrcLocation, TRACE_World|TRACE_StopAtAnyHit|TRACE_ComplexCollision, FVector(0.f,0.f,0.f) )
			 || IsRelevantThroughPortals(RealViewer) )
		{
			return CacheNetRelevancy(TRUE,RealViewer,Viewer);
		}
		if ( bDoExtraNetRelevancyTraces )
		{
			// check at corner points as well before failing
			FVector Y = ((Location - SrcLocation) ^ FVector(0.f, 0.f, 1.f)).SafeNormal();

			// randomize point somewhat so stopped vehicle can't worst case stay not relevant
			if ( GWorld->SingleLineCheck( Hit, this, Location + Y*(0.5f + 0.5*appFrand())*CylinderComponent->CollisionRadius + FVector(0.f,0.f,CylinderComponent->CollisionHeight), SrcLocation, TRACE_World|TRACE_StopAtAnyHit|TRACE_ComplexCollision, FVector(0.f,0.f,0.f))
				|| GWorld->SingleLineCheck( Hit, this, Location - Y*(0.5f + 0.5*appFrand())*CylinderComponent->CollisionRadius + FVector(0.f,0.f,CylinderComponent->CollisionHeight), SrcLocation, TRACE_World|TRACE_StopAtAnyHit|TRACE_ComplexCollision, FVector(0.f,0.f,0.f)) )
			{
				return CacheNetRelevancy(TRUE,RealViewer,Viewer);
			}
		}
		return CacheNetRelevancy(FALSE,RealViewer,Viewer);
	}
}
