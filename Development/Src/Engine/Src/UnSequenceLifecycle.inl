// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

/* Script hook to GWorld, since the Sequence may need it e.g. to spawn actors */
AWorldInfo* USequenceObject::GetWorldInfo()
{
	return GWorld ? GWorld->GetWorldInfo() : NULL;
}

UBOOL USequenceObject::IsPendingKill() const
{
	// check to see if the parentsequence is pending kill as well as this object
	return (Super::IsPendingKill() || (ParentSequence != NULL && ParentSequence->IsPendingKill()));
}

void USequenceOp::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	UpdateDynamicLinks();
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

/**
 * Adds all the variables Linked to the external variable to the given variable
 * Link, recursing as necessary for multiply Linked external variables.
 */
static void AddExternalVariablesToLink(FSeqVarLink &varLink, USeqVar_External *extVar)
{
	if (extVar != NULL)
	{
		USequence *Seq = extVar->ParentSequence;
		if (Seq != NULL)
		{
			for (INT VarIdx = 0; VarIdx < Seq->VariableLinks.Num(); VarIdx++)
			{
				if (Seq->VariableLinks(VarIdx).LinkVar == extVar->GetFName())
				{
					for (INT Idx = 0; Idx < Seq->VariableLinks(VarIdx).LinkedVariables.Num(); Idx++)
					{
						USequenceVariable *var = Seq->VariableLinks(VarIdx).LinkedVariables(Idx);
						if (var != NULL)
						{
							//debugf(TEXT("... %s"),*var->GetName());
							// check for a Linked external variable
							if (var->IsA(USeqVar_External::StaticClass()))
							{
								// and recursively add
								AddExternalVariablesToLink(varLink,(USeqVar_External*)var);
							}
							else
							{
								// otherwise add this normal instance
								varLink.LinkedVariables.AddUniqueItem(var);
							}
						}
					}
				}
			}
		}
	}
}

/** Find the variable referenced by name by the USeqVar_Named and add a reference to it. */
static void AddNamedVariableToLink(FSeqVarLink& VarLink, USeqVar_Named *NamedVar)
{	
	// Do nothing if no variable or no type set.
	if (NamedVar == NULL || NamedVar->ExpectedType == NULL || NamedVar->FindVarName == NAME_None)
	{
		return;
	}
#if !UE3_RETAIL_NATIVE_LOOKUP
	check(NamedVar->ExpectedType->IsChildOf(USequenceVariable::StaticClass()));
#endif
	// start with the current sequence
	USequence *Seq = NamedVar->ParentSequence;
	while (Seq != NULL)
	{
		// look for named variables in this sequence
		TArray<USequenceVariable*> Vars;
		Seq->FindNamedVariables(NamedVar->FindVarName, FALSE, Vars, FALSE);
		// if one was found
		if (Vars.Num() > 0)
		{
#if UE3_RETAIL_NATIVE_LOOKUP
			VarLink.LinkedVariables.AddUniqueItem(Vars(0));
#else
			if (Vars(0)->IsA(USeqVar_External::StaticClass()))
			{
				// Recursively add
				AddExternalVariablesToLink(VarLink,(USeqVar_External*)(Vars(0)));
			}
			else
			{
				// otherwise add this normal instance
				VarLink.LinkedVariables.AddUniqueItem(Vars(0));
			}
#endif
			return;
		}
		// otherwise move to the next sequence
		Seq = Seq->ParentSequence;
	}
}

void USequenceObject::PostLoad()
{
	if (ParentSequence == NULL)
	{
		ParentSequence = Cast<USequence>(GetOuter());
	}

#if CONSOLE
	// If this is running on console clear out comment string to save memory
	// Cant cook this out as it destroys data for USeqAct_Log which should still be able to log messages to the screen on consoles
	ObjComment.Empty();
#endif

	Super::PostLoad();
}

