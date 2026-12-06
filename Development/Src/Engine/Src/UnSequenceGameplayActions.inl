IMPLEMENT_CLASS(USeqAct_ForceMaterialMipsResident);
IMPLEMENT_CLASS(USeqAct_SetClothFrozen);
IMPLEMENT_CLASS(USeqAct_ToggleDynamicChannel);

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USeqAct_ForceMaterialMipsResident) == 0x10c);
static_assert(offsetof(USeqAct_ForceMaterialMipsResident, ForceDuration) == 0xec);
static_assert(offsetof(USeqAct_ForceMaterialMipsResident, ForceMaterials) == 0xf0);
static_assert(offsetof(USeqAct_ForceMaterialMipsResident, RemainingTime) == 0xfc);
static_assert(offsetof(USeqAct_ForceMaterialMipsResident, ModifiedTextures) == 0x100);
static_assert(sizeof(USeqAct_SetClothFrozen) == 0xe0);
static_assert(sizeof(USeqAct_ToggleDynamicChannel) == 0xdc);
#endif

namespace UE3::RetailEngine
{
UClass* StaticClassSeqAct_ForceMaterialMipsResident() { return USeqAct_ForceMaterialMipsResident::StaticClass(); }
UClass* StaticClassSeqAct_SetClothFrozen() { return USeqAct_SetClothFrozen::StaticClass(); }
UClass* StaticClassSeqAct_ToggleDynamicChannel() { return USeqAct_ToggleDynamicChannel::StaticClass(); }
}

void USeqAct_ForceMaterialMipsResident::Activated()
{
	ModifiedTextures.Empty();

	for (INT MaterialIndex = 0; MaterialIndex < ForceMaterials.Num(); ++MaterialIndex)
	{
		UMaterialInterface* Material = ForceMaterials(MaterialIndex);
		if (!Material)
		{
			continue;
		}
		TArray<UTexture*> Textures;
		Material->GetUsedTextures(Textures, TRUE);
		for (INT TextureIndex = 0; TextureIndex < Textures.Num(); ++TextureIndex)
		{
			if (UTexture2D* Texture2D = Cast<UTexture2D>(Textures(TextureIndex)))
			{
				Texture2D->bForceMiplevelsToBeResident = TRUE;
				ModifiedTextures.AddUniqueItem(Texture2D);
			}
		}
	}

	RemainingTime = ForceDuration;
}

UBOOL USeqAct_ForceMaterialMipsResident::UpdateOp(FLOAT DeltaTime)
{
	RemainingTime -= DeltaTime;
	if (RemainingTime <= 0.0f)
	{
		for (INT TextureIndex = 0; TextureIndex < ModifiedTextures.Num(); ++TextureIndex)
		{
			ModifiedTextures(TextureIndex)->bForceMiplevelsToBeResident = FALSE;
		}
		ModifiedTextures.Empty();
		return TRUE;
	}
	return FALSE;
}

void USeqAct_SetClothFrozen::Activated()
{
	for (INT TargetIndex = 0; TargetIndex < Targets.Num(); ++TargetIndex)
	{
		ASkeletalMeshActor* Actor = Cast<ASkeletalMeshActor>(Targets(TargetIndex));
		if (Actor && Actor->SkeletalMeshComponent)
		{
			Actor->SkeletalMeshComponent->SetClothFrozen(ParamValue);
		}
	}
}

void USeqAct_ToggleDynamicChannel::Activated()
{
	for (INT LinkIndex = 0; LinkIndex < VariableLinks.Num(); ++LinkIndex)
	{
		const FSeqVarLink& Link = VariableLinks(LinkIndex);
		for (INT ValueIndex = 0; ValueIndex < Link.LinkedVariables.Num(); ++ValueIndex)
		{
			USeqVar_Object* Object = Cast<USeqVar_Object>(Link.LinkedVariables(ValueIndex));
			ALight* Light = Object ? Cast<ALight>(Object->ObjValue) : NULL;
			if (!Light || !Light->LightComponent)
			{
				continue;
			}

			ULightComponent* Component = Light->LightComponent;
			FComponentReattachContext ReattachContext(Component);
			if (InputLinks(0).bHasImpulse)
			{
				Component->LightingChannels.Dynamic = TRUE;
			}
			else if (InputLinks(1).bHasImpulse)
			{
				Component->LightingChannels.Dynamic = FALSE;
			}
			else if (InputLinks(2).bHasImpulse)
			{
				Component->LightingChannels.Dynamic = !Component->LightingChannels.Dynamic;
			}
		}
	}
}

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

