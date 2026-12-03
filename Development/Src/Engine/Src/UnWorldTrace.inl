// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

/*-----------------------------------------------------------------------------
	SingleLineCheck.
-----------------------------------------------------------------------------*/

DECLARE_CYCLE_STAT(TEXT("Single Line Check"),	STAT_SingleLineCheck,	STATGROUP_Collision);
DECLARE_CYCLE_STAT(TEXT("Multi Line Check"),	STAT_MultiLineCheck,	STATGROUP_Collision);
DECLARE_CYCLE_STAT(TEXT("Check Level"),			STAT_Col_Level,			STATGROUP_Collision);
DECLARE_CYCLE_STAT(TEXT("Check Actors"),		STAT_Col_Actors,		STATGROUP_Collision);
DECLARE_CYCLE_STAT(TEXT("Check Sort"),			STAT_Col_Sort,			STATGROUP_Collision);

#if UE3_RETAIL_NATIVE_LOOKUP
static_assert(sizeof(FCheckResult) == 0x4c);
static_assert(offsetof(FCheckResult, Time) == 0x20);
static_assert(offsetof(FCheckResult, Component) == 0x30);
static_assert(offsetof(FCheckResult, BoneName) == 0x34);
static_assert(offsetof(FCheckResult, Level) == 0x3c);
static_assert(offsetof(FCheckResult, LevelIndex) == 0x40);
static_assert(offsetof(FCheckResult, bStartPenetrating) == 0x44);
static_assert(offsetof(FCheckResult, bCloseAndParallel) == 0x48);

static UPhysicalMaterial* ResolveLineHitPhysicalMaterial(const FCheckResult& Hit)
{
	if (Hit.Component && Hit.Component->PhysMaterialOverride)
	{
		return Hit.Component->PhysMaterialOverride;
	}
	if (Hit.PhysMaterial)
	{
		return Hit.PhysMaterial;
	}
	if (Hit.Material)
	{
		return Hit.Material->GetPhysicalMaterial();
	}
	if (AStaticMeshActor* MeshActor = Cast<AStaticMeshActor>(Hit.Actor))
	{
		const UStaticMeshComponent* MeshComponent = MeshActor->StaticMeshComponent;
		if (MeshComponent && MeshComponent->StaticMesh)
		{
			const INT NumElements = MeshComponent->StaticMesh->LODModels(0).Elements.Num();
			for (INT ElementIndex = 0; ElementIndex < NumElements; ++ElementIndex)
			{
				if (UMaterialInterface* Interface = MeshComponent->GetMaterial(ElementIndex))
				{
					if (UPhysicalMaterial* PhysicalMaterial = Interface->GetPhysicalMaterial())
					{
						return PhysicalMaterial;
					}
					if (UMaterial* Material = Interface->GetMaterial())
					{
						if (Material->PhysMaterial)
						{
							return Material->PhysMaterial;
						}
					}
				}
			}
		}
	}
	return NULL;
}
#endif

//
// Trace a line and return the first hit actor.
//
UBOOL UWorld::SingleLineCheck
(
	FCheckResult&		Hit,
	AActor*				SourceActor,
	const FVector&		End,
	const FVector&		Start,
	DWORD				TraceFlags,
	const FVector&		Extent,
	ULightComponent*	SourceLight
)
{
	SCOPE_CYCLE_COUNTER(STAT_SingleLineCheck);

	// Get list of hit actors.
	FMemMark Mark(GMainThreadMemStack);

	TraceFlags = TraceFlags | TRACE_SingleResult;
	FCheckResult* FirstHit = MultiLineCheck
	(
		GMainThreadMemStack,
		End,
		Start,
		Extent,
		TraceFlags,
		SourceActor,
		SourceLight
	);

	if( FirstHit != NULL )
	{
		Hit = *FirstHit;

#if UE3_RETAIL_NATIVE_LOOKUP
		Hit.PhysMaterial = ResolveLineHitPhysicalMaterial(Hit);
#else
		Hit.PhysMaterial = DetermineCorrectPhysicalMaterial( Hit );
#endif

		Hit.Material = Hit.Material ? Hit.Material->GetMaterial() : NULL;
	}
	else
	{
		Hit.Time = 1.f;
		Hit.Actor = NULL;
	}

	Mark.Pop();
	return FirstHit==NULL;
}

/*-----------------------------------------------------------------------------
	MultiLineCheck.
-----------------------------------------------------------------------------*/

