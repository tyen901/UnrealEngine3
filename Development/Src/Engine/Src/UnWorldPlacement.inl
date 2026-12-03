// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

/*-----------------------------------------------------------------------------
	SinglePointCheck.
-----------------------------------------------------------------------------*/

//
// Check for nearest hit.
// Return 1 if no hit, 0 if hit.
//
UBOOL UWorld::SinglePointCheck( FCheckResult&	Hit, const FVector& Location, const FVector& Extent, DWORD TraceFlags )
{
	FMemMark Mark(GMainThreadMemStack);
	FCheckResult* Hits = MultiPointCheck( GMainThreadMemStack, Location, Extent, TraceFlags );
	if( !Hits )
	{
		Mark.Pop();
		return TRUE;
	}
	Hit = *Hits;
	for( Hits = Hits->GetNext(); Hits!=NULL; Hits = Hits->GetNext() )
		if( (Hits->Location-Location).SizeSquared() < (Hit.Location-Location).SizeSquared() )
			Hit = *Hits;
	Mark.Pop();
	return FALSE;
}

/*
  EncroachingWorldGeometry
  return true if Extent encroaches on level, terrain, or bWorldGeometry actors
*/
UBOOL UWorld::EncroachingWorldGeometry( FCheckResult& Hit, const FVector& Location, const FVector& Extent, UBOOL bUseComplexCollision
#if !UE3_RETAIL_NATIVE_LOOKUP
	, AActor* TestActor
#endif
)
{
	FMemMark Mark(GMainThreadMemStack);
	const FCheckResult* const Hits = MultiPointCheck( GMainThreadMemStack, Location, Extent, TRACE_World | TRACE_Blocking | TRACE_StopAtAnyHit | (bUseComplexCollision ? TRACE_ComplexCollision : 0) );
	if ( !Hits )
	{
		Mark.Pop();
		return FALSE;
	}
	Hit = *Hits;
	Mark.Pop();

#if UE3_RETAIL_NATIVE_LOOKUP
	return TRUE;
#else
	if ( TestActor == NULL )
	{
		return TRUE;
	}

	// Make sure that hit component actually blocks TestActor
	for( FCheckResult* Test = &Hit; Test!=NULL; Test=Test->GetNext() )
	{
		if ( Test->Actor!=TestActor && TestActor->IsBlockedBy( Test->Actor, Test->Component ) )
		{
			return TRUE;
		}
	}
	return FALSE;
#endif
}


/*-----------------------------------------------------------------------------
	MultiPointCheck.
-----------------------------------------------------------------------------*/

/** CheckSlice() used by FindSpot() */
UBOOL UWorld::CheckSlice(FVector& Location, const FVector& Extent, INT& bKeepTrying
#if !UE3_RETAIL_NATIVE_LOOKUP
	, AActor* TestActor
#endif
)
{
	FCheckResult Hit(1.f);
	FVector SliceExtent = Extent;
	SliceExtent.Z = 1.f;
	bKeepTrying = 0;

	if( !EncroachingWorldGeometry(Hit, Location, SliceExtent) )
	{
		// trace down to find floor
		const FVector Down = FVector(0.f,0.f,Extent.Z);

		SingleLineCheck(Hit, NULL, Location - 2.f*Down, Location, TRACE_World, SliceExtent);

		FVector FloorNormal = Hit.Normal;
		if( !Hit.Actor || (Hit.Time > 0.5f) )
		{
			// assume ceiling was causing problem
			if( !Hit.Actor )
			{
				Location = Location - Down;
			}
			else
			{
				Location = Location - (2.f*Hit.Time-1.f) * Down + FVector(0.f,0.f,1.f);
			}

			if( !EncroachingWorldGeometry(Hit,Location, Extent) )
			{
				// push back up to ceiling, and return
				SingleLineCheck( Hit, NULL, Location + Down, Location, TRACE_World, Extent );
				if( Hit.Actor )
				{
					Location = Hit.Location;
				}
				return TRUE;
			}
			else
			{
				// push out from floor, try to fit
				FloorNormal.Z = 0.f;
				Location = Location + FloorNormal * Extent.X;
				return ( !EncroachingWorldGeometry( Hit,Location, Extent ) );
			}
		}
		else
		{
			// assume Floor was causing problem
			Location = Location + (0.5f-Hit.Time) * 2.f*Down + FVector(0.f,0.f,1.f);
			if( !EncroachingWorldGeometry(Hit, Location, Extent) )
			{
				return TRUE;
			}
			else
			{
				// push out from floor, try to fit
				FloorNormal.Z = 0.f;
				Location = Location + FloorNormal * Extent.X;
				return ( !EncroachingWorldGeometry(Hit,Location, Extent) );
			}
		}
	}
	bKeepTrying = 1;
	return FALSE;
}


/**
 * Find a suitable nearby location to place a collision box.
 * No suitable location will ever be found if Location is not a valid point inside the level
 */
UBOOL UWorld::FindSpot(const FVector& Extent, FVector& Location, UBOOL bUseComplexCollision
#if !UE3_RETAIL_NATIVE_LOOKUP
	, AActor* TestActor
#endif
)
{
	FCheckResult Hit(1.f);

	// check if fits at desired location
	if( !EncroachingWorldGeometry(Hit, Location, Extent, bUseComplexCollision
#if !UE3_RETAIL_NATIVE_LOOKUP
		, TestActor
#endif
		) )
	{
		return TRUE;
	}

	if( Extent.IsZero() )
	{
		return FALSE;
	}

	FVector StartLoc = Location;

	// Check if slice fits
	INT bKeepTrying = 1;
	const auto CheckCurrentSlice = [&]()
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		return CheckSlice(Location, Extent, bKeepTrying);
#else
		return CheckSlice(Location, Extent, bKeepTrying, TestActor);
#endif
	};

	if( CheckCurrentSlice() )
	{
		return TRUE;
	}
	else if( !bKeepTrying )
	{
		return FALSE;
	}

	// Try to fit half-slices
	Location = StartLoc;
	FVector SliceExtent = 0.5f * Extent;
	SliceExtent.Z = 1.f;
	INT NumFit = 0;
	for (INT i=-1; i<2; i+=2)
	{
		for (INT j=-1; j<2; j+=2)
		{
			if( NumFit < 2 )
			{
				const FVector SliceOffset = FVector(0.55f*Extent.X*i, 0.55f*Extent.Y*j, 0.f);
				if( !EncroachingWorldGeometry(Hit, StartLoc+SliceOffset, SliceExtent, bUseComplexCollision) )
				{
					NumFit++;
					Location += 1.1f * SliceOffset;
				}
			}
		}
	}

	if( NumFit == 0 )
	{
		return FALSE;
	}

	// find full-sized slice to check
	if( NumFit == 1 )
	{
		Location = 2.f * Location - StartLoc;
	}

	SingleLineCheck(Hit, NULL, Location, StartLoc, TRACE_World);
	if( Hit.Actor )
	{
		return FALSE;
	}

	if (!EncroachingWorldGeometry(Hit,Location, Extent, bUseComplexCollision) || CheckCurrentSlice())
	{
		// adjust toward center
		SingleLineCheck(Hit, NULL, StartLoc + 0.2f * (StartLoc - Location), Location, TRACE_World, Extent);
		if( Hit.Actor )
		{
			Location = Hit.Location;
		}
		return TRUE;
	}
	return FALSE;
}