void USeqAct_ApplySoundNode::Activated()
{
	USequenceOp::Activated();

	if (PlaySound != NULL &&
		ApplyNode != NULL)
	{
		TArray<UObject**> ObjVars;
		GetObjectVars(ObjVars,TEXT("Target"));
		for (INT VarIdx = 0; VarIdx < ObjVars.Num(); VarIdx++)
		{
			AActor *target = Cast<AActor>(*(ObjVars(VarIdx)));
			if (target != NULL)
			{
				for (INT compIdx = 0; compIdx < target->Components.Num(); compIdx++)
				{
					UAudioComponent *comp = Cast<UAudioComponent>(target->Components(compIdx));
					if (comp != NULL &&
						comp->SoundCue == PlaySound)
					{
						ApplyNode->ChildNodes.AddItem(comp->CueFirstNode);
						comp->CueFirstNode = ApplyNode;
					}
				}
			}
		}
	}
}

static INT GetObjectList(USequenceOp *SrcOp,const TCHAR* Desc,TArray<UObject*> &ObjList)
{
	if (SrcOp != NULL)
	{
		TArray<UObject**> ObjVars;
		SrcOp->GetObjectVars(ObjVars,Desc);
		for (INT Idx = 0; Idx < ObjVars.Num(); Idx++)
		{
			UObject *Obj = *(ObjVars(Idx));
			if (Obj != NULL && !Obj->IsPendingKill())
			{
				ObjList.AddUniqueItem(Obj);
				if (Obj->IsA(APawn::StaticClass()))
				{
					APawn *Pawn = (APawn*)(Obj);
					if (Pawn->Controller != NULL && !Pawn->Controller->IsPendingKill())
					{
						ObjList.AddUniqueItem(Pawn->Controller);
					}
				}
				else
				if (Obj->IsA(AController::StaticClass()))
				{
					AController *Controller = (AController*)(Obj);
					if (Controller->Pawn != NULL && !Controller->Pawn->IsPendingKill())
					{
						ObjList.AddUniqueItem(Controller->Pawn);
					}
				}
			}
		}
	}
	return ObjList.Num();
}

void USeqAct_GetProperty::Activated()
{
	USequenceOp::Activated();

	if (PropertyName != NAME_None)
	{
		TArray<UObject*> ObjList;
		GetObjectList(this,TEXT("Target"),ObjList);
		if (ObjList.Num() > 0)
		{
			TArray<UObject**> ObjVars;
			GetObjectVars(ObjVars,TEXT("Object"));
			TArray<INT*> IntVars;
			GetIntVars(IntVars,TEXT("Int"));
			TArray<FLOAT*> FloatVars;
			GetFloatVars(FloatVars,TEXT("Float"));
			TArray<FString*> StringVars;
			GetStringVars(StringVars,TEXT("String"));
			TArray<UBOOL*> BoolVars;
			GetBoolVars(BoolVars,TEXT("Bool"));
			UObject* ObjValue = NULL;
			INT IntValue = 0;
			FLOAT FloatValue = 0.f;
			FString StringValue = TEXT("");
			UBOOL BoolValue = TRUE;
			for (INT ObjIdx = 0; ObjIdx < ObjList.Num(); ObjIdx++)
			{
				UObject *Obj = ObjList(ObjIdx);
				UProperty *Property = FindField<UProperty>(Obj->GetClass(),PropertyName);
				if (Property != NULL)
				{
					if (ObjVars.Num() > 0 && Property->IsA(UObjectProperty::StaticClass()))
					{
						Property->CopySingleValue( (&ObjValue), ((BYTE*)Obj + Property->Offset) );
					}
					if (IntVars.Num() > 0 && (Property->IsA(UIntProperty::StaticClass()) || Property->IsA(UFloatProperty::StaticClass())))
					{
						INT TempIntValue = 0;
						Property->CopySingleValue( (&TempIntValue), ((BYTE*)Obj + Property->Offset) );
						IntValue += TempIntValue;
					}
					if (FloatVars.Num() > 0)
					{
						if (Property->IsA(UFloatProperty::StaticClass()) || Property->IsA(UIntProperty::StaticClass()))
						{
							FLOAT TempFloatValue;
							Property->CopySingleValue( (&TempFloatValue), ((BYTE*)Obj + Property->Offset) );
							FloatValue += TempFloatValue;
						}
						else
						if (Property->IsA(UStructProperty::StaticClass()))
						{
							UScriptStruct *Struct = ((UStructProperty*)Property)->Struct;
							if (Struct->GetFName() == NAME_Vector)
							{
								FVector Vector = *(FVector*)((BYTE*)Obj + Property->Offset);
								FloatValue += Vector.Size();
							}
						}
					}
					if (StringVars.Num() > 0)
					{
						if (Property->IsA(UStrProperty::StaticClass()))
						{
							FString TempStringValue = TEXT("");
							Property->CopySingleValue( (&TempStringValue), ((BYTE*)Obj + Property->Offset) );
							StringValue += TempStringValue;
						}
						else
						{
							FString PropertyString;
							Property->ExportText(0, PropertyString, (BYTE*)Obj, (BYTE*)Obj, Obj, PPF_Localized);
							StringValue += PropertyString;
						}
					}
					if (BoolVars.Num() > 0 && (Property->IsA(UBoolProperty::StaticClass())))
					{
						UBOOL TempBoolValue = FALSE;
						Property->CopySingleValue( (&TempBoolValue), ((BYTE*)Obj + Property->Offset) );
						BoolValue = (BoolValue && TempBoolValue);
					}
				}
			}
			INT Idx;
			for (Idx = 0; Idx < ObjVars.Num(); Idx++)
			{
				*(ObjVars(Idx)) = ObjValue;
			}
			for (Idx = 0; Idx < IntVars.Num(); Idx++)
			{
				*(IntVars(Idx)) = IntValue;
			}
			for (Idx = 0; Idx < FloatVars.Num(); Idx++)
			{
				*(FloatVars(Idx)) = FloatValue;
			}
			for (Idx = 0; Idx < StringVars.Num(); Idx++)
			{
				*(StringVars(Idx)) = StringValue;
			}
			for (Idx = 0; Idx < BoolVars.Num(); Idx++)
			{
				*(BoolVars(Idx)) = BoolValue;
			}
		}
	}
}

