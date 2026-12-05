/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#if UE3_RETAIL_NATIVE_LOOKUP
#include "EngineUserInterfaceClasses.h"
#endif

/**
 * Initializes this actor when play begins.  This version marks the actor as ready to execute script, but skips
 * the rest of the stuff that actors normally do in PostBeginPlay().
 */
void AStaticMeshActorBase::PostBeginPlay()
{
	bScriptInitialized = TRUE;
}


#if UE3_RETAIL_TD
void AStaticMeshActor::PreBeginPlay()
{
	eventPreBeginPlay();
}
#endif

// Allow actors to initialize themselves on the C++ side
void AActor::PostBeginPlay()
{
	// Send PostBeginPlay.
	eventPostBeginPlay();

	if( bDeleteMe )
		return;

	// Init scripting.
	eventSetInitialState();

	// Find Base
	if( !Base && bCollideWorld && bShouldBaseAtStartup && ((Physics == PHYS_None) || (Physics == PHYS_Rotating)) )
	{
		FindBase();
	}
}

void AActor::PreBeginPlay()
{
	eventPreBeginPlay();

	if (!bDeleteMe)
	{
		// only call zone/volume change events when spawning actors during gameplay
		SetZone(!GWorld->HasBegunPlayAndNotAssociatingLevel(), TRUE);

		// Verify that the physics mode and ticking group are compatible
		if (Physics == PHYS_RigidBody && TickGroup != TG_PostAsyncWork)
		{
#if !UE3_RETAIL_TD
			debugf(TEXT("Physics mode for (%s) is not compatible with TickGroup(%d) adjusting"),
				*GetName(),TickGroup);
#endif
			SetTickGroup(TG_PostAsyncWork);
		}
	}
}

/** notification when actor has bumped against the level */
void AActor::NotifyBumpLevel(const FVector &HitLocation, const FVector &HitNormal)
{
}

void AActor::NotifyBump(AActor *Other, UPrimitiveComponent* OtherComp, const FVector &HitNormal)
{
	eventBump(Other, OtherComp, HitNormal);
}

/** Attempts to find a base for this actor; does not modify the actor's base.  HeightBelow is the number of units below center to trace (FindBase uses 8) */
void AActor::SearchForBaseBelow(FLOAT HeightBelow, class AActor*& HitActor, FVector& HitNormal)
{
	FCheckResult Hit(1.f);

	const FVector ColLocation = CollisionComponent ? Location + CollisionComponent->Translation : Location;

	GWorld->SingleLineCheck(Hit, this, ColLocation + FVector(0,0,-HeightBelow), ColLocation, TRACE_AllBlocking, GetCylinderExtent());

	HitActor = Hit.Actor;
	HitNormal = Hit.Normal;
}

void AActor::FindBase()
{
	AActor* NewBase;
	FVector BaseNormal;
	SearchForBaseBelow(8.0f, /*out*/ NewBase, /*out*/ BaseNormal);

	if (NewBase != Base)
	{
		SetBase(NewBase, BaseNormal);
	}
}

/** Walks up the Base chain from this Actor and returns the Actor at the top (the eventual Base). this->Base is NULL, returns this. */
AActor* AActor::GetBaseMost()
{
	AActor* Top;
	for( Top=this; Top && Top->Base; Top=Top->Base );
	return Top;
}

void AActor::TickAuthoritative( FLOAT DeltaSeconds )
{
	eventTick(DeltaSeconds);

	// Update the actor's script state code.
	ProcessState( DeltaSeconds );

	UpdateTimers(DeltaSeconds );

	// Update LifeSpan.
	if( LifeSpan!=0.f )
	{
		LifeSpan -= DeltaSeconds;
		if( LifeSpan <= 0.0001f )
		{
			// Actor's LifeSpan expired.
			GWorld->DestroyActor( this );
			return;
		}
	}

	// Perform physics.
	if ( !bDeleteMe && (Physics!=PHYS_None) && (Role!=ROLE_AutonomousProxy) )
		performPhysics( DeltaSeconds );
}

void AActor::TickSimulated( FLOAT DeltaSeconds )
{
	TickAuthoritative(DeltaSeconds);
}

void AActor::TickSpecial( FLOAT DeltaSeconds )
{
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	if( bCallRigidBodyWakeEvents && CollisionComponent != NULL )
	{
		UBOOL bAwake = CollisionComponent->RigidBodyIsAwake();
		if( bAwake != bRigidBodyWasAwake )
		{
			bRigidBodyWasAwake = bAwake;
			if( bAwake )
			{
				eventOnWakeRBPhysics();
			}
			else
			{
				eventOnSleepRBPhysics();
			}
		}
	}
#endif
}

UBOOL AActor::PlayerControlled()
{
	return 0;
}

#if UE3_RETAIL_TD
UBOOL AActor::IsInStasis() const
{
	const FLOAT StasisRenderDelay = 5.0f;
	return (Physics == PHYS_None || Physics == PHYS_Rotating)
		&& (WorldInfo->TimeSeconds - LastRenderTime > StasisRenderDelay
			|| WorldInfo->NetMode == NM_DedicatedServer);
}
#endif

/** ticks the actor
 * @return TRUE if the actor was ticked, FALSE if it was aborted (e.g. because it's in stasis)
 */
UBOOL AActor::Tick( FLOAT DeltaSeconds, ELevelTick TickType )
{
	bTicked = GWorld->Ticked;
#if UE3_RETAIL_TD
	if (bStasis && IsInStasis())
	{
		return FALSE;
	}
#endif

	// Non-player update.
	const UBOOL bShouldTick = ((TickType!=LEVELTICK_ViewportsOnly) || PlayerControlled());
	if(bShouldTick)
	{
		// This actor is tickable.
		if( RemoteRole == ROLE_AutonomousProxy )
		{
			APlayerController *PC = GetTopPlayerController();
			if ( (PC && PC->IsLocalPlayerController()) || Physics == PHYS_RigidBody || Physics == PHYS_Interpolating )
			{
				TickAuthoritative(DeltaSeconds);
			}
			else
			{
				eventTick(DeltaSeconds);

				// Update the actor's script state code.
				ProcessState( DeltaSeconds );
				// Server handles timers for autonomous proxy.
				UpdateTimers( DeltaSeconds );
			}
		}
		else if ( Role>ROLE_SimulatedProxy )
		{
			TickAuthoritative(DeltaSeconds);
		}
		else if ( Role == ROLE_SimulatedProxy )
		{
			TickSimulated(DeltaSeconds);
		}
		else if ( !bDeleteMe && ((Physics == PHYS_Falling) || (Physics == PHYS_Rotating) || (Physics == PHYS_Projectile) || (Physics == PHYS_Interpolating)) ) // dumbproxies simulate falling if client side physics set
		{
			performPhysics( DeltaSeconds );
		}

		if (!bDeleteMe)
		{
			TickSpecial(DeltaSeconds);	// perform any tick functions unique to an actor subclass

			// If a component was added outside the world, we call OutsideWorldBounds, to let gameplay destroy or teleport Actor.
			if(bComponentOutsideWorld)
			{
				eventOutsideWorldBounds();
				SetCollision(FALSE, FALSE, bIgnoreEncroachers);
				setPhysics(PHYS_None);

				bComponentOutsideWorld = FALSE;
			}
		}
	}

	return TRUE;
}

#if UE3_RETAIL_NATIVE_LOOKUP
#include "UnControllerTick.inl"
#endif
