/* ==========================================================================================================
	Switches (USeqCond_SwitchBase)
========================================================================================================== */
void USeqCond_SwitchBase::Activated()
{
#if !UE3_RETAIL_NATIVE_LOOKUP
	Super::Activated();
#endif

	TArray<INT> ActivateIndices;
	GetOutputLinksToActivate(ActivateIndices);
	for ( INT Idx = 0; Idx < ActivateIndices.Num(); Idx++ )
	{
		checkSlow(OutputLinks.IsValidIndex(ActivateIndices(Idx)));

		FSeqOpOutputLink& Link = OutputLinks(ActivateIndices(Idx));
		Link.ActivateOutputLink();
	}
}

void USeqCond_SwitchBase::UpdateDynamicLinks()
{
	Super::UpdateDynamicLinks();

	INT CurrentValueCount = GetSupportedValueCount();

	// If there are too many output Links
	if( OutputLinks.Num() > CurrentValueCount )
	{
		// Search through each output description and see if the name matches the
		// remaining class names.
		for( INT LinkIndex = OutputLinks.Num() - 1; LinkIndex >= 0; LinkIndex-- )
		{
			INT ValueIndex = FindCaseValueIndex(LinkIndex);
			if ( ValueIndex == INDEX_NONE )
			{
				OutputLinks(LinkIndex).Links.Empty();
				OutputLinks.Remove( LinkIndex );
			}
		}
	}

	// If there aren't enough output Links, add some
	if ( OutputLinks.Num() < CurrentValueCount )
	{
		// want to insert the new output links at the end of the list just before the "default" item
		INT InsertIndex	= Max<INT>( OutputLinks.Num() - 1, 0 );
		OutputLinks.InsertZeroed( InsertIndex, CurrentValueCount - OutputLinks.Num() );
	}

	// make sure we have a "default" item in the OutputLinks array
	INT DefaultIndex = OutputLinks.Num() - 1;
	if ( DefaultIndex < 0 || OutputLinks(DefaultIndex).LinkDesc != TEXT("Default") )
	{
		DefaultIndex = OutputLinks.AddZeroed();
	}

	OutputLinks(DefaultIndex).LinkDesc = TEXT("Default");

	// make sure that the value array contains a "default" item as well
	eventVerifyDefaultCaseValue();

	// Make sure the LinkDesc for each output link matches the value in the value array
	for( INT LinkIndex = 0; LinkIndex < OutputLinks.Num() - 1; LinkIndex++ )
	{
		OutputLinks(LinkIndex).LinkDesc = GetCaseValueString(LinkIndex);
	}
}

/* ==========================================================================================================
	USeqCond_SwitchObject
========================================================================================================== */
/* === USeqCond_SwitchBase interface === */
/**
 * Returns the index of the OutputLink to activate for the specified object.
 *
 * @param	out_LinksToActivate
 *						the indexes [into the OutputLinks array] for the most appropriate OutputLinks to activate
 *						for the specified object, or INDEX_NONE if none are found.  Should only contain 0 or 1 elements
 *						unless one of the matching cases is configured to fall through.
 *
 * @return	TRUE if at least one match was found, FALSE otherwise.
 */
UBOOL USeqCond_SwitchObject::GetOutputLinksToActivate( TArray<INT>& out_LinksToActivate )
{
	UBOOL bResult = FALSE;

	TArray<UObject**> ObjVars;
	GetObjectVars(ObjVars, TEXT("Object"));

	// For each item in the Object list
	for( INT ObjIdx = 0; ObjIdx < ObjVars.Num(); ObjIdx++ )
	{
		// If this entry is invalid - skip
		if ( ObjVars(ObjIdx) == NULL )
		{
			continue;
		}

		UBOOL bFoundMatch = FALSE;
		for ( INT ValueIndex = 0; ValueIndex < SupportedValues.Num(); ValueIndex++ )
		{
			FSwitchObjectCase& Value = SupportedValues(ValueIndex);
			if ( !Value.bDefaultValue && Value.ObjectValue == *(ObjVars(ObjIdx)) )
			{
				out_LinksToActivate.AddUniqueItem(ValueIndex);
				bResult = bFoundMatch = TRUE;

				if ( !Value.bFallThru )
				{
					break;
				}
			}
		}

		if ( !bFoundMatch && SupportedValues.Num() > 0 )
		{
			out_LinksToActivate.AddUniqueItem(SupportedValues.Num() - 1);
			// don't set bResult to TRUE if we're activating the default item
		}
	}

	return bResult;
}

/**
 * Returns the index [into the switch op's array of values] that corresponds to the specified OutputLink.
 *
 * @param	OutputLinkIndex		index into [into the OutputLinks array] to find the corresponding value index for
 *
 * @return	INDEX_NONE if no value was found which matches the specified output link.
 */