void USeqAct_SetMaterial::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	for(INT TargetIndex = 0;TargetIndex < Targets.Num();TargetIndex++)
	{
		ASkeletalMeshActor* SkeletalMeshActor = Cast<ASkeletalMeshActor>(Targets(TargetIndex));
		if(SkeletalMeshActor)
		{
			NewMaterial->CheckMaterialUsage(MATUSAGE_SkeletalMesh);

#if !UE3_RETAIL_TD
			USkeletalMeshComponent* SkelMeshComp = SkeletalMeshActor->SkeletalMeshComponent;
			if( SkelMeshComp && SkelMeshComp->ActiveMorphs.Num() > 0 )
			{
				NewMaterial->CheckMaterialUsage(MATUSAGE_MorphTargets);
			}
#endif

			break;
		}
	}
}

void USeqAct_CameraLookAt::Activated()
{
	RemainingTime = TotalTime;
	if ( TotalTime > 0.0f )
	{
		bUsedTimer = TRUE;
	}

	Super::Activated();

	OutputLinks(0).ActivateOutputLink();
}

UBOOL USeqAct_CameraLookAt::UpdateOp(FLOAT DeltaTime)
{
	if (bUsedTimer)
	{
		RemainingTime -= DeltaTime;
		return RemainingTime <= 0.f;
	}
	else
	{
		return TRUE;
	}
}

void USeqAct_CameraLookAt::DeActivated()
{
	if (bUsedTimer)
	{
		UINT NumPCsFound = 0;

		TArray<UObject**>	ObjVars;
		GetObjectVars(ObjVars,TEXT("Target"));

		for (INT Idx = 0; Idx < ObjVars.Num(); Idx++)
		{
			UObject *Obj = (*(ObjVars(Idx)));

			if (Obj != NULL)
			{
				if (Obj->IsA(APawn::StaticClass()))
				{
					Obj = ((APawn*)Obj)->Controller;
				}

				if (Obj != NULL && Obj->IsA(APlayerController::StaticClass()))
				{
					NumPCsFound++;
					((APlayerController*)Obj)->eventCameraLookAtFinished(this);
				}
			}
		}

		if (NumPCsFound == 0)
		{

#if !UE3_RETAIL_NATIVE_LOOKUP
			KISMET_WARN( TEXT("%s could not find a valid APlayerController!"), *GetPathName() );
#endif
		}

		OutputLinks(1).ActivateOutputLink();
	}
}

