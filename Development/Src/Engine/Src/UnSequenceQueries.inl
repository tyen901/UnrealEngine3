void USequenceOp::execGetObjectVars(FFrame &Stack,RESULT_DECL)
{
	P_GET_TARRAY_REF(UObject*,outObjVars);
	P_GET_STR_OPTX(inDesc,TEXT(""));
	P_FINISH;
	TArray<UObject**> ObjVars;
	GetObjectVars(ObjVars,inDesc != TEXT("") ? *inDesc : NULL);
	if (ObjVars.Num() > 0)
	{
		for (INT Idx = 0; Idx < ObjVars.Num(); Idx++)
		{
			outObjVars.AddItem( *ObjVars(Idx) );
		}
	}
}

void USequenceOp::execGetBoolVars(FFrame &Stack,RESULT_DECL)
{
	P_GET_TARRAY_REF(BYTE,outBoolVars);
	P_GET_STR_OPTX(inDesc,TEXT(""));
	P_FINISH;
	TArray<UBOOL*> BoolVars;

	GetBoolVars(BoolVars,inDesc != TEXT("") ? *inDesc : NULL);
	if( BoolVars.Num() > 0 )
	{
		for( INT Idx = 0; Idx < BoolVars.Num(); Idx++ )
		{
			outBoolVars.AddItem( *BoolVars(Idx) ? 1 : 0 );
		}
	}
}

void USequenceOp::execLinkedVariables(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UClass, VarClass);
	P_GET_OBJECT_REF(USequenceVariable, OutVariable);
	P_GET_STR_OPTX(InDesc, TEXT(""));
	P_FINISH;

	if (VarClass == NULL)
	{
		Stack.Logf(NAME_ScriptWarning, TEXT("VarClass of None passed into SequenceOp::LinkedVariables()"));
		SKIP_ITERATOR;
	}
	else
	{
		INT LinkIndex = 0;
		// Retail carries the variable cursor across matching ports.
		INT VariableIndex = 0;

		PRE_ITERATOR;
			// get the next SequenceVariable in the iteration
			OutVariable = NULL;
			while (LinkIndex < VariableLinks.Num() && OutVariable == NULL)
			{
				if (VariableLinks(LinkIndex).LinkDesc == InDesc || InDesc == TEXT(""))
				{
					while (VariableIndex < VariableLinks(LinkIndex).LinkedVariables.Num() && OutVariable == NULL)
					{
						USequenceVariable* TestVar = VariableLinks(LinkIndex).LinkedVariables(VariableIndex);
						if (TestVar != NULL && TestVar->IsA(VarClass))
						{
							OutVariable = TestVar;
						}
						VariableIndex++;
					}
					if (OutVariable == NULL)
					{
						LinkIndex++;
#if !UE3_RETAIL_NATIVE_LOOKUP
						VariableIndex = 0;
#endif
					}
				}
				else
				{
					LinkIndex++;
				}
			}
			if (OutVariable == NULL)
			{
				EXIT_ITERATOR;
				break;
			}
		POST_ITERATOR;
	}
}

UBOOL USequenceOp::HasLinkedOps( UBOOL bConsiderInputLinks/*=FALSE*/ ) const
{
	UBOOL bResult = FALSE;

	// check all OutputLinks
	for ( INT LinkIndex = 0; !bResult && LinkIndex < OutputLinks.Num(); LinkIndex++ )
	{
		const FSeqOpOutputLink& OutputLink = OutputLinks(LinkIndex);
		for ( INT OpIndex = 0; OpIndex < OutputLink.Links.Num(); OpIndex++ )
		{
			if ( OutputLink.Links(OpIndex).LinkedOp != NULL )
			{
				bResult = TRUE;
				break;
			}
		}
	}

	// check VariableLinks
	for ( INT LinkIndex = 0; !bResult && LinkIndex < VariableLinks.Num(); LinkIndex++ )
	{
		const FSeqVarLink& VarLink = VariableLinks(LinkIndex);
		for ( INT OpIndex = 0; OpIndex < VarLink.LinkedVariables.Num(); OpIndex++ )
		{
			if ( VarLink.LinkedVariables(OpIndex) != NULL )
			{
				bResult = TRUE;
				break;
			}
		}
	}

	// check the EventLinks
	for ( INT LinkIndex = 0; !bResult && LinkIndex < EventLinks.Num(); LinkIndex++ )
	{
		const FSeqEventLink& EventLink = EventLinks(LinkIndex);
		for ( INT OpIndex = 0; OpIndex < EventLink.LinkedEvents.Num(); OpIndex++ )
		{
			if ( EventLink.LinkedEvents(OpIndex) != NULL )
			{
				bResult = TRUE;
				break;
			}
		}
	}

	// check InputLinks, if desired
	if ( !bResult && bConsiderInputLinks )
	{
		for ( INT LinkIndex = 0; LinkIndex < InputLinks.Num(); LinkIndex++ )
		{
			const FSeqOpInputLink& InputLink = InputLinks(LinkIndex);
			if ( InputLink.LinkedOp != NULL )
			{
				bResult = TRUE;
				break;
			}
		}
	}

	return bResult;
}

UBOOL USequenceOp::ActivateOutputLink(INT OutputIdx)
{
	return OutputLinks.IsValidIndex(OutputIdx) && OutputLinks(OutputIdx).ActivateOutputLink();
}

UBOOL USequenceOp::ActivateNamedOutputLink(const FString& LinkDesc)
{
	for (INT Index = 0; Index < OutputLinks.Num(); ++Index)
	{
		if (OutputLinks(Index).LinkDesc == LinkDesc)
		{
			return ActivateOutputLink(Index);
		}
	}
	return FALSE;
}
