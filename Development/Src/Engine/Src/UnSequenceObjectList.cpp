#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"

INT USequenceOp::CurrentSearchTag = 0;

/**
 * Gets all SequenceObjects that are linked to this SequenceObject.
 *
 * @param	out_Objects		will be filled with all ops that are linked to this op via
 *							the VariableLinks, OutputLinks, or InputLinks arrays. This array is NOT cleared first.
 * @param	ObjectType		if specified, only objects of this class (or derived) will
 *							be added to the output array.
 * @param	bRecurse		if TRUE, recurse into linked ops and add their linked ops to
 *							the output array, recursively.
 */
void USequenceOp::GetLinkedObjects(TArray<USequenceObject*>& out_Objects, UClass* ObjectType, UBOOL bRecurse)
{
	CurrentSearchTag++;
	GetLinkedObjectsInternal(out_Objects, ObjectType, bRecurse);
}
void USequenceOp::GetLinkedObjectsInternal(TArray<USequenceObject*>& out_Objects, UClass* ObjectType, UBOOL bRecurse)
{
	// add all ops referenced via the OutputLinks array
	for ( INT LinkIndex = 0; LinkIndex < OutputLinks.Num(); LinkIndex++ )
	{
		FSeqOpOutputLink& OutputLink = OutputLinks(LinkIndex);
		for ( INT OpIndex = 0; OpIndex < OutputLink.Links.Num(); OpIndex++ )
		{
			FSeqOpOutputInputLink& ConnectedLink = OutputLink.Links(OpIndex);
			if (ConnectedLink.LinkedOp != NULL && ConnectedLink.LinkedOp->SearchTag != CurrentSearchTag)
			{
				ConnectedLink.LinkedOp->SearchTag = CurrentSearchTag;
				if ( ObjectType == NULL || ConnectedLink.LinkedOp->IsA(ObjectType) )
				{
					out_Objects.AddItem(ConnectedLink.LinkedOp);
				}

				if ( bRecurse )
				{
					ConnectedLink.LinkedOp->GetLinkedObjectsInternal(out_Objects, ObjectType, bRecurse);
				}
			}
		}
	}

	// add all ops referenced via the VariableLinks array
	for ( INT LinkIndex = 0; LinkIndex < VariableLinks.Num(); LinkIndex++ )
	{
		FSeqVarLink& VarLink = VariableLinks(LinkIndex);
		for ( INT OpIndex = 0; OpIndex < VarLink.LinkedVariables.Num(); OpIndex++ )
		{
			USequenceVariable* ConnectedVar = VarLink.LinkedVariables(OpIndex);
			if (ConnectedVar != NULL)
			{
				if ((ObjectType == NULL || ConnectedVar->IsA(ObjectType)))
				{
					out_Objects.AddUniqueItem(ConnectedVar);
				}
			}
		}
	}

	// add all ops referenced via the EventLinks array
	for ( INT LinkIndex = 0; LinkIndex < EventLinks.Num(); LinkIndex++ )
	{
		FSeqEventLink& EventLink = EventLinks(LinkIndex);
		for ( INT OpIndex = 0; OpIndex < EventLink.LinkedEvents.Num(); OpIndex++ )
		{
			USequenceEvent* LinkedEvent = EventLink.LinkedEvents(OpIndex);
			if (LinkedEvent != NULL && LinkedEvent->SearchTag != CurrentSearchTag)
			{
				LinkedEvent->SearchTag = CurrentSearchTag;
				if ( ObjectType == NULL || LinkedEvent->IsA(ObjectType) )
				{
					out_Objects.AddItem(LinkedEvent);
				}

				if ( bRecurse )
				{
					LinkedEvent->GetLinkedObjectsInternal(out_Objects, ObjectType, bRecurse);
				}
			}
		}
	}
}

UBOOL USequence::AddSequenceObject( USequenceObject* NewObj, UBOOL bRecurse/*=FALSE*/ )
{
	UBOOL bResult = FALSE;
	if ( NewObj != NULL )
	{
#if UE3_RETAIL_TD
		NewObj->Modify(FALSE);
#else
		NewObj->Modify();
#endif

		if ( !SequenceObjects.ContainsItem(NewObj) )
		{
			// only mark the package dirty when outside of an undo transaction if the object is not marked transient
			UBOOL bObjectWillBeSaved = !NewObj->HasAnyFlags(RF_Transient);
			Modify( bObjectWillBeSaved );
			SequenceObjects.AddItem(NewObj);

			if ( bRecurse )
			{
				USequenceOp* NewOp = Cast<USequenceOp>(NewObj);
				if ( NewOp != NULL )
				{
					TArray<USequenceObject*> OpsToAdd;
					NewOp->GetLinkedObjects(OpsToAdd,NULL,TRUE);
					for ( INT OpIndex = 0; OpIndex < OpsToAdd.Num(); OpIndex++ )
					{
						USequenceObject* InnerOp = OpsToAdd(OpIndex);

						// don't recurse because we passed TRUE to GetLinkedObject for its bRecurse variable
						AddSequenceObject(InnerOp, FALSE);
					}
				}
			}
		}

		NewObj->ParentSequence = this;
		bResult = TRUE;
	}

	return bResult;
}

