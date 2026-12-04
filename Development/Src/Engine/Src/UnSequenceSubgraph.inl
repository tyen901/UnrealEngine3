/**
 * Iterates through all Sequence Objects look for finish actions, creating output Links as needed.
 * Also handles inputs via SeqEvent_SequenceActivated, and variables via SeqVar_External.
 */
void USequence::UpdateConnectors()
{
	// look for changes in existing outputs, or new additions
	TArray<FName> outNames;
	TArray<FName> inNames;
	TArray<FName> varNames;

	for ( INT Idx = 0; Idx < SequenceObjects.Num(); Idx++ )
	{
		USequenceObject* SeqObj = SequenceObjects(Idx);
		if (SeqObj->IsA(USeqAct_FinishSequence::StaticClass()))
		{
			USeqAct_FinishSequence* act = (USeqAct_FinishSequence*)SeqObj;

			// look for an existing output Link
			UBOOL bFoundOutput = FALSE;
			for (INT LinkIdx = 0; LinkIdx < OutputLinks.Num(); LinkIdx++)
			{
				FSeqOpOutputLink& OutputLink = OutputLinks(LinkIdx);
				USequenceOp* Action = OutputLink.LinkedOp;
				if ( Action == act
				||	(!Action && OutputLink.LinkDesc == act->OutputLabel) )
				{
					// Update the text label
					OutputLink.LinkDesc = act->OutputLabel;
					// If action is blank - fill it in
					if( Action == NULL )
					{
						OutputLink.LinkedOp = act;
					}
					// Add to the list of known outputs
					outNames.AddItem(act->GetFName());

					// Mark as found
					bFoundOutput = TRUE;
					break;
				}
			}

			// if we didn't find an output
			if ( !bFoundOutput )
			{
				// create a new connector
				INT NewIdx = OutputLinks.AddZeroed();
				OutputLinks(NewIdx).LinkDesc = act->OutputLabel;
				OutputLinks(NewIdx).LinkedOp = act;
				outNames.AddItem(act->GetFName());
			}
		}
		else if (SequenceObjects(Idx)->IsA(USeqEvent_SequenceActivated::StaticClass()))
		{
			USeqEvent_SequenceActivated *evt = (USeqEvent_SequenceActivated*)(SequenceObjects(Idx));

			// look for an existing input Link
			UBOOL bFoundInput = FALSE;
			for (INT LinkIdx = 0; LinkIdx < InputLinks.Num(); LinkIdx++)
			{
				USequenceOp* Action = InputLinks(LinkIdx).LinkedOp;
				if(   Action == evt ||
					(!Action && InputLinks(LinkIdx).LinkDesc == evt->InputLabel) )
				{
					// Update the text label
					InputLinks(LinkIdx).LinkDesc	= evt->InputLabel;
					// If action is blank - fill it in
					if( !Action )
					{
						InputLinks(LinkIdx).LinkedOp	= evt;
					}
					// Add to the list of known inputs
					inNames.AddItem(evt->GetFName());

					// Mark as found
					bFoundInput = TRUE;
					break;
				}
			}
			// if we didn't find an input,
			if (!bFoundInput)
			{
				// create a new connector
				INT NewIdx = InputLinks.AddZeroed();
				InputLinks(NewIdx).LinkDesc = evt->InputLabel;
				InputLinks(NewIdx).LinkedOp = evt;
				inNames.AddItem(evt->GetFName());
			}
		}
		else if (SequenceObjects(Idx)->IsA(USeqVar_External::StaticClass()))
		{
			USeqVar_External* var = (USeqVar_External*)(SequenceObjects(Idx));

			// look for an existing var Link
			UBOOL bFoundVar = FALSE;
			for (INT VarIdx = 0; VarIdx < VariableLinks.Num(); VarIdx++)
			{
				FSeqVarLink& VarLink = VariableLinks(VarIdx);
				if ( VarLink.LinkVar == var->GetFName() )
				{
					bFoundVar = 1;
					// update the text label
					VarLink.LinkDesc = var->VariableLabel;
					VarLink.ExpectedType = var->ExpectedType;

					// and add to the list of known vars
					varNames.AddItem(var->GetFName());
					break;
				}
			}
			if (!bFoundVar)
			{
				// add a new entry
				INT NewIdx = VariableLinks.AddZeroed();

				FSeqVarLink& VarLink = VariableLinks(NewIdx);
				VarLink.LinkDesc = var->VariableLabel;
				VarLink.LinkVar = var->GetFName();
				VarLink.ExpectedType = var->ExpectedType;
				VarLink.MinVars = 0;
				VarLink.MaxVars = 255;
				varNames.AddItem(var->GetFName());
			}
		}
	}
	// clean up any outputs that may of been deleted
	for (INT Idx = 0; Idx < OutputLinks.Num(); Idx++)
	{
		USequenceOp* Action = OutputLinks(Idx).LinkedOp;
		if( !Action ||
			!outNames.ContainsItem( Action->GetFName() ) )
		{
			OutputLinks.Remove(Idx--,1);
		}
	}

	// and finally clean up any inputs that may of been deleted
#if UE3_RETAIL_NATIVE_LOOKUP
	USequence* OuterSeq = Cast<USequence>(GetOuter());
#else
	USequence* OuterSeq = GetTypedOuter<USequence>();
#endif
	for (INT InputLinkIndex = 0; InputLinkIndex < InputLinks.Num(); InputLinkIndex++)
	{
		INT itemIdx = 0;
		USequenceOp* Action = InputLinks(InputLinkIndex).LinkedOp;
		if( !Action ||
			!inNames.FindItem(Action->GetFName(), itemIdx) )
		{
			InputLinks.Remove(InputLinkIndex,1);

			if ( OuterSeq )
			{
				for(INT osIdx=0; osIdx<OuterSeq->SequenceObjects.Num(); osIdx++)
				{
					USequenceOp* ChkOp = Cast<USequenceOp>(OuterSeq->SequenceObjects(osIdx));
					if(ChkOp)
					{
						// iterate through this op's output Links
						for (INT OutputLinkIdx = 0; OutputLinkIdx < ChkOp->OutputLinks.Num(); OutputLinkIdx++)
						{
							FSeqOpOutputLink& OutputLink = ChkOp->OutputLinks(OutputLinkIdx);

							// iterate through all the inputs connected to this output
							for (INT InputIdx = 0; InputIdx < OutputLink.Links.Num(); InputIdx++)
							{
								FSeqOpOutputInputLink& OutLink = OutputLink.Links(InputIdx);

								// If Link is to this Sequence..
								if(OutLink.LinkedOp == this)
								{
									// If it is to the input we are removing, remove the Link.
									if(OutLink.InputLinkIdx == InputLinkIndex)
									{
										// remove the entry
										OutputLink.Links.Remove(InputIdx--, 1);
									}
									// If it is to a Link after the one we are removing, adjust accordingly.
									else if (OutLink.InputLinkIdx > InputLinkIndex)
									{
										OutLink.InputLinkIdx--;
									}
								}
							}
						}
					}
				}
			}

			InputLinkIndex--;
		}
	}
	// look for missing variable Links
	for (INT Idx = 0; Idx < VariableLinks.Num(); Idx++)
	{
		INT itemIdx = 0;
		if (!varNames.FindItem(VariableLinks(Idx).LinkVar,itemIdx))
		{
			VariableLinks.Remove(Idx--,1);
		}
	}
}

