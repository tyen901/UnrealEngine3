#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"

IMPLEMENT_CLASS(USequenceAction);
IMPLEMENT_CLASS(USeqAct_PlayFaceFXAnim);

#if UE3_RETAIL_NATIVE_LOOKUP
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