#if UE3_RETAIL_TD
void USequence::RemoveObject(USequenceObject* ObjectToRemove)
{
	const INT ObjectIndex = SequenceObjects.FindItemIndex(ObjectToRemove);
	if (ObjectIndex == INDEX_NONE || !ObjectToRemove->IsDeletable())
	{
		return;
	}

	Modify(TRUE);
	SequenceObjects.Remove(ObjectIndex);
	ObjectToRemove->Modify(TRUE);
	if (ObjectToRemove->ParentSequence == this)
	{
		ObjectToRemove->ParentSequence = NULL;
	}

	if (USequenceOp* RemovedOp = Cast<USequenceOp>(ObjectToRemove))
	{
		for (INT OpIndex = 0; OpIndex < SequenceObjects.Num(); ++OpIndex)
		{
			USequenceOp* Op = Cast<USequenceOp>(SequenceObjects(OpIndex));
			if (!Op || Op == RemovedOp)
			{
				continue;
			}
			for (INT OutputIndex = 0; OutputIndex < Op->OutputLinks.Num(); ++OutputIndex)
			{
				TArray<FSeqOpOutputInputLink>& Links = Op->OutputLinks(OutputIndex).Links;
				for (INT LinkIndex = 0; LinkIndex < Links.Num(); ++LinkIndex)
				{
					if (Links(LinkIndex).LinkedOp == RemovedOp)
					{
						Op->Modify(TRUE);
						Links.Remove(LinkIndex--);
					}
				}
			}
		}
		RemovedOp->InputLinks.Empty();
		RemovedOp->OutputLinks.Empty();
		RemovedOp->VariableLinks.Empty();
		ActiveSequenceOps.RemoveItem(RemovedOp);
	}
	else if (USequenceVariable* RemovedVariable = Cast<USequenceVariable>(ObjectToRemove))
	{
		for (INT OpIndex = 0; OpIndex < SequenceObjects.Num(); ++OpIndex)
		{
			if (USequenceOp* Op = Cast<USequenceOp>(SequenceObjects(OpIndex)))
			{
				for (INT VariableIndex = 0; VariableIndex < Op->VariableLinks.Num(); ++VariableIndex)
				{
					TArray<USequenceVariable*>& Links = Op->VariableLinks(VariableIndex).LinkedVariables;
					for (INT LinkIndex = 0; LinkIndex < Links.Num(); ++LinkIndex)
					{
						if (Links(LinkIndex) == RemovedVariable)
						{
							Op->Modify(TRUE);
							Links.Remove(LinkIndex--);
						}
					}
				}
			}
		}
	}
	else if (USequenceEvent* RemovedEvent = Cast<USequenceEvent>(ObjectToRemove))
	{
		for (INT OpIndex = 0; OpIndex < SequenceObjects.Num(); ++OpIndex)
		{
			if (USequenceOp* Op = Cast<USequenceOp>(SequenceObjects(OpIndex)))
			{
				for (INT EventIndex = 0; EventIndex < Op->EventLinks.Num(); ++EventIndex)
				{
					TArray<USequenceEvent*>& Links = Op->EventLinks(EventIndex).LinkedEvents;
					for (INT LinkIndex = 0; LinkIndex < Links.Num(); ++LinkIndex)
					{
						if (Links(LinkIndex) == RemovedEvent)
						{
							Op->Modify(TRUE);
							Links.Remove(LinkIndex--);
						}
					}
				}
			}
		}
		UnregisteredEvents.RemoveItem(RemovedEvent);
	}
	else if (USequence* RemovedSequence = Cast<USequence>(ObjectToRemove))
	{
		NestedSequences.RemoveItem(RemovedSequence);
	}

	ObjectToRemove->MarkPendingKill();
}
#endif

void USequence::RemoveObjects(const TArray<USequenceObject*>& InObjects)
{
	for(INT ObjIdx=0; ObjIdx<InObjects.Num(); ObjIdx++)
	{
		RemoveObject(InObjects(ObjIdx));
	}
}

