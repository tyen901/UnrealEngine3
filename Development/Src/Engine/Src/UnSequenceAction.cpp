#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"
#include "EngineMaterialClasses.h"
#include "EngineAnimClasses.h"
#include "EngineSoundClasses.h"

IMPLEMENT_CLASS(USequenceAction);
IMPLEMENT_CLASS(USeqAct_PlayFaceFXAnim);

#if UE3_RETAIL_NATIVE_LOOKUP

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USeqAct_Log) == 0xf0);
#endif

IMPLEMENT_CLASS(USeqAct_Log);

void USeqAct_Log::Activated()
{
	FString Message;
	const FName TargetsName(TEXT("Targets"));
	for (INT LinkIndex = 0; LinkIndex < VariableLinks.Num(); ++LinkIndex)
	{
		const FSeqVarLink& Link = VariableLinks(LinkIndex);
		if (Link.PropertyName == TargetsName)
		{
			continue;
		}
		for (INT Index = 0; Index < Link.LinkedVariables.Num(); ++Index)
		{
			if (USequenceVariable* Variable = Link.LinkedVariables(Index))
			{
				if (USeqVar_RandomInt* Random = Cast<USeqVar_RandomInt>(Variable))
				{
					Message += FString::Printf(TEXT(" %d"), *Random->GetIntRef());
				}
				else
				{
					Message += FString::Printf(TEXT(" %s"), *Variable->GetValueStr());
				}
			}
		}
	}
	if (bIncludeObjComment)
	{
		Message += ObjComment;
	}
	if (bIncludeTimeStamp)
	{
		Message += FString::Printf(TEXT(" [ %.2f ]"), GWorld->GetTimeSeconds());
	}
	if (bOutputToScreen && GEngine->bOnScreenKismetWarnings)
	{
		for (AController* Controller = GWorld->GetFirstController(); Controller; Controller = Controller->NextController)
		{
			if (APlayerController* Player = Cast<APlayerController>(Controller))
			{
				Player->eventClientMessage(Message, NAME_None, 0.f);
			}
		}
	}
	if (Targets.Num())
	{
		for (AController* Controller = GWorld->GetFirstController(); Controller; Controller = Controller->NextController)
		{
			if (APlayerController* Player = Cast<APlayerController>(Controller))
			{
				for (INT Index = 0; Index < Targets.Num(); ++Index)
				{
					if (AActor* Actor = Cast<AActor>(Targets(Index)))
					{
						Player->eventAddDebugText(Message, Actor, TargetDuration, TargetOffset, FVector(0.f), FColor(0, 0, 0, 0));
					}
				}
			}
		}
	}
}


IMPLEMENT_CLASS(USeqAct_SetBool);
IMPLEMENT_CLASS(USeqAct_SetObject);
IMPLEMENT_CLASS(USeqAct_GetDistance);
IMPLEMENT_CLASS(USeqAct_Possess);
IMPLEMENT_CLASS(USeqAct_SetCameraTarget);
IMPLEMENT_CLASS(USeqAct_SetMatInstScalarParam);
IMPLEMENT_CLASS(USeqAct_SetMatInstTexParam);
IMPLEMENT_CLASS(USeqAct_SetMatInstVectorParam);
IMPLEMENT_CLASS(USeqAct_ChangeCollision);
IMPLEMENT_CLASS(USeqAct_Switch);
IMPLEMENT_CLASS(USeqAct_RandomSwitch);
IMPLEMENT_CLASS(USeqAct_ForceGarbageCollection);

IMPLEMENT_CLASS(USeqAct_ApplySoundNode);
IMPLEMENT_CLASS(USeqAct_GetProperty);
IMPLEMENT_CLASS(USeqAct_SetMaterial);
IMPLEMENT_CLASS(USeqAct_CameraLookAt);
IMPLEMENT_CLASS(USeqAct_IsInObjectList);
IMPLEMENT_CLASS(USeqAct_ModifyObjectList);

#include "EngineCameraClassesProfile.h"

