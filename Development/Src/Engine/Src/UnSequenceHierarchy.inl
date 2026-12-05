/** Construct full path name of this Sequence Object, by traversing up through parent Sequences until we get to the root Sequence. */
FString USequenceObject::GetSeqObjFullName()
{
	FString SeqTitle = GetName();
	USequence *ParentSeq = ParentSequence;
	while (ParentSeq != NULL)
	{
		SeqTitle = FString::Printf(TEXT("%s.%s"), *ParentSeq->GetName(), *SeqTitle);
		ParentSeq = ParentSeq->ParentSequence;
	}

	return SeqTitle;
}

/**
 * Traverses the outer chain until a non-sequence object is found, starting with this object.
 *
 * @erturn	a pointer to the first object (including this one) in the Outer chain that does
 *			not have another sequence object as its Outer.
 */
USequence* USequenceObject::GetRootSequence( UBOOL bOuterFallback/*=FALSE*/ )
{
	USequence* RootSeq = GetParentSequenceRoot();
	if ( RootSeq == NULL )
	{
		if ( bOuterFallback )
		{
			for ( UObject* NextOuter = this; NextOuter; NextOuter = NextOuter->GetOuter() )
			{
				USequence* OuterSequence = Cast<USequence>(NextOuter);
				if ( OuterSequence == NULL )
				{
					break;
				}
				else
				{
					RootSeq = OuterSequence;
				}
			}
		}
		else
		{
			RootSeq = Cast<USequence>(this);
		}
	}

	checkf(RootSeq, TEXT("No root sequence for %s, %s"),*GetFullName(),ParentSequence != NULL ? *ParentSequence->GetFullName() : TEXT("NO PARENT"));
	return RootSeq;
}
/**
 * Traverses the outer chain until a non-sequence object is found, starting with this object.
 *
 * @erturn	a pointer to the first object (including this one) in the Outer chain that does
 *			not have another sequence object as its Outer.
 */
const USequence* USequenceObject::GetRootSequence( UBOOL bOuterFallback/*=FALSE*/ ) const
{
	const USequence* RootSeq = GetParentSequenceRoot();
	if ( RootSeq == NULL )
	{
		if ( bOuterFallback )
		{
			for ( const UObject* NextOuter = this; NextOuter; NextOuter = NextOuter->GetOuter() )
			{
				const USequence* OuterSequence = ConstCast<USequence>(NextOuter);
				if ( OuterSequence == NULL )
				{
					break;
				}
				else
				{
					RootSeq = OuterSequence;
				}
			}
		}
		else
		{
			RootSeq = ConstCast<USequence>(this);
		}
	}

	checkf(RootSeq, TEXT("No root sequence for %s, %s"),*GetFullName(),ParentSequence != NULL ? *ParentSequence->GetFullName() : TEXT("NO PARENT"));
	return RootSeq;
}

/**
 * Traverses the outer chain until a non-sequence object is found, starting with this object's ParentSequence.
 *
 * @erturn	a pointer to the first object (not including this one) in the Outer chain that does
 *			not have another sequence object as its Outer.
 */
USequence* USequenceObject::GetParentSequenceRoot( UBOOL bOuterFallback/*=FALSE*/ ) const
{
	USequence* RootSeq = NULL;
	if ( ParentSequence != NULL )
	{
		RootSeq = ParentSequence->GetParentSequenceRoot(bOuterFallback);
		if ( RootSeq == NULL )
		{
			RootSeq = ParentSequence;
		}
	}
	else
	{
		for ( UObject* NextOuter = GetOuter(); NextOuter; NextOuter = NextOuter->GetOuter() )
		{
			USequence* OuterSequence = Cast<USequence>(NextOuter);
			if ( OuterSequence == NULL )
			{
				break;
			}
			else
			{
				RootSeq = OuterSequence;
			}
		}
	}

	return RootSeq;
}

void USequence::FindSeqObjectsByClass(UClass* DesiredClass, TArray<USequenceObject*>& OutputObjects,
	UBOOL bRecursive) const
{
	for (INT Index = 0; Index < SequenceObjects.Num(); ++Index)
	{
		USequenceObject* Object = SequenceObjects(Index);
		if (Object != NULL && Object->IsA(DesiredClass))
		{
			OutputObjects.AddItem(Object);
		}
	}

	if (bRecursive)
	{
		if (GIsGame)
		{
			for (INT Index = 0; Index < NestedSequences.Num(); ++Index)
			{
				if (USequence* Sequence = NestedSequences(Index))
				{
					Sequence->FindSeqObjectsByClass(DesiredClass, OutputObjects, bRecursive);
				}
			}
		}
		else
		{
			for (INT Index = 0; Index < SequenceObjects.Num(); ++Index)
			{
				if (USequence* Sequence = Cast<USequence>(SequenceObjects(Index)))
				{
					Sequence->FindSeqObjectsByClass(DesiredClass, OutputObjects, bRecursive);
				}
			}
		}
	}
}

void USequence::execFindSeqObjectsByClass(FFrame &Stack,RESULT_DECL)
{
	P_GET_OBJECT(UClass, DesiredClass);
	P_GET_UBOOL(bRecursive);
	P_GET_TARRAY_REF(USequenceObject*,OutputObjects);
	P_FINISH;

#if !UE3_RETAIL_NATIVE_LOOKUP
	check( DesiredClass->IsChildOf(USequenceObject::StaticClass()) );
#endif

	FindSeqObjectsByClass(DesiredClass, OutputObjects, bRecursive);
}
