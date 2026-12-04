void USeqEvent_Mover::OnCreated()
{
	Super::OnCreated();
#if WITH_EDITORONLY_DATA
	// verify that we have the correct number of links
	if (OutputLinks.Num() < 4)
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		debugf(NAME_Warning, TEXT("Unable to auto-create default Mover settings because expected output links are missing"));
#endif
	}
	else
	{
		// create a default matinee action
		// FIXME: this probably should be handled by a prefab/template, once we have such a system
		USequence* ParentSeq = CastChecked<USequence>(GetOuter());
		USeqAct_Interp* InterpAct = ConstructObject<USeqAct_Interp>(USeqAct_Interp::StaticClass(), GetOuter(), NAME_None, RF_Transactional);
		InterpAct->ParentSequence = ParentSeq;
		InterpAct->ObjPosX = ObjPosX + 250;
		InterpAct->ObjPosY = ObjPosY;
		ParentSeq->SequenceObjects.AddItem(InterpAct);
		InterpAct->OnCreated();
		InterpAct->Modify();
		if (InterpAct->InputLinks.Num() < 5)
		{
#if !UE3_RETAIL_NATIVE_LOOKUP
			debugf(NAME_Warning, TEXT("Unable to auto-link to default Interp action because expected input links are missing"));
#endif
		}
		else
		{
			// link our "Pawn Attached" connector to its "Play" connector
			INT OutputLinkIndex = OutputLinks(0).Links.Add();
			OutputLinks(0).Links(OutputLinkIndex).LinkedOp = InterpAct;
			OutputLinks(0).Links(OutputLinkIndex).InputLinkIdx = 0;
			// link our "Open Finished" connector to its "Reverse" connector
			OutputLinkIndex = OutputLinks(2).Links.Add();
			OutputLinks(2).Links(OutputLinkIndex).LinkedOp = InterpAct;
			OutputLinks(2).Links(OutputLinkIndex).InputLinkIdx = 1;
			// link our "Hit Actor" connector to its "Change Dir" connector
			OutputLinkIndex = OutputLinks(3).Links.Add();
			OutputLinks(3).Links(OutputLinkIndex).LinkedOp = InterpAct;
			OutputLinks(3).Links(OutputLinkIndex).InputLinkIdx = 4;

			// if we have an Originator, create default interpolation data for it and link it up
			if (Originator != NULL)
			{
				UInterpData* InterpData = InterpAct->FindInterpDataFromVariable();
				if (InterpData != NULL)
				{
					// create the new group
					UInterpGroup* NewGroup = ConstructObject<UInterpGroup>(UInterpGroup::StaticClass(), InterpData, NAME_None, RF_Transactional);
					NewGroup->GroupName = FName(TEXT("MoverGroup"));
					NewGroup->GroupColor = FColor::MakeRandomColor();
					NewGroup->Modify();
					InterpData->InterpGroups.AddItem(NewGroup);

					// Create the movement track

					UInterpTrackMove* NewMove = ConstructObject<UInterpTrackMove>(UInterpTrackMove::StaticClass(), NewGroup, NAME_None, RF_Transactional);
					NewMove->Modify();
					NewGroup->InterpTracks.AddItem(NewMove);

					// tell the matinee action to update, which will create a new object variable connector for the group we created
					InterpAct->UpdateConnectorsFromData();
					// create a new object variable
					USeqVar_Object* NewObjVar = ConstructObject<USeqVar_Object>(USeqVar_Object::StaticClass(), ParentSeq, NAME_None, RF_Transactional);
					NewObjVar->ObjPosX = InterpAct->ObjPosX + 50 * InterpAct->VariableLinks.Num();
					NewObjVar->ObjPosY = InterpAct->ObjPosY + 200;
					NewObjVar->ObjValue = Originator;
					NewObjVar->Modify();
					ParentSeq->AddSequenceObject(NewObjVar);

					// hook up the new variable connector to the new variable
					INT NewLinkIndex = InterpAct->FindConnectorIndex(FString(TEXT("MoverGroup")), LOC_VARIABLE);
					checkSlow(NewLinkIndex != INDEX_NONE);
					InterpAct->VariableLinks(NewLinkIndex).LinkedVariables.AddItem(NewObjVar);
				}
			}
		}
	}
#endif // WITH_EDITORONLY_DATA
}
