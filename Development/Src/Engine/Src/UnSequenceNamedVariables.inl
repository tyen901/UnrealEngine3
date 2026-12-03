// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

IMPLEMENT_CLASS(USeqVar_External);
IMPLEMENT_CLASS(USeqVar_Named);

/**
 *	Search this Sequence and all subSequences to find USequenceVariables with the given VarName.
 *	This function can also find uses of a named variable.
 *
 *	@param	VarName			Checked against VarName (or FindVarName) to find particular Variable.
 *	@param	bFindUses		Instead of find declaration of variable with given name, will find uses of it.
 *  @param	OutputVars		Results of search - array containing found Sequence Variables which match supplied name.
 */
void USequence::FindNamedVariables(FName VarName, UBOOL bFindUses, TArray<USequenceVariable*>& OutputVars, UBOOL bRecursive) const
{
	// If no name passed in, never return variables.
	if(VarName == NAME_None)
	{
		return;
	}

	// Iterate over Objects in this Sequence
	for(INT i=0; i<SequenceObjects.Num(); i++)
	{
		if(bFindUses)
		{
			// Check any USeqVar_Named.
			USeqVar_Named* NamedVar = Cast<USeqVar_Named>( SequenceObjects(i) );
			if(NamedVar && NamedVar->FindVarName == VarName)
			{
				OutputVars.AddUniqueItem(NamedVar);
			}
		}
		else
		{
			// Check any SequenceVariables.
			USequenceVariable* SeqVar = Cast<USequenceVariable>( SequenceObjects(i) );
			if(SeqVar && SeqVar->VarName == VarName)
			{
				OutputVars.AddUniqueItem(SeqVar);
			}
		}

		// Check any subSequences.
		if (bRecursive)
		{
			USequence* SubSeq = Cast<USequence>( SequenceObjects(i) );
			if(SubSeq)
			{
				SubSeq->FindNamedVariables( VarName, bFindUses, OutputVars );
			}
		}
	}
}

//==========================
// USeqVar_External


/** PostLoad to ensure color is correct. */
void USeqVar_External::PostLoad()
{
	Super::PostLoad();
#if WITH_EDITORONLY_DATA
	if(ExpectedType)
	{
		ObjColor = ExpectedType->GetDefaultObject<USequenceVariable>()->ObjColor;
	}
#endif // WITH_EDITORONLY_DATA
}

/**
 * Overridden to update the expected variable type and parent
 * Sequence connectors.
 */
void USeqVar_External::OnConnect(USequenceObject *connObj, INT connIdx)
{
#if WITH_EDITORONLY_DATA
	USequenceOp *op = Cast<USequenceOp>(connObj);
	if ( op != NULL && op->VariableLinks.IsValidIndex(connIdx) )
	{
		FSeqVarLink& VarLink = op->VariableLinks(connIdx);

		// figure out where we're connected, and what the type is
		INT VarIdx = 0;
		if ( VarLink.LinkedVariables.FindItem(this,VarIdx) )
		{
			ExpectedType = VarLink.ExpectedType;
			USequenceVariable* Var = ExpectedType->GetDefaultObject<USequenceVariable>();
			if ( Var != NULL )
			{
				ObjColor = Var->ObjColor;
			}
		}
	}
#endif // WITH_EDITORONLY_DATA

	GetOuterUSequence()->UpdateConnectors();
	Super::OnConnect(connObj,connIdx);
}

FString USeqVar_External::GetValueStr()
{
	// if we have been Linked, reflect that in the description
	if (ExpectedType != NULL &&
		ExpectedType != USequenceVariable::StaticClass())
	{
		return FString::Printf(TEXT("Ext. %s"),*ExpectedType->GetDefaultObject<USequenceObject>()->ObjName);
	}
	else
	{
		return FString(TEXT("Ext. ???"));
	}
}

//==========================
// USeqVar_Named

/** Overridden to update the expected variable type. */
void USeqVar_Named::OnConnect(USequenceObject *connObj, INT connIdx)
{
#if WITH_EDITORONLY_DATA
	USequenceOp *op = Cast<USequenceOp>(connObj);
	if ( op != NULL && op->VariableLinks.IsValidIndex(connIdx) )
	{
		FSeqVarLink& VarLink = op->VariableLinks(connIdx);

		// figure out where we're connected, and what the type is
		INT VarIdx = 0;
		if (VarLink.LinkedVariables.FindItem(this,VarIdx))
		{
			ExpectedType = VarLink.ExpectedType;
			USequenceVariable* Var = ExpectedType->GetDefaultObject<USequenceVariable>();
			if( Var != NULL )
			{
				ObjColor = Var->ObjColor;
			}
		}
	}
#endif // WITH_EDITORONLY_DATA

	Super::OnConnect(connObj,connIdx);
}