IMPLEMENT_CLASS(USeqAct_AIMoveToActor);
IMPLEMENT_CLASS(USeqAct_AttachToEvent);
IMPLEMENT_CLASS(USeqAct_CauseDamage);
IMPLEMENT_CLASS(USeqAct_CauseDamageRadial);
IMPLEMENT_CLASS(USeqAct_GetVelocity);
IMPLEMENT_CLASS(USeqAct_Trace);
IMPLEMENT_CLASS(USeqAct_CameraFade);

namespace UE3::RetailEngine
{
UClass* StaticClassSeqAct_AIMoveToActor() { return USeqAct_AIMoveToActor::StaticClass(); }
UClass* StaticClassSeqAct_AttachToEvent() { return USeqAct_AttachToEvent::StaticClass(); }
UClass* StaticClassSeqAct_CauseDamage() { return USeqAct_CauseDamage::StaticClass(); }
UClass* StaticClassSeqAct_CauseDamageRadial() { return USeqAct_CauseDamageRadial::StaticClass(); }
UClass* StaticClassSeqAct_GetVelocity() { return USeqAct_GetVelocity::StaticClass(); }
UClass* StaticClassSeqAct_Trace() { return USeqAct_Trace::StaticClass(); }
UClass* StaticClassSeqAct_CameraFade() { return USeqAct_CameraFade::StaticClass(); }
}

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USeqAct_AIMoveToActor) == 0xf0);
static_assert(sizeof(USeqAct_AttachToEvent) == 0xe0);
static_assert(sizeof(USeqAct_CauseDamage) == 0xec);
static_assert(sizeof(USeqAct_CauseDamageRadial) == 0xf4);
static_assert(sizeof(USeqAct_GetVelocity) == 0xe0);
static_assert(sizeof(USeqAct_Trace) == 0x10c);
static_assert(sizeof(USeqAct_CameraFade) == 0x100);
static_assert(offsetof(USeqAct_CauseDamage, DamageType) == 0xdc);
static_assert(offsetof(USeqAct_CauseDamage, Instigator) == 0xe8);
static_assert(offsetof(USeqAct_CauseDamageRadial, DamageRadius) == 0xe8);
static_assert(offsetof(USeqAct_CauseDamageRadial, Instigator) == 0xf0);
static_assert(offsetof(USeqAct_GetVelocity, Velocity) == 0xdc);
static_assert(offsetof(USeqAct_Trace, HitObject) == 0x104);
static_assert(offsetof(USeqAct_Trace, Distance) == 0x108);
static_assert(offsetof(USeqAct_CameraFade, CachedCameras) == 0xf4);
#endif

#include "UnSequenceGameplayActions.inl"

IMPLEMENT_CLASS(USeqAct_SetSequenceVariable);
IMPLEMENT_CLASS(USeqAct_SetFloat);
IMPLEMENT_CLASS(USeqAct_SetInt);
IMPLEMENT_CLASS(USeqAct_SetString);
IMPLEMENT_CLASS(USeqAct_AddFloat);
IMPLEMENT_CLASS(USeqAct_AddInt);
IMPLEMENT_CLASS(USeqAct_SubtractFloat);
IMPLEMENT_CLASS(USeqAct_SubtractInt);
IMPLEMENT_CLASS(USeqAct_MultiplyFloat);
IMPLEMENT_CLASS(USeqAct_MultiplyInt);
IMPLEMENT_CLASS(USeqAct_DivideFloat);
IMPLEMENT_CLASS(USeqAct_DivideInt);
IMPLEMENT_CLASS(USeqAct_CastToFloat);
IMPLEMENT_CLASS(USeqAct_CastToInt);
IMPLEMENT_CLASS(USeqAct_SetPhysics);
IMPLEMENT_CLASS(USeqAct_SetBlockRigidBody);
IMPLEMENT_CLASS(USeqAct_SetRigidBodyIgnoreVehicles);
IMPLEMENT_CLASS(USeqAct_Toggle);
IMPLEMENT_CLASS(USeqAct_FinishSequence);