FCheckResult* UWorld::MultiLineCheck
(
	FMemStack&			Mem,
	const FVector&		End,
	const FVector&		Start,
	const FVector&		Extent,
	DWORD				TraceFlags,
	AActor*				SourceActor,
	ULightComponent*	SourceLight
)
{
	SCOPE_CYCLE_COUNTER(STAT_MultiLineCheck);

#if !UE3_RETAIL_NATIVE_LOOKUP
	LINE_CHECK_TRACE(TraceFlags, &Extent, SourceActor);
#endif

	INT NumHits=0;
	FCheckResult Hits[64];

#if !FINAL_RELEASE
	// Draw line that we are checking, and box showing extent at end of line, if non-zero
	if(this->bShowLineChecks && Extent.IsZero())
	{
		LineBatcher->DrawLine(Start, End, FColor(0, 255, 128), SDPG_World);
	}
	else if(this->bShowExtentLineChecks && !Extent.IsZero())
	{
		LineBatcher->DrawLine(Start, End, FColor(0, 255, 255), SDPG_World);
		DrawWireBox(LineBatcher,FBox(End-Extent, End+Extent), FColor(0, 255, 255), SDPG_World);
	}
#endif

	FLOAT Dilation = 1.f;
	FVector NewEnd = End;

	// Check for collision with the level, and cull by the end point for speed.

	{
		SCOPE_CYCLE_COUNTER(STAT_Col_Level);
		if( (TraceFlags & TRACE_Level) && BSPLineCheck( Hits[NumHits], NULL, End, Start, Extent, TraceFlags )==0 )
		{
			Hits[NumHits].Actor = GetWorldInfo();
			const FLOAT Dist = (Hits[NumHits].Location - Start).Size();

			Dilation = ::Min(1.f, Hits[NumHits].Time * (Dist + 5)/(Dist+0.0001f));
			NewEnd = Start + (End - Start) * Dilation;
			NumHits++;
		}
	}

	if(Dilation > SMALL_NUMBER)
	{
		{
			SCOPE_CYCLE_COUNTER(STAT_Col_Actors);
			if( !NumHits || !(TraceFlags & TRACE_StopAtAnyHit) )
			{
				// Check with actors.
				if( (TraceFlags & TRACE_Hash) && Hash )
				{
					for( FCheckResult* Link=Hash->ActorLineCheck( Mem, NewEnd, Start, Extent, TraceFlags, SourceActor, SourceLight ); Link && NumHits<ARRAY_COUNT(Hits); Link=Link->GetNext() )
					{
						Link->Time *= Dilation;
						Hits[NumHits++] = *Link;
					}
				}
			}
		}
	}


	// Sort the list.
	FCheckResult* Result = NULL;
	if( NumHits )
	{
		SCOPE_CYCLE_COUNTER(STAT_Col_Sort);
		appQsort( Hits, NumHits, sizeof(Hits[0]), (QSORT_COMPARE)FCheckResult::CompareHits );
		Result = new(Mem,NumHits)FCheckResult;
		for( INT i=0; i<NumHits; i++ )
		{
			Result[i]      = Hits[i];
			Result[i].Next = (i+1<NumHits) ? &Result[i+1] : NULL;
		}
	}

	return Result;
}


/*-----------------------------------------------------------------------------
	BSP line checking
-----------------------------------------------------------------------------*/

UBOOL UWorld::BSPLineCheck(	FCheckResult& Hit, AActor* Owner, const FVector& End, const FVector& Start, const FVector& Extent, DWORD TraceFlags )
{
	UBOOL bHit = FALSE;
	FCheckResult TotalResult(1.f);

	// Iterate over each level in the World
	for( INT LevelIndex=0; LevelIndex<Levels.Num(); LevelIndex++ )
	{
		ULevel* const Level = Levels(LevelIndex);
		FCheckResult TmpResult(1.f);

		// Test against this level's BSP
		Level->Model->LineCheck( TmpResult, Owner, NULL, End, Start, Extent, TraceFlags );

		// If this hit is the closest one so far, remember it.
		if(TmpResult.Time < TotalResult.Time)
		{
			TotalResult = TmpResult;
			TotalResult.Level = Level;
			TotalResult.LevelIndex = LevelIndex;
			bHit = TRUE;
		}
	}

	// If we got a valid hit- set the output CheckResult.
	if(bHit)
	{
		Hit = TotalResult;
	}

	// return hit condition
	return !bHit;
}

UBOOL UWorld::BSPFastLineCheck( const FVector& End, const FVector& Start )
{
	UBOOL bBlocked  = FALSE;

	for( INT LevelIndex=0; LevelIndex<Levels.Num() && !bBlocked ; LevelIndex++ )
	{
		ULevel* const Level = Levels(LevelIndex);
		bBlocked = !Level->Model->FastLineCheck( End, Start );
	}

	return !bBlocked;
}