/** Text in Named variables is VarName we are Linking to. */
FString USeqVar_Named::GetValueStr()
{
	// Show the VarName we this variable should Link to.
	if(FindVarName != NAME_None)
	{
		return FString::Printf(TEXT("< %s >"), *FindVarName.ToString());
	}
	else
	{
		return FString(TEXT("< ??? >"));
	}
}

/** PostLoad to ensure colour is correct. */
void USeqVar_Named::PostLoad()
{
	Super::PostLoad();

#if WITH_EDITORONLY_DATA
	if(ExpectedType)
	{
		ObjColor = ExpectedType->GetDefaultObject<USequenceVariable>()->ObjColor;
	}
#endif // WITH_EDITORONLY_DATA
}

/** If we changed FindVarName, update NamedVar status globally. */
void USeqVar_Named::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	UProperty* PropertyThatChanged = PropertyChangedEvent.Property;
	if( PropertyThatChanged && PropertyThatChanged->GetFName() == FName(TEXT("FindVarName")) )
	{
		if( ParentSequence != NULL )
		{
			ParentSequence->UpdateNamedVarStatus();
		}

		USequence* RootSeq = GetRootSequence();
		if( RootSeq != NULL )
		{
			RootSeq->UpdateInterpActionConnectors();
		}
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

/**
 *	Check this variable is ok, and set bStatusIsOk accordingly.
 */
void USeqVar_Named::UpdateStatus()
{
	bStatusIsOk = FALSE;
	// Do nothing if no variable name specified yet
	if (FindVarName == NAME_None)
	{
		return;
	}

	// start with the current sequence
	USequence *Seq = ParentSequence;
	while (Seq != NULL)
	{
		// look for named variables in this sequence
		TArray<USequenceVariable*> Vars;
		Seq->FindNamedVariables(FindVarName, FALSE, Vars, FALSE);

		// if one was found
		if (Vars.Num() > 0)
		{
			USequenceVariable *Var = Vars(0);
			if (Var != NULL)
			{
				// If we're referencing an External variable, use that variable's ExpectedType
				if( Var->GetClass() == USeqVar_External::StaticClass() )
				{
					ExpectedType = (Cast<USeqVar_External>(Var))->ExpectedType;
				}
				else
				{
					ExpectedType = Var->GetClass();
				}

				if (ValidateVarLinks())
				{
					bStatusIsOk = TRUE;
				}
			}
			return;
		}
		// otherwise move to the next sequence
		// special check for streaming levels
		if (Seq->ParentSequence == NULL)
		{
			// look up to the persistent level base sequence
			// since it will be the parent sequence when actually streamed in
			if (GWorld->PersistentLevel->GameSequences.Num() > 0 && Seq != GWorld->PersistentLevel->GameSequences(0))
			{
				Seq = GWorld->PersistentLevel->GameSequences(0);
			}
			else
			{
				Seq = NULL;
			}
		}
		else
		{
			Seq = Seq->ParentSequence;
		}
	}
}

UBOOL USeqVar_Named::ValidateVarLinks()
{
	// iterate through all other objects, looking for output links that point to this op
	if ( ParentSequence )
	{
		for ( INT chkIdx = 0; chkIdx < ParentSequence->SequenceObjects.Num(); ++chkIdx )
		{
			// if it is a sequence op,
			USequenceOp *ChkOp = Cast<USequenceOp>(ParentSequence->SequenceObjects(chkIdx));
			if ( ChkOp != NULL )
			{
				// iterate through this op's variable links
				for ( INT linkIdx = 0; linkIdx < ChkOp->VariableLinks.Num(); ++linkIdx )
				{
					// iterate through all the variables linked to this variable link
					for ( INT inputIdx = 0; inputIdx < ChkOp->VariableLinks(linkIdx).LinkedVariables.Num(); ++inputIdx )
					{
						if ( ChkOp->VariableLinks(linkIdx).LinkedVariables(inputIdx) == this && !ChkOp->VariableLinks(linkIdx).SupportsVariableType(ExpectedType, FALSE) )
						{
							return FALSE;
						}
					}
				}
			}
		}
	}
	return TRUE;
}