void USequence::OnExport()
{
#if !UE3_RETAIL_TD
	Super::OnExport();
#endif
	for (INT ObjectIndex = 0; ObjectIndex < SequenceObjects.Num(); ++ObjectIndex)
	{
		USequenceObject* Object = SequenceObjects(ObjectIndex);
#if !UE3_RETAIL_TD
		if (Object == NULL)
		{
			continue;
		}
#endif
		Object->OnExport();
	}

#if !UE3_RETAIL_TD
	if (GetTypedOuter<USequence>() != NULL)
	{
		return;
	}
#endif
	for (INT OutputIndex = 0; OutputIndex < OutputLinks.Num(); ++OutputIndex)
	{
		FSeqOpOutputLink& Output = OutputLinks(OutputIndex);
		Output.Links.Empty();
	}
	for (INT VariableIndex = 0; VariableIndex < VariableLinks.Num(); ++VariableIndex)
	{
		FSeqVarLink& Variable = VariableLinks(VariableIndex);
		Variable.LinkedVariables.Empty();
	}
	for (INT EventIndex = 0; EventIndex < EventLinks.Num(); ++EventIndex)
	{
		FSeqEventLink& Event = EventLinks(EventIndex);
		Event.LinkedEvents.Empty();
	}
}

void USequence::CleanUp()
{
	Super::CleanUp();
	for (INT ObjectIndex = 0; ObjectIndex < SequenceObjects.Num(); ++ObjectIndex)
	{
		USequenceObject* Object = SequenceObjects(ObjectIndex);
		if (Object != NULL)
		{
			Object->CleanUp();
		}
	}
}

UBOOL USequence::FindSequenceOpReferencers(USequenceObject* SearchObject, TArray<USequenceObject*>* OutReferencers)
{
	if (!SearchObject)
	{
		return FALSE;
	}

	const USequenceOp* TargetOp = Cast<USequenceOp>(SearchObject);
	USequenceVariable* TargetVariable = TargetOp ? NULL : Cast<USequenceVariable>(SearchObject);
	USequenceEvent* TargetEvent = TargetOp || TargetVariable ? NULL : Cast<USequenceEvent>(SearchObject);

	UBOOL bFound = FALSE;
	for (INT ObjectIndex = 0; ObjectIndex < SequenceObjects.Num(); ++ObjectIndex)
	{
		USequenceObject* Object = SequenceObjects(ObjectIndex);
		const USequenceOp* Op = Object != SearchObject ? Cast<USequenceOp>(Object) : NULL;
		if (!Op)
		{
			continue;
		}

		UBOOL bReferencesTarget = FALSE;
		if (TargetOp)
		{
			for (INT OutputIndex = 0; OutputIndex < Op->OutputLinks.Num(); ++OutputIndex)
			{
				const FSeqOpOutputLink& Output = Op->OutputLinks(OutputIndex);
				for (INT InputIndex = 0; InputIndex < Output.Links.Num(); ++InputIndex)
				{
					const FSeqOpOutputInputLink& Input = Output.Links(InputIndex);
					if (Input.LinkedOp == TargetOp)
					{
						bReferencesTarget = TRUE;
						break;
					}
				}
				if (bReferencesTarget)
				{
					break;
				}
			}
		}
		else if (TargetVariable)
		{
			for (INT VariableIndex = 0; VariableIndex < Op->VariableLinks.Num(); ++VariableIndex)
			{
				const FSeqVarLink& Variable = Op->VariableLinks(VariableIndex);
				if (Variable.LinkedVariables.ContainsItem(TargetVariable))
				{
					bReferencesTarget = TRUE;
					break;
				}
			}
		}
		else if (TargetEvent)
		{
			for (INT EventIndex = 0; EventIndex < Op->EventLinks.Num(); ++EventIndex)
			{
				const FSeqEventLink& Event = Op->EventLinks(EventIndex);
				if (Event.LinkedEvents.ContainsItem(TargetEvent))
				{
					bReferencesTarget = TRUE;
					break;
				}
			}
		}

		if (bReferencesTarget)
		{
			if (!OutReferencers)
			{
				return TRUE;
			}
			OutReferencers->AddUniqueItem(Object);
			bFound = TRUE;
		}
	}
	return bFound;
}

UBOOL USequence::ReferencesObject(const UObject* InObject, USequenceObject** OutReferencer) const
{
	if (!InObject)
	{
		return FALSE;
	}

	USequenceObject* Referencer = NULL;
	for (INT ObjectIndex = 0; ObjectIndex < SequenceObjects.Num(); ++ObjectIndex)
	{
		USequenceObject* Object = SequenceObjects(ObjectIndex);
		if (USequenceOp* Op = Cast<USequenceOp>(Object))
		{
			if (USequenceEvent* Event = Cast<USequenceEvent>(Op))
			{
				if (Event->Originator == InObject)
				{
					Referencer = Event;
				}
			}
			else if (USequence* SubSequence = Cast<USequence>(Op))
			{
				SubSequence->ReferencesObject(InObject, &Referencer);
			}
		}
		else if (USequenceVariable* Variable = Cast<USequenceVariable>(Object))
		{
			INT Index = 0;
			while (UObject** Value = Variable->GetObjectRef(Index++))
			{
				if (*Value == InObject)
				{
					Referencer = Variable;
					break;
				}
			}
		}

		if (Referencer)
		{
			break;
		}
	}

	if (OutReferencer)
	{
		*OutReferencer = Referencer;
	}
	return Referencer != NULL;
}