void USequence::PostLoad()
{
	Super::PostLoad();

	// Remove NULL entries.
	SequenceObjects.RemoveItem( NULL );

#if !UE3_RETAIL_NATIVE_LOOKUP
	if (GetLinkerVersion() < VER_FIXED_KISMET_SEQUENCE_NAMES)
	{
		FString MyName = GetName();
		FString InvalidChars = INVALID_OBJECTNAME_CHARACTERS;
		for (INT i = 0; i < InvalidChars.Len(); i++)
		{
			FString Char = InvalidChars.Mid(i, 1);
			MyName.ReplaceInline(*Char, TEXT("-"));
		}
		if (MyName != GetName())
		{
			debugf(TEXT("Fixing up Kismet sequence name: '%s' to '%s'"), *GetName(), *MyName);
			Rename(*MyName, NULL, REN_ForceNoResetLoaders);
		}
	}
#endif
}

/**
 * Conditionally creates the log file for this sequence.
 */
void USequence::CreateKismetLog()
{
#if !UE3_RETAIL_NATIVE_LOOKUP && !NO_LOGGING && !FINAL_RELEASE
	// Only create log file if we're not a nested USequence Object...
	if( ParentSequence == NULL
	// ... and kismet logging is enabled.
	&& GEngine->bEnableKismetLogging )
	{
		// Create the script log archive if necessary.
		if( LogFile == NULL )
		{
			// Create string with system time to create a unique filename.
			INT Year, Month, DayOfWeek, Day, Hour, Min, Sec, MSec;
			appSystemTime( Year, Month, DayOfWeek, Day, Hour, Min, Sec, MSec );
			FString	CurrentTime = FString::Printf(TEXT("%i.%02i.%02i-%02i.%02i.%02i"), Year, Month, Day, Hour, Min, Sec );
			FString Filename = FString::Printf(TEXT("%sKismetLog-%s.log"), *appGameLogDir(), *CurrentTime);

			LogFile = new FOutputDeviceFile( *Filename );
			KISMET_LOG(TEXT("Opened Kismet log..."));
		}
	}
#endif
}

/**
 * Initialize this kismet sequence.
 *  - Creates the script log (if this sequence has no parent sequence)
 *  - Registers all events with the objects that they're associated with.
 *  - Resolves all "named" and "external" variable links contained by this sequence.
 */
