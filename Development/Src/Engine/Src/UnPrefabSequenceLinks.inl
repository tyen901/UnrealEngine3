/**
 *	Ensure that any Output, Variable or Event connectors only Point to Objects with the same Outer (ie are in the same Sequence).
 *	Also remove NULL Links, or Links to inputs that do not exist.
 */
void USequenceOp::CleanupConnections()
{
	// first check output logic Links
	for(INT Idx = 0; Idx < OutputLinks.Num(); Idx++)
	{
		for(INT LinkIdx = 0; LinkIdx < OutputLinks(Idx).Links.Num(); LinkIdx++)
		{
			USequenceOp* SeqOp = OutputLinks(Idx).Links(LinkIdx).LinkedOp;
			INT InputIndex = OutputLinks(Idx).Links(LinkIdx).InputLinkIdx;

			if(	!SeqOp || SeqOp->GetOuter() != GetOuter() || InputIndex >= SeqOp->InputLinks.Num() )
			{
				Modify();
				OutputLinks(Idx).Links.Remove(LinkIdx--,1);
			}
		}
	}

	// next check variables
	for (INT Idx = 0; Idx < VariableLinks.Num(); Idx++)
	{
		for (INT VarIdx = 0; VarIdx < VariableLinks(Idx).LinkedVariables.Num(); VarIdx++)
		{
			USequenceVariable* SeqVar = VariableLinks(Idx).LinkedVariables(VarIdx);
			if(	!SeqVar || SeqVar->GetOuter() != GetOuter())
			{
				Modify();
				VariableLinks(Idx).LinkedVariables.Remove(VarIdx--,1);
			}
		}
	}

	// Events
	for(INT Idx = 0; Idx < EventLinks.Num(); Idx++)
	{
		for(INT evtIdx = 0; evtIdx < EventLinks(Idx).LinkedEvents.Num(); evtIdx++)
		{
			USequenceEvent* SeqEvent = EventLinks(Idx).LinkedEvents(evtIdx);
			if( !SeqEvent || SeqEvent->GetOuter() != GetOuter())
			{
				Modify();
				EventLinks(Idx).LinkedEvents.Remove(evtIdx--,1);
			}
		}
	}
}

/**
 * Get the sequence which contains all PrefabInstance sequences.
 *
 * @param	bCreateIfNecessary		indicates whether the Prefabs sequence should be created if it doesn't exist.
 *
 * @return	pointer to the sequence which serves as the parent for all PrefabInstance sequences in the map.
 */
USequence* USequence::GetPrefabsSequence( UBOOL bCreateIfNecessary/*=TRUE*/ )
{
	USequence* Result = NULL;

	// Look through existing subsequences to see if we have one called Prefabs,
	for(INT i=0; i<SequenceObjects.Num(); i++)
	{
		USequence* SubSeq = Cast<USequence>( SequenceObjects(i) );
		if ( SubSeq && SubSeq->IsPrefabSequenceContainer() )
		{
			// return it if we found it
			Result = SubSeq;
			break;
		}
	}

	if ( Result == NULL && bCreateIfNecessary )
	{
		// We didn't find one, so create it now - at (0,0)
		USequence* NewPrefabsSequence = ConstructObject<UPrefabSequenceContainer>(UPrefabSequenceContainer::StaticClass(), this, PREFAB_SEQCONTAINER_NAME, RF_Transactional);
		NewPrefabsSequence->ObjName = PREFAB_SEQCONTAINER_NAME;
		NewPrefabsSequence->bDeletable = FALSE;

		// Add to sequence objects array.
		if ( AddSequenceObject(NewPrefabsSequence) )
		{
			// If we have begun play..
			if( GWorld->HasBegunPlay() )
			{
				// ..add to optimised 'Nested Sequences' array.
				NestedSequences.AddUniqueItem(NewPrefabsSequence);
			}

			Result = NewPrefabsSequence;
		}
	}

	return Result;
}