void USeqAct_CameraLookAt::UpdateObject()
{
	if (ObjInstanceVersion == 3)
	{
		bTurnInPlace = !bAdjustCamera_DEPRECATED;
	}

	Super::UpdateObject();
}

void USeqAct_IsInObjectList::Activated()
{
	USequenceOp::Activated();

	bObjectFound = FALSE;
	if( TRUE == bCheckForAllObjects )
	{
		bObjectFound = this->TestForAllObjectsInList();
	}
	else
	{
		bObjectFound = this->TestForAnyObjectsInList();
	}
}

UBOOL USeqAct_IsInObjectList::TestForAllObjectsInList()
{
	UBOOL Retval = FALSE;

	TArray<UObject**> ObjsInList;
	GetObjectVars( ObjsInList, TEXT("ObjectListVar") );

	TArray<UObject**> ObjsToTestList;
	GetObjectVars( ObjsToTestList, TEXT("Object(s)ToTest") );


	for( INT ObjToTestIdx = 0; ObjToTestIdx < ObjsToTestList.Num(); ObjToTestIdx++ )
	{
		UBOOL bWasInList = FALSE;

		for( INT ObjListIdx = 0; ObjListIdx < ObjsInList.Num(); ObjListIdx++ )
		{
			if( ( NULL != ObjsToTestList( ObjToTestIdx ) )
				&& ( NULL != ObjsInList( ObjListIdx ) )
				&& ( *ObjsToTestList( ObjToTestIdx ) != *ObjsInList( ObjListIdx ) )
				)
			{
				bWasInList = FALSE;
			}
			else
			{
				bWasInList = TRUE;
				break;
			}
		}

		if( bWasInList == FALSE )
		{
			Retval = FALSE;
			break;
		}
		else
		{
			Retval = TRUE;
		}
	}

	return Retval;
}

UBOOL USeqAct_IsInObjectList::TestForAnyObjectsInList()
{
	UBOOL Retval = FALSE;

	TArray<UObject**> ObjsInList;
	GetObjectVars( ObjsInList, TEXT("ObjectListVar") );

	TArray<UObject**> ObjsToTestList;
	GetObjectVars( ObjsToTestList, TEXT("Object(s)ToTest") );
	for( INT ObjToTestIdx = 0; ObjToTestIdx < ObjsToTestList.Num(); ObjToTestIdx++ )
	{
		for( INT ObjListIdx = 0; ObjListIdx < ObjsInList.Num(); ObjListIdx++ )
		{
			if( ( NULL != ObjsToTestList( ObjToTestIdx ) )
				&& ( NULL != ObjsInList( ObjListIdx ) )
				&& ( *ObjsToTestList( ObjToTestIdx ) == *ObjsInList( ObjListIdx ) )
				)
			{
				Retval = TRUE;
				return Retval;
			}
			else
			{
				Retval = FALSE;
			}
		}
	}

	return Retval;
}

void USeqAct_IsInObjectList::DeActivated()
{
	OutputLinks(bObjectFound ? 0 : 1).ActivateOutputLink();
}

void USeqAct_ModifyObjectList::Activated()
{
	USequenceOp::Activated();
	ActivatedAddRemove();
	TArray<UObject**> ObjsInList;
	GetObjectVars( ObjsInList, TEXT("ObjectListVar") );
	ListEntriesCount = ObjsInList.Num();
}

void USeqAct_ModifyObjectList::ActivatedAddRemove()
{
	if (InputLinks(0).bHasImpulse)
	{
		ActivateAddRemove_Helper( 0 );
	}
	else if (InputLinks(1).bHasImpulse)
	{
		ActivateAddRemove_Helper( 1 );
	}
	else if (InputLinks(2).bHasImpulse)
	{
		ActivateAddRemove_Helper( 2 );
	}
}

