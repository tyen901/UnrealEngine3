void USequenceObject::CleanUp()
{
#if WITH_EDITORONLY_DATA && !UE3_RETAIL_NATIVE_LOOKUP
	// Remove the reference to the editor version of this object (used for Kismet debugging in PIE)
	if ( GIsEditor )
	{
		USequenceObject* KismetObject = FindKismetObject();
		if(KismetObject)
		{
			KismetObject->PIESequenceObject = NULL;
		}
	}
#endif // WITH_EDITORONLY_DATA
}

/**
 * Builds a list of objects which have this object in their archetype chain.
 *
 * All archetype propagation for sequence objects would be handled by prefab code, so this version just skips the iteration.
 *
 * @param	Instances	receives the list of objects which have this one in their archetype chain
 */
void USequenceObject::GetArchetypeInstances( TArray<UObject*>& Instances )
{
	//@todo - we might want to wrap this with a check for UsesManagedArchetypePropagation and return default behavior otherwise
	if ( HasAnyFlags(RF_ClassDefaultObject) )
	{
		Super::GetArchetypeInstances(Instances);
	}
}

/**
 * Serializes all objects which have this object as their archetype into GMemoryArchive, then recursively calls this function
 * on each of those objects until the full list has been processed.
 * Called when a property value is about to be modified in an archetype object.
 *
 * Since archetype propagation for sequence objects is handled by the prefab code, this version simply routes the call
 * to the owning prefab so that it can handle the propagation at the appropriate time.
 *
 * @param	AffectedObjects		ignored
 */
void USequenceObject::SaveInstancesIntoPropagationArchive( TArray<UObject*>& AffectedObjects )
{
	UObject* OwnerPrefab = NULL;
	if ( IsAPrefabArchetype(&OwnerPrefab) )
	{
		checkSlow(OwnerPrefab);
		OwnerPrefab->SaveInstancesIntoPropagationArchive(AffectedObjects);
	}

	// otherwise, we just swallow this call - SequenceObjects should never execute the UObject version
}

/**
 * De-serializes all objects which have this object as their archetype from the GMemoryArchive, then recursively calls this function
 * on each of those objects until the full list has been processed.
 *
 * Since archetype propagation for sequence objects is handled by the prefab code, this version simply routes the call
 * to the owning prefab so that it can handle the propagation at the appropriate time.
 *
 * @param	AffectedObjects		the array of objects which have this object in their ObjectArchetype chain and will be affected by the change.
 *								Objects which have this object as their direct ObjectArchetype are removed from the list once they're processed.
 */
void USequenceObject::LoadInstancesFromPropagationArchive( TArray<UObject*>& AffectedObjects )
{
	UObject* OwnerPrefab = NULL;
	if ( IsAPrefabArchetype(&OwnerPrefab) )
	{
		checkSlow(OwnerPrefab);
		OwnerPrefab->LoadInstancesFromPropagationArchive(AffectedObjects);
	}

	// otherwise, we just swallow this call - SequenceObjects should never execute the UObject version
}

/**
 * Finds all incoming links to this object and connects them to NewSeqObj
 * Used in ConvertObject()
 */
void USequenceOp::ConvertObjectInternal(USequenceObject* NewSeqObj, INT LinkIdx)
{
	USequenceOp* NewSeqOp = Cast<USequenceOp>(NewSeqObj);
	// iterate through all other objects, looking for output links that point to this op
	if ( ParentSequence && NewSeqOp )
	{
		for ( INT chkIdx = 0; chkIdx < ParentSequence->SequenceObjects.Num(); ++chkIdx )
		{
			// if it is a sequence op,
			USequenceOp *ChkOp = Cast<USequenceOp>(ParentSequence->SequenceObjects(chkIdx));
			if ( ChkOp != NULL && ChkOp != this )
			{
				// iterate through this op's output links
				for ( INT linkIdx = 0; linkIdx < ChkOp->OutputLinks.Num(); ++linkIdx )
				{
					// iterate through all the inputs linked to this output
					for ( INT inputIdx = 0; inputIdx < ChkOp->OutputLinks(linkIdx).Links.Num(); ++inputIdx )
					{
						if ( ChkOp->OutputLinks(linkIdx).Links(inputIdx).LinkedOp == this )
						{
							ChkOp->Modify(TRUE);

							// relink the entry
							ChkOp->OutputLinks(linkIdx).Links(inputIdx).LinkedOp = NewSeqOp;
							if ( LinkIdx >= 0 )
							{
								ChkOp->OutputLinks(linkIdx).Links(inputIdx).InputLinkIdx = LinkIdx;
							}
						}
					}
				}
			}
		}
	}
}

/**
 * Handles updating this sequence op when the ObjClassVersion doesn't match the ObjInstanceVersion, indicating that the op's
 * default values have been changed.
 */
