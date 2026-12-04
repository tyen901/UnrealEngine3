#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"

IMPLEMENT_CLASS(USequenceAction);
IMPLEMENT_CLASS(USeqAct_PlayFaceFXAnim);

#if UE3_RETAIL_NATIVE_LOOKUP
IMPLEMENT_CLASS(USeqAct_Toggle);

namespace UE3::RetailEngine
{
UClass* StaticClassSeqAct_Toggle()
{
	return USeqAct_Toggle::StaticClass();
}
}

#include "UnSequenceToggle.inl"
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