/**
 * Activates any SeqEvent_SequenceActivated contained within this Sequence that match
 * the LinkedOp of the activated InputLink.
 */
void USequence::Activated()
{
#if !UE3_RETAIL_NATIVE_LOOKUP
	Super::Activated();
#endif
	InitializeLinkedVariableValues();

	TArray<USeqEvent_SequenceActivated*> ActivateEvents;
	UBOOL bActivateEventListInitialized = FALSE;

	// figure out which inputs are active
	for (INT Idx = 0; Idx < InputLinks.Num(); Idx++)
	{
		if (InputLinks(Idx).bHasImpulse)
		{
			if ( !bActivateEventListInitialized )
			{
				bActivateEventListInitialized = TRUE;
				for (INT ObjIdx = 0; ObjIdx < SequenceObjects.Num(); ObjIdx++)
				{
					USeqEvent_SequenceActivated *evt = Cast<USeqEvent_SequenceActivated>(SequenceObjects(ObjIdx));
					if ( evt != NULL )
					{
						ActivateEvents.AddUniqueItem(evt);
					}
				}
			}

			// find the matching Sequence Event to activate
			for (INT ObjIdx = 0; ObjIdx < ActivateEvents.Num(); ObjIdx++)
			{
				USeqEvent_SequenceActivated *evt = ActivateEvents(ObjIdx);
				if ( evt == InputLinks(Idx).LinkedOp )
				{
					evt->CheckActivateSimple();
				}
			}
		}
	}

	// and deactivate this Sequence
	bActive = FALSE;
}