void USequenceOp::UpdateObject()
{
	Modify();
	// grab the default op, that we'll be updating to
	USequenceOp *DefOp = GetArchetype<USequenceOp>();

	// create a duplicate of this object, for reference when updating
	USequenceOp *DupOp = ConstructObject<USequenceOp>(GetClass(),INVALID_OBJECT,NAME_None,0,this);

	// update all our links
	InputLinks = DefOp->InputLinks;
	OutputLinks = DefOp->OutputLinks;
	VariableLinks = DefOp->VariableLinks;
	EventLinks = DefOp->EventLinks;

	// get a list of ops linked to this one
	TArray<FSeqOpOutputLink*> Links;
	ParentSequence->FindLinksToSeqOp(this,Links,DupOp);

	// build any dynamic links
	UpdateDynamicLinks();
	// now try to re-link everything
	// input links first
	{
		// update the links to point at the new idx, or remove if no match is available
		while (Links.Num() > 0)
		{
			FSeqOpOutputLink *Link = Links.Pop();
			for (INT Idx = 0; Idx < Link->Links.Num(); Idx++)
			{
				FSeqOpOutputInputLink &InputLink = Link->Links(Idx);
				if (InputLink.LinkedOp == this)
				{
					// try to fix up the input link idx
					UBOOL bFoundMatch = FALSE;
					if (InputLink.InputLinkIdx >= 0 && InputLink.InputLinkIdx < DupOp->InputLinks.Num())
					{
						// search for the matching input on the new op
						for (INT InputIdx = 0; InputIdx < InputLinks.Num(); InputIdx++)
						{
							if (InputLinks(InputIdx).LinkDesc == DupOp->InputLinks(InputLink.InputLinkIdx).LinkDesc)
							{
								// adjust the idx to match the one in the new op
								InputLink.InputLinkIdx = InputIdx;
								if( InputLink.InputLinkIdx < DupOp->InputLinks.Num() )
								{
									InputLinks(InputIdx).ActivateDelay =	DupOp->InputLinks(InputLink.InputLinkIdx).ActivateDelay;
									InputLinks(InputIdx).bDisabled =		DupOp->InputLinks(InputLink.InputLinkIdx).bDisabled;
									InputLinks(InputIdx).bDisabledPIE =		DupOp->InputLinks(InputLink.InputLinkIdx).bDisabledPIE;
								}
								bFoundMatch = TRUE;
								break;
							}
						}
					}
					// if no match was found,
					if (!bFoundMatch)
					{
						// remove the link
						Link->Links.Remove(Idx--,1);
					}
				}
			}
		}
	}
	// output links
	{
		for (INT OutputIdx = 0; OutputIdx < DupOp->OutputLinks.Num(); OutputIdx++)
		{
			FSeqOpOutputLink &Link = DupOp->OutputLinks(OutputIdx);
			if (Link.Links.Num() > 0)
			{
				// look for a matching link in the new op
				for (INT Idx = 0; Idx < OutputLinks.Num(); Idx++)
				{
					if (OutputLinks(Idx).LinkDesc == Link.LinkDesc)
					{
						// copy over the links
						OutputLinks(Idx).Links = Link.Links;
						OutputLinks(Idx).bHidden = FALSE;
						OutputLinks(Idx).ActivateDelay = Link.ActivateDelay;
						OutputLinks(Idx).bDisabled = Link.bDisabled;
						OutputLinks(Idx).bDisabledPIE = Link.bDisabledPIE;
						break;
					}
				}
			}
		}
	}
	// variable links
	{
		for (INT VarIdx = 0; VarIdx < DupOp->VariableLinks.Num(); VarIdx++)
		{
			FSeqVarLink &Link = DupOp->VariableLinks(VarIdx);
			if (Link.LinkedVariables.Num() > 0)
			{
				UBOOL bFoundLink = FALSE;
				// look for a matching link
				for (INT Idx = 0; Idx < VariableLinks.Num(); Idx++)
				{
					if( VariableLinks(Idx).LinkDesc == Link.LinkDesc ||
						(Link.PropertyName != NAME_None && VariableLinks(Idx).PropertyName == Link.PropertyName) )
					{
						VariableLinks(Idx).LinkedVariables = Link.LinkedVariables;
						VariableLinks(Idx).bHidden = FALSE;
						bFoundLink = TRUE;
						break;
					}
				}
				// if no link was found
				if (!bFoundLink)
				{
					// check for a property to expose
					UProperty *Property = FindField<UProperty>(GetClass(),*Link.PropertyName.ToString());
					if (Property == NULL ||
						!(Property->PropertyFlags & CPF_Edit))
					{
						// try looking for one based on the link desc
						Property = FindField<UProperty>(GetClass(),*Link.LinkDesc);
					}
					if (Property != NULL &&
						Property->PropertyFlags & CPF_Edit)
					{
						// look for the first variable type to support this property type
						TArray<UClass*> VariableClasses;
						//@fixme - this is retarded!!!!  need a better way to figure out the possible classes
						for (TObjectIterator<UClass> It; It; ++It)
						{
							if (It->IsChildOf(USequenceVariable::StaticClass()))
							{
								VariableClasses.AddItem(*It);
							}
						}
						// find the first variable type that supports this link
						for (INT LinkIdx = 0; LinkIdx < VariableClasses.Num(); LinkIdx++)
						{
							USequenceVariable *DefaultVar = VariableClasses(LinkIdx)->GetDefaultObject<USequenceVariable>();
							if (DefaultVar != NULL && DefaultVar->SupportsProperty(Property))
							{
								INT Idx = VariableLinks.AddZeroed();
								FSeqVarLink &VarLink = VariableLinks(Idx);
								VarLink.LinkDesc = *Property->GetName();
								VarLink.PropertyName = Property->GetFName();
								VarLink.ExpectedType = VariableClasses(LinkIdx);
								VarLink.MinVars = 0;
								VarLink.MaxVars = 255;
								VarLink.LinkedVariables = Link.LinkedVariables;
								break;
							}
						}
					}
				}
			}
		}
	}
	// event links
	{
		for (INT EvtIdx = 0; EvtIdx < DupOp->EventLinks.Num(); EvtIdx++)
		{
			FSeqEventLink &Link = DupOp->EventLinks(EvtIdx);
			if (Link.LinkedEvents.Num() > 0)
			{
				for (INT Idx = 0; Idx < EventLinks.Num(); Idx++)
				{
					if (EventLinks(Idx).LinkDesc == Link.LinkDesc)
					{
						EventLinks(Idx).LinkedEvents = Link.LinkedEvents;
						break;
					}
				}
			}
		}
	}

	if ( GIsGame )
	{
		//@Fixme - remove this
		DupOp->MarkPendingKill();
	}

	// give script a crack at making any changes
#if UE3_RETAIL_TD
	eventVersionUpdated(ObjInstanceVersion, ObjClassVersion);
#else
	eventVersionUpdated(ObjInstanceVersion, eventGetObjClassVersion());
#endif

	// normal update, sets the instance version
	Super::UpdateObject();
}

