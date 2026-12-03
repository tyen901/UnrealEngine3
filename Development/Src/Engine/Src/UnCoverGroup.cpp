/*=============================================================================
	UnCoverGroup.cpp:

  CoverLink and subclass functions

	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
#include "UnCoreNative.h"

static_assert(sizeof(ACoverGroup) == 0x1d4);
static_assert(offsetof(ACoverGroup, CoverLinkRefs) == 0x1c0);
static_assert(offsetof(ACoverGroup, AutoSelectRadius) == 0x1cc);
static_assert(offsetof(ACoverGroup, AutoSelectHeight) == 0x1d0);

namespace
{
	const Native* FindCoverGroupNative(const TCHAR* Name)
	{
		struct FEntry
		{
			const TCHAR* Name;
			Native Function;
		};
		static const FEntry Entries[] =
		{
			{ TEXT("intACoverGroupexecContains"), static_cast<Native>(&ACoverGroup::execContains) },
			{ TEXT("intACoverGroupexecToggleGroup"), static_cast<Native>(&ACoverGroup::execToggleGroup) },
			{ TEXT("intACoverGroupexecDisableGroup"), static_cast<Native>(&ACoverGroup::execDisableGroup) },
			{ TEXT("intACoverGroupexecEnableGroup"), static_cast<Native>(&ACoverGroup::execEnableGroup) },
		};
		for (const FEntry& Entry : Entries)
		{
			if (appStrcmp(Entry.Name, Name) == 0)
			{
				return &Entry.Function;
			}
		}
		return NULL;
	}
}

void InitializeRetailCoverGroupRegistrant(INT& Lookup)
{
	ACoverGroup::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindCoverGroupNative);
}

UBOOL ACoverGroup::Contains(ACoverLink* Link)
{
	return CoverLinkRefs.ContainsItem(FActorReference(Link, *Link->GetGuid()));
}
#endif

IMPLEMENT_CLASS(ACoverGroup);

#if WITH_EDITOR
void ACoverGroup::CheckForErrors()
{
	Super::CheckForErrors();
	TArray<INT> ContainedNetworkIDs;
	for (INT Idx = 0; Idx < CoverLinkRefs.Num(); Idx++)
	{
		ACoverLink *Link = Cast<ACoverLink>(~CoverLinkRefs(Idx));
		if (Link != NULL)
		{
			ContainedNetworkIDs.AddUniqueItem(Link->NetworkID);
		}
	}
	if (ContainedNetworkIDs.Num() > 1)
	{
		GWarn->MapCheck_Add( MCTYPE_ERROR, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_ReferencesLinksInDifferentNavNetwork" ), *GetName() ) ), TEXT( "ReferencesLinksInDifferentNavNetwork" ) );
	}
}
#endif

void ACoverGroup::EnableGroup()
{
	for( INT Idx = 0; Idx < CoverLinkRefs.Num(); Idx++ )
	{
		ACoverLink* Link = Cast<ACoverLink>(CoverLinkRefs(Idx).Nav());
		if( Link )
		{
			Link->eventSetDisabled(FALSE);
		}
		else
		{
			CoverLinkRefs.Remove( Idx--, 1 );
		}
	}
}

void ACoverGroup::DisableGroup()
{
	for( INT Idx = 0; Idx < CoverLinkRefs.Num(); Idx++ )
	{
		ACoverLink* Link = Cast<ACoverLink>(CoverLinkRefs(Idx).Nav());
		if( Link )
		{
			Link->eventSetDisabled(TRUE);
		}
		else
		{
			CoverLinkRefs.Remove( Idx--, 1 );
		}
	}
}

void ACoverGroup::ToggleGroup()
{
	for( INT Idx = 0; Idx < CoverLinkRefs.Num(); Idx++ )
	{
		ACoverLink* Link = Cast<ACoverLink>(CoverLinkRefs(Idx).Nav());
		if( Link )
		{
			Link->eventSetDisabled(!Link->bDisabled);
		}
		else
		{
			CoverLinkRefs.Remove( Idx--, 1 );
		}
	}
}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void ACoverGroup::PostLoad()
{
	Super::PostLoad();
}
#endif

void ACoverGroup::GetActorReferences(TArray<FActorReference*> &ActorRefs, UBOOL bIsRemovingLevel)
{
	Super::GetActorReferences(ActorRefs,bIsRemovingLevel);
	for (INT Idx = 0; Idx < CoverLinkRefs.Num(); Idx++)
	{
		FActorReference &ActorRef = CoverLinkRefs(Idx);
		if (ActorRef.Guid.IsValid())
		{
			if ((bIsRemovingLevel && ActorRef.Actor != NULL) ||
				(!bIsRemovingLevel && ActorRef.Actor == NULL))
			{
				ActorRefs.AddItem(&ActorRef);
			}
		}
	}
}

void ACoverGroup::AutoFillGroup( ECoverGroupFillAction CGFA, TArray<ACoverLink*>& Links )
{
	// If overwriting or clearing or filling by cylinder
	if( CGFA == CGFA_Overwrite ||
		CGFA == CGFA_Clear ||
		(CGFA != CGFA_Remove && CGFA != CGFA_Add) )
	{
		// Empty list
		CoverLinkRefs.Empty();
	}

	// If overwriting or adding selected items
	if( CGFA == CGFA_Overwrite || CGFA == CGFA_Add )
	{
		for( INT Idx = 0; Idx < Links.Num(); Idx++ )
		{
			// Add to the list
			CoverLinkRefs.AddUniqueItem( FActorReference(Links(Idx),*Links(Idx)->GetGuid()) );
		}
	}
	else
		// Otherwise, if removing selected items
		if( CGFA == CGFA_Remove )
		{
			// Go through each cover link
			for( INT Idx = 0; Idx < Links.Num(); Idx++ )
			{
				// Remove from the list
				for (INT RefIdx = 0; RefIdx < CoverLinkRefs.Num(); RefIdx++)
				{
					if (CoverLinkRefs(RefIdx).Actor ==  Links(Idx) ||
						CoverLinkRefs(RefIdx).Guid  == *Links(Idx)->GetGuid())
					{
						CoverLinkRefs.Remove(RefIdx--,1);
						break;
					}
				}
			}
		}
		else
			// Otherwise, fill by cylinder
			if( CGFA == CGFA_Cylinder )
			{
				FLOAT RadiusSq = AutoSelectRadius * AutoSelectRadius;
				for( FActorIterator It; It; ++It )
				{
					ANavigationPoint *Nav = Cast<ANavigationPoint>(*It);
					if ( !Nav )
					{
						continue;
					}

					ACoverLink* Link = Cast<ACoverLink>(Nav);
					if( !Link )
					{
						continue;
					}

					FVector LinkToGroup = Link->Location - Location;
					// If link is outside the vertical range of cylinder
					if( AutoSelectHeight > 0 )
					{
						if( Link->Location.Z > Location.Z ||
							LinkToGroup.Z < -AutoSelectHeight )
						{
							continue;
						}
					}
					else
					{
						if( Link->Location.Z < Location.Z ||
							LinkToGroup.Z > -AutoSelectHeight )
						{
							continue;
						}
					}

					// If link is outside lateral range of cylinder
					FLOAT DistSq2D = LinkToGroup.SizeSquared2D();
					if( DistSq2D > RadiusSq )
					{
						continue;
					}

					// Link is within cylinder
					// Add to list of links
					CoverLinkRefs.AddUniqueItem( FActorReference(Link,*Link->GetGuid()) );
				}
			}

			ForceUpdateComponents(FALSE,FALSE);
}

/**
* @return	TRUE if the elements of the specified vector have the same value, within the specified tolerance.
*/
static inline UBOOL AllComponentsEqual(const FVector& Vec, FLOAT Tolerance=KINDA_SMALL_NUMBER)
{
	return Abs( Vec.X - Vec.Y ) < Tolerance && Abs( Vec.X - Vec.Z ) < Tolerance && Abs( Vec.Y - Vec.Z ) < Tolerance;
}

#if WITH_EDITOR
void ACoverGroup::EditorApplyScale(const FVector& DeltaScale, const FMatrix& ScaleMatrix, const FVector* PivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown)
{
	const FVector ModifiedScale = DeltaScale * 500.0f;

	if ( bCtrlDown )
	{
		// CTRL+Scaling modifies AutoSelectHeight.  This is for convenience, so that height
		// can be changed without having to use the non-uniform scaling widget (which is
		// inaccessable with spacebar widget cycling).
		AutoSelectHeight += ModifiedScale.X;
		AutoSelectHeight = Max( 0.0f, AutoSelectHeight );
	}
	else
	{
		AutoSelectRadius += ModifiedScale.X;
		AutoSelectRadius = Max( 0.0f, AutoSelectRadius );

		// If non-uniformly scaling, Z scale affects height and Y can affect radius too.
		if ( !AllComponentsEqual(ModifiedScale) )
		{
			AutoSelectHeight += -ModifiedScale.Z;
			AutoSelectHeight = Max( 0.0f, AutoSelectHeight );

			AutoSelectRadius += ModifiedScale.Y;
			AutoSelectRadius = Max( 0.0f, AutoSelectRadius );
		}
	}
}
#endif
