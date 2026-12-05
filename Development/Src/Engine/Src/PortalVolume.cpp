/*=============================================================================
	PortalVolume.cpp: Used to define portal areas.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
 
IMPLEMENT_CLASS( APortalVolume );

/**
 * Removes the portal volume from the world info's list of portal volumes.
 */
void APortalVolume::ClearComponents( void )
{
	// Route clear to super first.
	Super::ClearComponents();

	// GWorld will be NULL during exit purge.
	if( GWorld )
	{
		GWorld->GetWorldInfo()->PortalVolumes.RemoveItem( this );
	}
}

/**
 * Adds the portal volume to world info's list of portal volumes.
 */
void APortalVolume::UpdateComponentsInternal( UBOOL bCollisionUpdate )
{
	// Route update to super first.
	Super::UpdateComponentsInternal( bCollisionUpdate );

	GWorld->GetWorldInfo()->PortalVolumes.AddItem( this );
}

/**
 * Finds the portal volume actor at a given location
 */
APortalVolume* AWorldInfo::GetPortalVolume( const FVector& Location )
{
	for( INT i = 0; i < PortalVolumes.Num(); i++ )
	{
		APortalVolume* Volume = PortalVolumes( i );

		// Volume encompasses, break out of loop.
		if( Volume->Encompasses( Location ) )
		{
			return( Volume );
		}
	}

	return( NULL );
}

/**
 * Remap sound locations through portals
 */
FVector AWorldInfo::RemapLocationThroughPortals( const FVector& SourceLocation, const FVector& ListenerLocation )
{
	// Deconst the variable
	FVector ModifiedSourceLocation = SourceLocation;

	// Account for the fact we are in a different portal volume
	const APortalVolume* const SpeakerVolume = GetPortalVolume( SourceLocation );
	const APortalVolume* const ListenerVolume = GetPortalVolume( ListenerLocation );
	if( SpeakerVolume && ListenerVolume && ( ListenerVolume != SpeakerVolume ) )
	{
		// Find the destination portal (if any) that is in the same portal volume as the listener
		for( INT i = 0; i < ListenerVolume->Portals.Num(); i++ )
		{
			// Get the teleporter that the listener is next to
			const APortalTeleporter* const SourceTeleporter = ListenerVolume->Portals( i );
			for( INT j = 0; j < SpeakerVolume->Portals.Num(); j++ )
			{
				// Get the teleporter that is next to the sound
				const APortalTeleporter* const DestinationTeleporter = SpeakerVolume->Portals( j ); 

				// If they are the same - we can hear the sound through the portal
				if( SourceTeleporter->SisterPortal == DestinationTeleporter )
				{
					// If there is a portal link - map the sound location to the portal location
					ModifiedSourceLocation = SourceLocation - DestinationTeleporter->Location + SourceTeleporter->Location;
					return( ModifiedSourceLocation );
				}
			}
		}
	}

	return( ModifiedSourceLocation );
}

#if UE3_RETAIL_NATIVE_LOOKUP
#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(APortalVolume) == 0x208);
static_assert(offsetof(APortalVolume, Portals) == 0x1fc);
#endif

namespace UE3::RetailEngine
{
UClass* StaticClassPortalVolume() { return APortalVolume::StaticClass(); }
}
#endif