/** Utility class for making a unique name within a sequence. */
static FName MakeUniqueSubsequenceName( UObject* Outer, USequence* SubSeq )
{
	TCHAR NewBase[NAME_SIZE], Result[MAX_SPRINTF];
	TCHAR TempIntStr[MAX_SPRINTF]=TEXT("");

	// Make base name sans appended numbers.
	appStrcpy( NewBase, *SubSeq->GetName() );
	TCHAR* End = NewBase + appStrlen(NewBase);
	while( End>NewBase && (appIsDigit(End[-1]) || End[-1] == TEXT('_')) )
		End--;
	*End = 0;

	// Append numbers to base name.
	INT TryNum = 0;
	do
	{
		appSprintf( TempIntStr, TEXT("_%i"), TryNum++ );
		appStrncpy( Result, NewBase, MAX_SPRINTF-appStrlen(TempIntStr)-1 );
		appStrcat( Result, TempIntStr );
	}
	while( FindObject<USequenceObject>( Outer, Result ) );

	return Result;
}

/**
 * Look through levels contrary to the current objects scope and ensure no other name conflicts would be present
 *
 * @param	InName			the name to search for
 * @param	ParentName		the name of the parent sequence
 * @param	Flags			Flags for how the object is renamed
 *
 * @return	TRUE if at least one object was found and successfully renamed.
 */
UBOOL USequence::RenameAllObjectsInOtherLevels( const FName& InName, const FName& ParentName, ERenameFlags Flags )
{
	UBOOL bFoundRef = FALSE;
	for (TObjectIterator<UObject> It; It; ++It)
	{
		// Compare the name of the current object to that chosen, and ensure that the parent does not match that of the object
		// as renaming of these is done in the ClearNameUsage Fn
		UObject* Object = *It;
		if( InName == Object->GetFName() && Object->GetOuter() && Object->GetOuter()->GetFName() != ParentName )
		{
			const FName OldName = Object->GetFName();
			Object->Rename(NULL, NULL, Flags );
			const FName NewName = Object->GetFName();
//		debugfSlow( TEXT("Renamed %s to %s"), *OldName.ToString(), *NewName.ToString() );
			if ( Object->IsA(USequenceObject::StaticClass()) )	// @TB if the above loop is changed to <USequenceObject>, then this line isn't needed
			{
				// Check to see if any USequenceOp's which reference this variable need to change too
				for (TObjectIterator<USequenceOp> Itt; Itt; ++Itt)
				{
					USequenceOp* SequenceOp = *Itt;
					for (INT i = 0; i < SequenceOp->VariableLinks.Num(); i++)
					{
						FSeqVarLink& SeqVarLink = SequenceOp->VariableLinks(i);
						if ( SeqVarLink.LinkVar == OldName )
						{
//						debugfSlow( TEXT("Renaming %s to %s"), *SeqVarLink.LinkVar.ToString(), *NewName.ToString() );
							SeqVarLink.LinkVar = NewName;
						}
					}
				}
			}
			bFoundRef = TRUE;
		}
	}
	return bFoundRef;
}

/**
 * Ensures that the specified name can be used to create an object using this sequence as its Outer.  If any objects are found using
 * the specified name, they will be renamed.
 *
 * @param	InName			the name to search for
 * @param	RenameFlags		a bitmask of flags used to modify the behavior of a rename operation.
 *
 * @return	TRUE if at least one object was found and successfully renamed.
 */