void USeqAct_ModifyObjectList::ActivateAddRemove_Helper( INT LinkNum )
{

	for (INT Idx = 0; Idx < VariableLinks.Num(); Idx++)
	{
		if ((VariableLinks(Idx).SupportsVariableType(USeqVar_ObjectList::StaticClass()))
			&& (VariableLinks(Idx).LinkDesc == TEXT("ObjectListVar") )
			)
		{
			for (INT LinkIdx = 0; LinkIdx < VariableLinks(Idx).LinkedVariables.Num(); LinkIdx++)
			{
				USeqVar_ObjectList* AList = Cast<USeqVar_ObjectList>((VariableLinks(Idx).LinkedVariables(LinkIdx)));

				if( AList != NULL )
				{
					if( 2 == LinkNum )
					{
						AList->ObjList.Empty();
					}
					else
					{
						TArray<UObject**> ObjsList;
						GetObjectVars(ObjsList, TEXT("ObjectRef"));
						for( INT ObjIdx = 0; ObjIdx < ObjsList.Num(); ObjIdx++ )
						{
							if( 0 == LinkNum )
							{
								AList->ObjList.AddUniqueItem( *(ObjsList(ObjIdx)) );
							}
							else if( 1 == LinkNum )
							{
								AList->ObjList.RemoveItem( *(ObjsList(ObjIdx)) );
							}
						}
					}
				}
			}
		}
	}
}

void USeqAct_ModifyObjectList::DeActivated()
{
	for (INT LinkIdx = 0; LinkIdx < OutputLinks.Num(); LinkIdx++)
	{
		OutputLinks(LinkIdx).ActivateOutputLink();
	}
}

namespace
{
AActor* FindTraceEndpoint(USequenceOp& Action, const TCHAR* LinkName)
{
	TArray<UObject**> Variables;
	Action.GetObjectVars(Variables, LinkName);
	for (INT Index = 0; Index < Variables.Num(); ++Index)
	{
		AActor* Actor = Cast<AActor>(*Variables(Index));
		if (Actor != NULL && !Actor->IsPendingKill())
		{
			AController* Controller = Cast<AController>(Actor);
			return Controller != NULL && Controller->Pawn != NULL ? Controller->Pawn : Actor;
		}
	}
	return NULL;
}
}

void USeqAct_AIMoveToActor::Activated()
{
}

UBOOL USeqAct_AIMoveToActor::UpdateOp(FLOAT DeltaTime)
{
	for (INT Index = 0; Index < InputLinks.Num(); ++Index)
	{
		if (InputLinks(Index).bHasImpulse)
		{
			USeqAct_Latent::Activated();
			OutputLinks(2).bHasImpulse = TRUE;
			break;
		}
	}
	return Super::UpdateOp(DeltaTime);
}

void USeqAct_AttachToEvent::Activated()
{
	TArray<UObject**> Variables;
	GetObjectVars(Variables, TEXT("Attachee"));
	TArray<AActor*> Attachees;
	for (INT Index = 0; Index < Variables.Num(); ++Index)
	{
		AActor* Actor = Cast<AActor>(*Variables(Index));
		if (Actor == NULL)
		{
			continue;
		}
		if (bPreferController)
		{
			if (APawn* Pawn = Actor->GetAPawn())
			{
				if (Pawn->Controller != NULL)
				{
					Actor = Pawn->Controller;
				}
			}
		}
		else if (AController* Controller = Actor->GetAController())
		{
			if (Controller->Pawn != NULL)
			{
				Actor = Controller->Pawn;
			}
		}
		Attachees.AddUniqueItem(Actor);
	}

	TArray<USequenceEvent*> Events;
	for (INT Index = 0; Index < EventLinks(0).LinkedEvents.Num(); ++Index)
	{
		if (USequenceEvent* Event = EventLinks(0).LinkedEvents(Index))
		{
			Events.AddUniqueItem(Event);
		}
	}

	for (INT ActorIndex = 0; ActorIndex < Attachees.Num(); ++ActorIndex)
	{
		AActor* Actor = Attachees(ActorIndex);
		for (INT EventIndex = 0; EventIndex < Events.Num(); ++EventIndex)
		{
			USequenceEvent* Event = Events(EventIndex);
			USequenceEvent* Copy = static_cast<USequenceEvent*>(
				StaticConstructObject(Event->GetClass(), ParentSequence, NAME_None, 0, Event));
			if (ParentSequence->AddSequenceObject(Copy, FALSE))
			{
				Copy->Originator = Actor;
				Actor->GeneratedEvents.AddItem(Copy);
			}
		}
	}
}

