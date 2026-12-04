/**
 * Apply the bool and event inputs before forwarding to the
 * normal action calling for attached actors.
 */
void USeqAct_Toggle::Activated()
{
	// for each Bool variable associated with this action
	TArray<UBOOL*> boolVars;
	GetBoolVars(boolVars,TEXT("Bool"));
	for (INT VarIdx = 0; VarIdx < boolVars.Num(); VarIdx++)
	{
		UBOOL *boolValue = boolVars(VarIdx);
		if (boolValue != NULL)
		{
			// determine the new value for the variable
			if (InputLinks(0).bHasImpulse)
			{
				*boolValue = TRUE;
			}
			else
			if (InputLinks(1).bHasImpulse)
			{
				*boolValue = FALSE;
			}
			else
			if (InputLinks(2).bHasImpulse)
			{
				*boolValue = !(*boolValue);
			}
		}
	}
	// get a list of Events
	for (INT Idx = 0; Idx < EventLinks(0).LinkedEvents.Num(); Idx++)
	{
		USequenceEvent *Event = EventLinks(0).LinkedEvents(Idx);
#if !UE3_RETAIL_NATIVE_LOOKUP
		KISMET_LOG(TEXT("---> Event %s at %d"),Event!=NULL?*Event->GetName():TEXT("NULL"),Idx);
#endif
		if (Event != NULL)
		{
			if (InputLinks(0).bHasImpulse)
			{
#if !UE3_RETAIL_NATIVE_LOOKUP
				KISMET_LOG(TEXT("----> enabled"));
#endif
				Event->bEnabled = TRUE;
			}
			else
			if (InputLinks(1).bHasImpulse)
			{
#if !UE3_RETAIL_NATIVE_LOOKUP
				KISMET_LOG(TEXT("----> disabled"));
#endif
				Event->bEnabled = FALSE;
			}
			else
			if (InputLinks(2).bHasImpulse)
			{
				Event->bEnabled = !(Event->bEnabled);
#if !UE3_RETAIL_NATIVE_LOOKUP
				KISMET_LOG(TEXT("----> toggled, status? %s"),Event->bEnabled?TEXT("Enabled"):TEXT("Disabled"));
#endif
			}
#if !UE3_RETAIL_NATIVE_LOOKUP
			// relay the toggle to any duplicate events
			for (INT EvtIdx = 0; EvtIdx < Event->DuplicateEvts.Num(); EvtIdx++)
			{
				USequenceEvent *DupEvt = Event->DuplicateEvts(EvtIdx);
				if (DupEvt != NULL)
				{
					DupEvt->bEnabled = Event->bEnabled;
					DupEvt->eventToggled();
				}
			}
#endif
			Event->eventToggled();
		}
	}
	// perform normal action activation
	Super::Activated();
}
