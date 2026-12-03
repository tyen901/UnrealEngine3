// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"
#include "EnginePrefabClasses.h"

/**
 * Determines whether this object is contained within a UPrefab.
 *
 * @param	OwnerPrefab		if specified, receives a pointer to the owning prefab.
 *
 * @return	TRUE if this object is contained within a UPrefab; FALSE if it IS a UPrefab or not contained within one.
 */
UBOOL UObject::IsAPrefabArchetype( UObject** OwnerPrefab/*=NULL*/ ) const
{
	UBOOL bResult = FALSE;
	for ( UObject* CheckOuter = GetOuter(); CheckOuter; CheckOuter = CheckOuter->GetOuter() )
	{
		if ( CheckOuter->IsA(UPrefab::StaticClass()) )
		{
			if ( OwnerPrefab != NULL )
			{
				*OwnerPrefab = CheckOuter;
			}
			bResult = TRUE;
			break;
		}
	}
	return bResult;
}

/**
 * @return		TRUE if the object is part of a prefab instance.
 */
UBOOL UObject::IsInPrefabInstance() const
{
	// See if it actually is a APrefabInstance actor.
	if( IsA(APrefabInstance::StaticClass()) )
	{
		return TRUE;
	}

	// Look at the archetype this object using, and see if it is part of a prefab.
	const UObject* Archetype = GetArchetype();
	checkMsg( Archetype, "Object has no archetype" );

	return Archetype->IsAPrefabArchetype();
}

static USequence* GetPrefabQuerySequence(const USequenceObject& Object)
{
	USequence* Sequence = Object.ParentSequence;
#if UE3_RETAIL_NATIVE_LOOKUP
	return Sequence != NULL && !Object.IsA(USequence::StaticClass()) ? Sequence : NULL;
#else
	if (Sequence != NULL)
	{
		return Sequence;
	}
	for (UObject* Outer = Object.GetOuter(); Outer != NULL; Outer = Outer->GetOuter())
	{
		if (USequence* OuterSequence = Cast<USequence>(Outer))
		{
			return OuterSequence;
		}
	}
	return NULL;
#endif
}

UBOOL USequenceObject::IsAPrefabArchetype(UObject** OwnerPrefab) const
{
	if (USequence* Sequence = GetPrefabQuerySequence(*this))
	{
		return Sequence->IsAPrefabArchetype(OwnerPrefab);
	}
	return Super::IsAPrefabArchetype(OwnerPrefab);
}

UBOOL USequenceObject::IsInPrefabInstance() const
{
	if (USequence* Sequence = GetPrefabQuerySequence(*this))
	{
		return Sequence->IsInPrefabInstance();
	}
	return Super::IsInPrefabInstance();
}