void USeqAct_CauseDamageRadial::Activated()
{
	AController* InstigatorController = Cast<AController>(Instigator);
	if (InstigatorController == NULL)
	{
		if (APawn* Pawn = Cast<APawn>(Instigator))
		{
			InstigatorController = Pawn->Controller;
		}
	}

	TArray<UObject**> Variables;
	GetObjectVars(Variables, TEXT("Target"));
	for (INT Index = 0; Index < Variables.Num(); ++Index)
	{
		AActor* Target = Cast<AActor>(*Variables(Index));
		if (Target == NULL || Target->bDeleteMe)
		{
			continue;
		}
		for (FCheckResult* Hit = GWorld->Hash->ActorOverlapCheck(GMainThreadMemStack, Target, Target->Location, DamageRadius);
			Hit != NULL; Hit = Hit->GetNext())
		{
			AActor* Victim = Hit->Actor;
			if (Victim == NULL)
			{
				continue;
			}
			const FVector Delta = Victim->Location - Target->Location;
			const FLOAT Distance = Delta.Size();
			if (Distance <= DamageRadius)
			{
				const FVector Direction = Delta / Distance;
				INT Amount = appTrunc(DamageAmount);
				if (bDamageFalloff)
				{
					Amount *= appTrunc(1.f - Distance / DamageRadius);
				}
				Victim->eventTakeDamage(Amount, InstigatorController, Target->Location, Direction * Momentum, DamageType);
			}
		}
	}
}

void USeqAct_GetVelocity::Activated()
{
	Velocity = 0.f;
	TArray<UObject**> Variables;
	GetObjectVars(Variables, TEXT("Target"));
	for (INT Index = 0; Index < Variables.Num(); ++Index)
	{
		if (AActor* Actor = Cast<AActor>(*Variables(Index)))
		{
			AController* Controller = Cast<AController>(Actor);
			if (Controller != NULL && Controller->Pawn != NULL)
			{
				Actor = Controller->Pawn;
			}
			Velocity += Actor->Velocity.Size();
		}
	}
}

void USeqAct_Trace::Activated()
{
	AActor* Start = FindTraceEndpoint(*this, TEXT("Start"));
	AActor* End = FindTraceEndpoint(*this, TEXT("End"));
	UBOOL bHit = FALSE;
	if (Start != NULL && End != NULL && (bTraceActors || bTraceWorld))
	{
		DWORD Flags = 0;
		if (bTraceActors)
		{
			Flags |= TRACE_ProjTargets;
		}
		if (bTraceWorld)
		{
			Flags |= TRACE_World;
		}

		const FVector StartLocation = Start->Location + FRotationMatrix(Start->Rotation).TransformNormal(StartOffset);
		const FVector EndLocation = End->Location + FRotationMatrix(End->Rotation).TransformNormal(EndOffset);
		FCheckResult Hit;
		GWorld->SingleLineCheck(Hit, Start, EndLocation, StartLocation, Flags, TraceExtent);
		bHit = Hit.Actor != NULL;
		HitObject = Hit.Actor;
		Distance = ((bHit ? Hit.Location : EndLocation) - StartLocation).Size();
	}
	OutputLinks(bHit ? 1 : 0).bHasImpulse = TRUE;
}

void USeqAct_CameraFade::Activated()
{
	FadeTimeRemaining = FadeTime;
	CachedCameras.Empty();
	for (INT Index = 0; Index < Targets.Num(); ++Index)
	{
		APlayerController* PC = Cast<APlayerController>(Targets(Index));
		if (PC != NULL && PC->PlayerCamera != NULL)
		{
			ACamera* Camera = PC->PlayerCamera;
			CachedCameras.AddItem(Camera);
			Camera->bEnableFading = TRUE;
			Camera->FadeColor = FadeColor;
			Camera->FadeAmount = FadeAlpha.X;
		}
	}
	OutputLinks(0).ActivateOutputLink();
}

UBOOL USeqAct_CameraFade::UpdateOp(FLOAT DeltaTime)
{
	const FLOAT Alpha = Lerp(FadeAlpha.X, FadeAlpha.Y, 1.f - FadeTimeRemaining / FadeTime);
	for (INT Index = 0; Index < CachedCameras.Num(); ++Index)
	{
		if (ACamera* Camera = CachedCameras(Index))
		{
			Camera->FadeAmount = Alpha;
		}
	}

	FadeTimeRemaining -= DeltaTime;
	if (FadeTimeRemaining <= 0.f)
	{
		if (!bPersistFade)
		{
			for (INT Index = 0; Index < CachedCameras.Num(); ++Index)
			{
				if (ACamera* Camera = CachedCameras(Index))
				{
					Camera->bEnableFading = FALSE;
				}
			}
		}
		CachedCameras.Empty();
		OutputLinks(1).ActivateOutputLink();
	}
	return FadeTimeRemaining <= 0.f;
}
