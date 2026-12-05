void USeqAct_SetBool::Activated()
{
	USequenceOp::Activated();

	UBOOL bValue = 1;
	TArray<UBOOL*> boolVars;
	GetBoolVars(boolVars,TEXT("Value"));
	if (boolVars.Num() > 0)
	{
		for (INT Idx = 0; Idx < boolVars.Num(); Idx++)
		{
			bValue = bValue && *(boolVars(Idx));
		}
	}
	else
	{
		bValue = DefaultValue;
	}
	boolVars.Empty();
	GetBoolVars(boolVars,TEXT("Target"));
	for (INT Idx = 0; Idx < boolVars.Num(); Idx++)
	{
		*(boolVars(Idx)) = bValue;
	}
}

void USeqAct_SetObject::Activated()
{
	USequenceOp::Activated();

	if (Value == NULL)
	{
		Value = DefaultValue;
	}
	for( INT Idx = 0; Idx < Targets.Num(); Idx++ )
	{
		Targets(Idx) = Value;
	}
}

void USeqAct_GetDistance::Activated()
{
	USequenceOp::Activated();

	TArray<UObject**> aObjs, bObjs;
	GetObjectVars(aObjs,TEXT("A"));
	GetObjectVars(bObjs,TEXT("B"));
	if (aObjs.Num() > 0 &&
		bObjs.Num() > 0)
	{
		FVector avgALoc(0,0,0);
		INT actorCnt = 0;
		for (INT Idx = 0; Idx < aObjs.Num(); Idx++)
		{
			AActor *testActor = Cast<AActor>(*(aObjs(Idx)));
			if (testActor != NULL)
			{
				if (testActor->IsA(AController::StaticClass()) &&
					((AController*)testActor)->Pawn != NULL)
				{
					testActor = ((AController*)testActor)->Pawn;
				}
				avgALoc += testActor->Location;
				actorCnt++;
			}
		}
		if (actorCnt > 0)
		{
			avgALoc /= actorCnt;
		}
		FVector avgBLoc(0,0,0);
		actorCnt = 0;
		for (INT Idx = 0; Idx < bObjs.Num(); Idx++)
		{
			AActor *testActor = Cast<AActor>(*(bObjs(Idx)));
			if (testActor != NULL)
			{
				if (testActor->IsA(AController::StaticClass()) &&
					((AController*)testActor)->Pawn != NULL)
				{
					testActor = ((AController*)testActor)->Pawn;
				}
				avgBLoc += testActor->Location;
				actorCnt++;
			}
		}
		if (actorCnt > 0)
		{
			avgBLoc /= actorCnt;
		}
		Distance = (avgALoc - avgBLoc).Size();
	}
}

void USeqAct_Possess::Activated()
{
	PawnToPossess = NULL;

	TArray<UObject**> ObjectVars;
	GetObjectVars(ObjectVars,TEXT("Pawn Target"));
	for (INT VarIdx = 0; VarIdx < ObjectVars.Num(); VarIdx++)
	{
		PawnToPossess = Cast<APawn>(*(ObjectVars(VarIdx)));
		break;
	}
	Super::Activated();
}

void USeqAct_SetCameraTarget::Activated()
{
	CameraTarget = NULL;
	TArray<UObject**> ObjectVars;
	GetObjectVars(ObjectVars,TEXT("Cam Target"));
	for (INT VarIdx = 0; VarIdx < ObjectVars.Num() && CameraTarget == NULL; VarIdx++)
	{
		CameraTarget = Cast<AActor>(*(ObjectVars(VarIdx)));
	}
	Super::Activated();
}

void USeqAct_SetMatInstScalarParam::Activated()
{
	USequenceOp::Activated();

	if (MatInst != NULL)
	{
		MatInst->SetScalarParameterValue(ParamName,ScalarValue);
	}
}

void USeqAct_RandomSwitch::Activated()
{
	USequenceOp::Activated();

	if (InputLinks.Num() > 1 && InputLinks(1).bHasImpulse)
	{
		INT AutoDisabledIdx = 0;
		for(INT Idx=0; Idx<AutoDisabledIndices.Num(); Idx++)
		{
			AutoDisabledIdx = AutoDisabledIndices(Idx);
			OutputLinks(AutoDisabledIdx).bDisabled = FALSE;
		}
		AutoDisabledIndices.Empty();
	}

	if( InputLinks(0).bHasImpulse )
	{
		TArray<INT> ValidLinks;
		for (INT Idx = 0; Idx < OutputLinks.Num(); Idx++)
		{
			if (!OutputLinks(Idx).bDisabled && !(OutputLinks(Idx).bDisabledPIE && GIsEditor))
			{
				ValidLinks.AddItem(Idx);
			}
		}

		if(bLooping && bAutoDisableLinks && ValidLinks.Num() < 1)
		{
			INT AutoDisabledIdx = 0;
			for(INT Idx=0; Idx<AutoDisabledIndices.Num(); Idx++)
			{
				AutoDisabledIdx = AutoDisabledIndices(Idx);
				OutputLinks(AutoDisabledIdx).bDisabled = FALSE;

				if (!(OutputLinks(AutoDisabledIdx).bDisabledPIE && GIsEditor))
				{
					ValidLinks.AddItem(AutoDisabledIdx);
				}

			}
			AutoDisabledIndices.Empty();
		}

		if (ValidLinks.Num() > 0)
		{
			INT OutIdx = ValidLinks(appRand() % ValidLinks.Num());
			OutputLinks(OutIdx).bHasImpulse = TRUE;
			if (bAutoDisableLinks)
			{
				AutoDisabledIndices.AddItem(OutIdx);
				OutputLinks(OutIdx).bDisabled = TRUE;
			}
			for (INT Idx = 0; Idx < Indices.Num(); Idx++)
			{
				Indices(Idx) = OutIdx + 1;
			}
		}
	}
}

void USeqAct_ForceGarbageCollection::Activated()
{
	USequenceOp::Activated();

	for( AController* C=GetWorldInfo()->ControllerList; C!=NULL; C=C->NextController)
	{
		APlayerController* PC = C->GetAPlayerController();
		if( PC )
		{
			PC->eventClientForceGarbageCollection();
		}
	}
}

UBOOL USeqAct_ForceGarbageCollection::UpdateOp(FLOAT DeltaTime)
{
	return !(GWorld->TimeSinceLastPendingKillPurge > GEngine->TimeBetweenPurgingPendingKillObjects) &&
		!UObject::IsIncrementalPurgePending();
}

#if UE3_RETAIL_NATIVE_LOOKUP
void USeqAct_SetMatInstTexParam::Activated()
{
	if (MatInst && NewTexture)
	{
		MatInst->SetTextureParameterValue(ParamName, NewTexture);
	}
}

void USeqAct_SetMatInstVectorParam::Activated()
{
	if (MatInst)
	{
		MatInst->SetVectorParameterValue(ParamName, VectorValue);
	}
}
#endif