/* epic ===============================================
* ::FindConnectorIndex
*
* Utility for finding if a connector of the given type and with the given name exists.
* Returns its index if so, or INDEX_NONE otherwise.
*
* =====================================================
*/
INT USequenceOp::FindConnectorIndex(const FString& ConnName, INT ConnType)
{
	if(ConnType == LOC_INPUT)
	{
		for(INT i=0; i<InputLinks.Num(); i++)
		{
			if( InputLinks(i).LinkDesc == ConnName)
				return i;
		}
	}
	else if(ConnType == LOC_OUTPUT)
	{
		for(INT i=0; i<OutputLinks.Num(); i++)
		{
			if( OutputLinks(i).LinkDesc == ConnName)
				return i;
		}
	}
	else if(ConnType == LOC_VARIABLE)
	{
		for(INT i=0; i<VariableLinks.Num(); i++)
		{
			if( VariableLinks(i).LinkDesc == ConnName)
				return i;
		}
	}
	else if (ConnType == LOC_EVENT)
	{
		for (INT Idx = 0; Idx < EventLinks.Num(); Idx++)
		{
			if (EventLinks(Idx).LinkDesc == ConnName)
			{
				return Idx;
			}
		}
	}

	return INDEX_NONE;
}

/**
 * Returns a list of output links from this sequence's ops which reference the specified op.
 *
 * @param	SeqOp	the sequence object to search for output links to
 * @param	Links	[out] receives the list of output links which reference the specified op.
 * @param   DupOp   copy of the sequence object to search for self-links when doing an object update
 */
void USequence::FindLinksToSeqOp(USequenceOp* SeqOp, TArray<FSeqOpOutputLink*> &Links, USequenceOp* DupOp)
{
	if (SeqOp != NULL)
	{
		// search each object,
		for (INT ObjIdx = 0; ObjIdx < SequenceObjects.Num(); ObjIdx++)
		{
			// for any ops with output links,
			USequenceOp *Op = Cast<USequenceOp>(SequenceObjects(ObjIdx));

			// if provided, use DupOp for self-linking objects
			if (Op == SeqOp &&
				DupOp != NULL)
			{
				Op = DupOp;
			}

			if (Op != NULL &&
				Op->OutputLinks.Num() > 0)
			{
				// search each output link,
				for (INT LinkIdx = 0; LinkIdx < Op->OutputLinks.Num(); LinkIdx++)
				{
					// for a link to the op,
					FSeqOpOutputLink &Link = Op->OutputLinks(LinkIdx);
					if (Link.HasLinkTo(SeqOp))
					{
						// add to the results
						Links.AddItem(&Link);
					}
				}
			}
		}
	}
}