UBOOL USequence::ClearNameUsage(FName InName, ERenameFlags RenameFlags/*=REN_None*/)
{
	UBOOL bResult = FALSE;

	// Make sure this name is unique within this sequence.
	USequenceObject* Found=NULL;
	if( InName != NAME_None )
	{
		Found = FindObject<USequenceObject>( this, *InName.ToString() );
	}

	// If there is already a SeqObj with this name, rename it.
	if( Found )
	{
		checkSlow(Found->GetTypedOuter<USequence>() == this);
		if ( Found->GetTypedOuter<USequence>() == this )
		{
			// For renaming subsequences, we want to use its current name (not the class name) as the basis for the new name as we actually display it.
			// We also want to keep the ObjName string the same as the new name.
			USequence* FoundSeq = Cast<USequence>(Found);
			if ( FoundSeq )
			{
				FName NewFoundSeqName = MakeUniqueSubsequenceName(this, FoundSeq);
				if ( FoundSeq->Rename(*NewFoundSeqName.ToString(), this, RenameFlags) )
				{
					FoundSeq->ObjName = NewFoundSeqName.ToString();
					bResult = TRUE;
				}
			}
			else
			{
				bResult = Found->Rename(NULL, NULL, RenameFlags);
			}
		}
	}

	// Check for other objects in the package which may have the same name in other levels
	return RenameAllObjectsInOtherLevels( InName, this->GetFName(), RenameFlags ) || bResult;
}

/**
 * Ensures that all external variables contained within TopSequence or any nested sequences have names which are unique throughout
 * the entire sequence tree.  Any external variables that have the same name will be renamed.
 *
 * @param	TopSequence		the outermost sequence to search in.  specify NULL to start at the top-most sequence.
 * @param	RenameFlags		a bitmask of flags used to modify the behavior of a rename operation.
 *
 * @return	TRUE if at least one object was found and successfully renamed.
 */
UBOOL USequence::ClearExternalVariableNameUsage( USequence* TopSequence, ERenameFlags RenameFlags/*=REN_None*/ )
{
	UBOOL bResult = FALSE;

	if ( TopSequence == NULL )
	{
		TopSequence = GetParentSequenceRoot(TRUE);
		if ( TopSequence == NULL )
		{
			TopSequence = this;
		}
		check(TopSequence != NULL);
		bResult = TopSequence->ClearExternalVariableNameUsage(TopSequence, RenameFlags);
	}
	else
	{
		TArray<USequence*> ChildSequences;
		if ( ContainsObjectOfClass(SequenceObjects, &ChildSequences) )
		{
			for ( INT SeqIdx = 0; SeqIdx < ChildSequences.Num(); SeqIdx++ )
			{
				// must pass 'this' as value for TopSequence so that we don't cause infinite recursion (due to the fact that we call
				bResult = ChildSequences(SeqIdx)->ClearExternalVariableNameUsage(TopSequence, RenameFlags) || bResult;
			}
		}

		USequence* NextParentSequence = GetTypedOuter<USequence>();
		if ( NextParentSequence != NULL )
		{
			TArray<USeqVar_External*> ExternalVars;
			if ( ContainsObjectOfClass(SequenceObjects, &ExternalVars) )
			{
				for ( INT VarIdx = 0; VarIdx < ExternalVars.Num(); VarIdx++ )
				{
					USeqVar_External* ExtVar = ExternalVars(VarIdx);
					if ( NextParentSequence->ClearNameUsage(ExtVar->GetFName(), RenameFlags) )
					{
						bResult = TRUE;
					}
				}
			}
		}
	}

	return bResult;
}

/** Iterate over all SequenceObjects in this Sequence, making sure that their ParentSequence pointer points back to this Sequence. */
void USequence::CheckParentSequencePointers()
{
	FString ThisName;

	for(INT i=0; i<SequenceObjects.Num(); i++)
	{
		check(SequenceObjects(i));

		USequence* ParentSeq = SequenceObjects(i)->ParentSequence;
		if(ParentSeq != this)
		{
			FString ActualParent = ParentSeq->GetPathName();
			FString ObjectName = SequenceObjects(i)->GetPathName();
#if !FINAL_RELEASE && !NO_LOGGING
			if ( ThisName.Len() == 0 )
			{
				ThisName = GetPathName();
			}
			debugf( TEXT("ERROR! ParentSequence of '%s' is '%s' but should be '%s'"), *ObjectName, *ActualParent, *ThisName );
#endif
		}

		// See if this is a USequence, and if so, recurse into it.
		USequence* Seq = Cast<USequence>( SequenceObjects(i) );
		if(Seq)
		{
			Seq->CheckParentSequencePointers();
		}
	}
}