void USequence::InitializeSequence()
{
	CreateKismetLog();

	// register any events, clear null entries, and/or handle special variable types
	NestedSequences.Empty();
	TArray<USequenceVariable*> ExtNamedVars;
	for (INT Idx = 0; Idx < SequenceObjects.Num(); Idx++)
	{
		USequenceObject* SequenceObj = SequenceObjects(Idx);
		if (SequenceObj == NULL)
		{
			SequenceObjects.Remove(Idx--,1);
			continue;
		}

#if !UE3_RETAIL_NATIVE_LOOKUP
		SequenceObj->Initialize();
#endif

		if( SequenceObj->IsA(USequenceEvent::StaticClass()) )
		{
			// If event fails to register
			if( !((USequenceEvent*)(SequenceObj))->RegisterEvent() )
			{
				// Put it in unregistered stack
				UnregisteredEvents.AddItem( (USequenceEvent*)(SequenceObj) );
			}
		}
		else
		{
			// replace any external or named variables with their Linked counterparts
			if (SequenceObj->IsA(USeqVar_External::StaticClass()))
			{
				ExtNamedVars.AddItem((USeqVar_External*)SequenceObj);
			}
			else if (SequenceObj->IsA(USeqVar_Named::StaticClass()))
			{
				ExtNamedVars.AddItem((USeqVar_Named*)SequenceObj);
			}
			// save a reference to any nested sequences
			else if (SequenceObj->IsA(USequence::StaticClass()))
			{
#if UE3_RETAIL_NATIVE_LOOKUP
				NestedSequences.AddItem((USequence*)(SequenceObj));
#else
				NestedSequences.AddUniqueItem((USequence*)(SequenceObj));
#endif
			}
		}
		USequenceOp *Op = Cast<USequenceOp>(SequenceObj);
		if (Op != NULL)
		{
			for (INT ObjIdx = 0; ObjIdx < Op->VariableLinks.Num(); ObjIdx++)
			{
				if (Op->VariableLinks(ObjIdx).LinkedVariables.Num() == 0)
				{
#if !UE3_RETAIL_NATIVE_LOOKUP
					KISMET_LOG(TEXT("Op %s culling variable link %s"),*Op->GetFullName(),*(Op->VariableLinks(ObjIdx).LinkDesc));
#endif
					Op->VariableLinks.Remove(ObjIdx--,1);
				}
				else
				{
					UBOOL bHasLink = FALSE;
					for (INT VarIdx = 0; VarIdx < Op->VariableLinks(ObjIdx).LinkedVariables.Num(); VarIdx++)
					{
						if (Op->VariableLinks(ObjIdx).LinkedVariables(VarIdx) != NULL)
						{
							bHasLink = TRUE;
							break;
						}
					}
					if (!bHasLink)
					{
#if !UE3_RETAIL_NATIVE_LOOKUP
						KISMET_LOG(TEXT("Op %s culling variable link %s"),*Op->GetFullName(),*(Op->VariableLinks(ObjIdx).LinkDesc));
#endif
						Op->VariableLinks.Remove(ObjIdx--,1);
					}
				}
			}
		}
	}
	// hook up external/named variables
	if (ExtNamedVars.Num() > 0)
	{
		for (INT ObjIdx = 0; ObjIdx < SequenceObjects.Num(); ObjIdx++)
		{
			// if it's an op with variable links
			USequenceOp *Op = Cast<USequenceOp>(SequenceObjects(ObjIdx));
			if (Op != NULL &&
				Op->VariableLinks.Num() > 0)
			{
				// for each variable,
				for (INT VarIdx = 0; VarIdx < ExtNamedVars.Num(); VarIdx++)
				{
					// look for a link to the variable
					USequenceVariable *Var = ExtNamedVars(VarIdx);
					INT VarLinkIdx;
					for (INT LinkIdx = 0; LinkIdx < Op->VariableLinks.Num(); LinkIdx++)
					{
						FSeqVarLink &Link = Op->VariableLinks(LinkIdx);
						if (Link.LinkedVariables.FindItem(Var,VarLinkIdx))
						{
							// remove the placeholder var
							Link.LinkedVariables.Remove(VarLinkIdx,1);
#if WITH_EDITORONLY_DATA && !UE3_RETAIL_NATIVE_LOOKUP
							INT VarCount = Link.LinkedVariables.Num();
#endif
							// and hookup with the proper concrete var
							if (Var->IsA(USeqVar_External::StaticClass()))
							{
								AddExternalVariablesToLink(Link,(USeqVar_External*)Var);
							}
							else
							{
								AddNamedVariableToLink(Link,(USeqVar_Named*)Var);
							}
#if WITH_EDITORONLY_DATA && !UE3_RETAIL_NATIVE_LOOKUP
							// Update Kismet object reference so we can display the realtime value
							if (VarCount < Link.LinkedVariables.Num())
							{
								USequenceObject* KismetObject = Var->FindKismetObject();
								if( KismetObject )
								{
									KismetObject->PIESequenceObject = Link.LinkedVariables(Link.LinkedVariables.Num() - 1);
								}
							}
#endif // WITH_EDITORONLY_DATA
						}
					}
				}
			}
		}
	}
}

/**
 * Overridden to release log file if opened.
 */
void USequence::FinishDestroy()
{
	FOutputDeviceFile* LogFile = (FOutputDeviceFile*) this->LogFile;

	if( LogFile != NULL )
	{
		LogFile->TearDown();
		delete LogFile;
		LogFile = NULL;
	}
	Super::FinishDestroy();
}