INT USeqCond_SwitchObject::FindCaseValueIndex( INT OutputLinkIndex ) const
{
	INT Result = INDEX_NONE;

	if ( OutputLinks.IsValidIndex(OutputLinkIndex) )
	{
		if ( OutputLinks(OutputLinkIndex).LinkDesc == TEXT("Default") )
		{
			for ( INT ValueIndex = SupportedValues.Num() - 1; ValueIndex >= 0; ValueIndex-- )
			{
				if ( SupportedValues(ValueIndex).bDefaultValue )
				{
					Result = ValueIndex;
					break;
				}
			}
		}
		else
		{
			for ( INT ValueIndex = 0; ValueIndex < SupportedValues.Num(); ValueIndex++ )
			{
				const FSwitchObjectCase& Value = SupportedValues(ValueIndex);
				if ( Value.ObjectValue != NULL && Value.ObjectValue->GetName() == OutputLinks(OutputLinkIndex).LinkDesc )
				{
					Result = ValueIndex;
					break;
				}
			}
		}
	}

	return Result;
}

/** Returns the number of elements in this switch op's array of values. */
INT USeqCond_SwitchObject::GetSupportedValueCount() const
{
	return SupportedValues.Num();
}

/**
 * Returns a string representation of the value at the specified index.  Used to populate the LinkDesc for the OutputLinks array.
 */
FString USeqCond_SwitchObject::GetCaseValueString( INT ValueIndex ) const
{
	FString Result;

	if ( SupportedValues.IsValidIndex(ValueIndex) )
	{
		if ( SupportedValues(ValueIndex).bDefaultValue )
		{
			Result = TEXT("Default");
		}
		else
		{
			Result = SupportedValues(ValueIndex).ObjectValue->GetName();
		}
	}

	return Result;
}

/* ==========================================================================================================
	USeqCond_SwitchClass
========================================================================================================== */
/* === USeqCond_SwitchBase interface === */
/**
 * Returns the index of the OutputLink to activate for the specified object.
 *
 * @param	out_LinksToActivate
 *						the indexes [into the OutputLinks array] for the most appropriate OutputLinks to activate
 *						for the specified object, or INDEX_NONE if none are found.  Should only contain 0 or 1 elements
 *						unless one of the matching cases is configured to fall through.
 *
 * @return	TRUE if at least one match was found, FALSE otherwise.
 */
UBOOL USeqCond_SwitchClass::GetOutputLinksToActivate( TArray<INT>& out_LinksToActivate )
{
	UBOOL bResult = FALSE;

	TArray<UObject**> ObjList;
	GetObjectVars( ObjList, TEXT("Object") );

	// For each item in the Object list
	for( INT ObjIdx = 0; ObjIdx < ObjList.Num(); ObjIdx++ )
	{
		// If actor is invalid - skip
		if (ObjList(ObjIdx) == NULL || (*ObjList(ObjIdx)) == NULL)
		{
			continue;
		}

		UBOOL bExit = FALSE;

		// Check it against each item in the names list (while the exit flag hasn't been marked)
		for( INT OutIdx = 0; OutIdx < ClassArray.Num() && !bExit; OutIdx++ )
		{
			if ( ClassArray(OutIdx).ClassName == NAME_Default )
			{
				// Set impulse and exit if we found default
				out_LinksToActivate.AddUniqueItem(OutIdx);
				bExit = TRUE;
				// don't set bResult to TRUE if we're activating the default item
				break;
			}
			else
			{
				// Search the class tree to see if it matches the name on this output index
				UObject* CurObj = *ObjList(ObjIdx);
				for( UClass* TempClass = CurObj->GetClass(); TempClass; TempClass = TempClass->GetSuperClass() )
				{
					FName CurName = ClassArray(OutIdx).ClassName;
					// If the Object matches a class in this hierarchy
					if( TempClass->GetFName() == CurName )
					{
						// Set the output impulse
						out_LinksToActivate.AddUniqueItem(OutIdx);
						bResult = TRUE;

						// If we aren't supposed to fall through - exit
						if( !ClassArray(OutIdx).bFallThru )
						{
							bExit = TRUE;
							break;
						}
					}
				}
			}
		}
	}

	return bResult;
}

/**
 * Returns the index [into the switch op's array of values] that corresponds to the specified OutputLink.
 *
 * @param	OutputLinkIndex		index into [into the OutputLinks array] to find the corresponding value index for
 *
 * @return	INDEX_NONE if no value was found which matches the specified output link.
 */
INT USeqCond_SwitchClass::FindCaseValueIndex( INT OutputLinkIndex ) const
{
	INT Result = INDEX_NONE;

	// Search through each output description and see if the name matches the
	// remaining class names.
	for( Result = ClassArray.Num() - 1; Result >= 0; Result-- )
	{
		if ( OutputLinks(OutputLinkIndex).LinkDesc == ClassArray(Result).ClassName.ToString() )
		{
			break;
		}
	}

	return Result;
}

/** Returns the number of elements in this switch op's array of values. */
INT USeqCond_SwitchClass::GetSupportedValueCount() const
{
	return ClassArray.Num();
}

/**
 * Returns a string representation of the value at the specified index.  Used to populate the LinkDesc for the OutputLinks array.
 */
FString USeqCond_SwitchClass::GetCaseValueString( INT ValueIndex ) const
{
	FString Result;

	if ( ClassArray.IsValidIndex(ValueIndex) )
	{
		Result = ClassArray(ValueIndex).ClassName.ToString();
	}

	return Result;
}