namespace UE3::RetailEngine
{
UClass* StaticClassSeqAct_FinishSequence()
{
	return USeqAct_FinishSequence::StaticClass();
}

UClass* StaticClassSeqAct_Toggle()
{
	return USeqAct_Toggle::StaticClass();
}
}

#include "UnSequenceToggle.inl"

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USeqAct_FinishSequence) == 0xe8);
static_assert(offsetof(USeqAct_FinishSequence, OutputLabel) == 0xdc);
#endif

void USeqAct_FinishSequence::Activated()
{
	USequence* Sequence = ParentSequence;
	if (Sequence == NULL)
	{
		return;
	}

	for (INT OutputIndex = 0; OutputIndex < Sequence->OutputLinks.Num(); ++OutputIndex)
	{
		FSeqOpOutputLink& Output = Sequence->OutputLinks(OutputIndex);
		if (Output.LinkedOp != this || Output.bDisabled || (Output.bDisabledPIE && GIsEditor))
		{
			continue;
		}

		for (INT LinkIndex = 0; LinkIndex < Output.Links.Num(); ++LinkIndex)
		{
			const FSeqOpOutputInputLink& Link = Output.Links(LinkIndex);
			USequenceOp* Destination = Link.LinkedOp;
			if (Destination != NULL && Destination->InputLinks.IsValidIndex(Link.InputLinkIdx) &&
				Destination->InputLinks(Link.InputLinkIdx).ActivateInputLink())
			{
				Sequence->ParentSequence->QueueSequenceOp(Destination, TRUE);
				Destination->DisplayObjectComment();
			}
		}
		break;
	}
}

void USeqAct_FinishSequence::OnCreated()
{
	ObjInstanceVersion = ObjClassVersion;
	if (USequence* Sequence = Cast<USequence>(GetOuter()))
	{
		Sequence->UpdateConnectors();
	}
}

void USeqAct_FinishSequence::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (USequence* Sequence = Cast<USequence>(GetOuter()))
	{
		Sequence->UpdateConnectors();
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

#endif

namespace
{
FName GetHandlerName(USequenceAction& Action)
{
	const FString ClassName = Action.GetClass()->GetName();
	const INT Separator = ClassName.InStr(TEXT("_"));
	return Separator == INDEX_NONE ? NAME_None : FName(*FString::Printf(TEXT("On%s"), *ClassName.Mid(Separator + 1)));
}

struct FActionHandler_Parms
{
	USequenceAction* Action;
};
}

void USequenceAction::Activated()
{
	InitializeLinkedVariableValues();
	if (!bCallHandler)
	{
		return;
	}
	if (HandlerName == NAME_None)
	{
		HandlerName = GetHandlerName(*this);
	}
	if (HandlerName == NAME_None)
	{
		return;
	}
	for (INT Index = 0; Index < Targets.Num(); ++Index)
	{
		UObject* Target = Targets(Index);
		if (!Target || Target->IsPendingKill())
		{
			continue;
		}

		UFunction* Handler = Target->FindFunction(HandlerName);
		if (!Handler)
		{
			APawn* Pawn = Target->IsA(APawn::StaticClass()) ? static_cast<APawn*>(Target) : NULL;
			if (Pawn && Pawn->Controller)
			{
				Target = Pawn->Controller;
			}
			else if (Target->IsA(AController::StaticClass()))
			{
				Target = static_cast<AController*>(Target)->Pawn;
			}
			else
			{
				continue;
			}
			if (!Target)
			{
				continue;
			}
			Handler = Target->FindFunction(HandlerName);
		}
		if (!Handler || Handler->NumParms != 1)
		{
			continue;
		}
		UObjectProperty* ActionProperty = Cast<UObjectProperty>(Handler->PropertyLink);
		if (!ActionProperty || !GetClass()->IsChildOf(ActionProperty->PropertyClass))
		{
			continue;
		}
		if (Target->IsA(AActor::StaticClass()))
		{
			PreActorHandle(static_cast<AActor*>(Target));
		}
		FActionHandler_Parms Parms{this};
		Target->ProcessEvent(Handler, &Parms);
	}
}
