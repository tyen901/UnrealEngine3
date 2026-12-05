IMPLEMENT_CLASS(ARB_Thruster);
IMPLEMENT_CLASS(ARB_LineImpulseActor);
IMPLEMENT_CLASS(ARB_RadialImpulseActor);

///////////////// RB_THRUSTER /////////////////

UBOOL ARB_Thruster::Tick( FLOAT DeltaTime, ELevelTick TickType )
{
	UBOOL bTicked = Super::Tick(DeltaTime, TickType);
	if(bTicked)
	{
		// Applied force to the base, so if we don't have one, do nothing.
		if(bThrustEnabled && Base)
		{
			FMatrix ActorTM = LocalToWorld();
			FVector WorldForce = ThrustStrength * ActorTM.TransformNormal( FVector(-1,0,0) );

			// Skeletal case.
			if(BaseSkelComponent)
			{
				BaseSkelComponent->AddForce(WorldForce, Location, BaseBoneName);
			}
			// Single-body case.
			else if(Base->CollisionComponent)
			{
				Base->CollisionComponent->AddForce(WorldForce, Location);
			}
		}
	}
	return bTicked;
}

///////////////// RB_LINEIMPULSEACTOR /////////////////

/** Used to keep the arrow graphic updated with the impulse line check length. */
void ARB_LineImpulseActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Arrow->ArrowSize = ImpulseRange/48.f;
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

#if WITH_EDITOR
void ARB_LineImpulseActor::EditorApplyScale(const FVector& DeltaScale, const FMatrix& ScaleMatrix, const FVector* PivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown)
{
	const FVector ModifiedScale = DeltaScale * 50.0f;

	const FLOAT Multiplier = ( DeltaScale.X > 0.0f || DeltaScale.Y > 0.0f || DeltaScale.Z > 0.0f ) ? 1.0f : -1.0f;
	ImpulseRange += Multiplier * ModifiedScale.Size();
	ImpulseRange = Max( 0.f, ImpulseRange );
	PostEditChange();
}
#endif

/** Do a line check and apply an impulse to anything we hit. */
void ARB_LineImpulseActor::FireLineImpulse()
{
	FMatrix ActorTM = LocalToWorld();
	FVector ImpulseDir = ActorTM.TransformNormal( FVector(1,0,0) );


#if UE3_RETAIL_NATIVE_LOOKUP
	const DWORD TraceFlags = TRACE_Actors;
#else
	const DWORD TraceFlags = TRACE_Actors | TRACE_ComplexCollision;
#endif

	// Do line check, take the first result and apply impulse to it.
	if(bStopAtFirstHit)
	{
		FCheckResult Hit(1.f);
		UBOOL bHit = !GWorld->SingleLineCheck( Hit, this, Location + (ImpulseRange * ImpulseDir), Location, TraceFlags, FVector(0.f) );
		if(bHit)
		{
			check(Hit.Component);
			Hit.Component->AddImpulse( ImpulseDir * ImpulseStrength, Hit.Location, Hit.BoneName, bVelChange );

#if !UE3_RETAIL_NATIVE_LOOKUP
			if(bCauseFracture)
			{
				AFracturedStaticMeshActor* FracActor = Cast<AFracturedStaticMeshActor>(Hit.Actor);
				if(FracActor)
				{
					// Make struct to pass hit item
					FTraceHitInfo HitInfo = FTraceHitInfo();
					HitInfo.Item = Hit.Item;

					FracActor->eventTakeDamage(100000000, NULL, Hit.Location, ImpulseDir, NULL, HitInfo, this);
				}
			}
#endif
		}
	}
	// Do the line check, find all Actors along length of line, and apply impulse to all of them.
	else
	{
		FMemMark Mark(GMainThreadMemStack);
		FCheckResult* FirstHit = GWorld->MultiLineCheck
			(
			GMainThreadMemStack,
			Location + (ImpulseRange * ImpulseDir),
			Location,
			FVector(0,0,0),
			TraceFlags,
			this
			);

		// Iterate over each thing we hit, adding an impulse to the components we hit.
		for( FCheckResult* Check = FirstHit; Check!=NULL; Check=Check->GetNext() )
		{
			check(Check->Component);
			Check->Component->AddImpulse( ImpulseDir * ImpulseStrength, Check->Location, Check->BoneName, bVelChange );

#if !UE3_RETAIL_NATIVE_LOOKUP
			if(bCauseFracture)
			{
				AFracturedStaticMeshActor* FracActor = Cast<AFracturedStaticMeshActor>(Check->Actor);
				if(FracActor)
				{
					// Make struct to pass hit item
					FTraceHitInfo HitInfo = FTraceHitInfo();
					HitInfo.Item = Check->Item;

					FracActor->eventTakeDamage(100000000, NULL, Check->Location, ImpulseDir, NULL, HitInfo, this);
				}
			}
#endif
		}

		Mark.Pop();
	}
}
