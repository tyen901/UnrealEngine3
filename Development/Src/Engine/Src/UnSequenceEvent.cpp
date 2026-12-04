#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"
#include "EngineInterpolationClasses.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_NATIVE_LOOKUP

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USequenceEvent) == 0xf4);
static_assert(sizeof(USeqEvent_Mover) == 0xf8);
static_assert(STRUCT_OFFSET(USeqEvent_Mover, StayOpenTime) == 0xf4);
static_assert(sizeof(USeqEvent_Destroyed) == 0xf4);
static_assert(sizeof(USeqEvent_GetInventory) == 0xf4);
static_assert(sizeof(USeqEvent_LevelBeginning) == 0xf4);
static_assert(sizeof(USeqEvent_LevelLoaded) == 0xf4);
static_assert(sizeof(USeqEvent_LevelStartup) == 0xf4);
static_assert(sizeof(USeqEvent_SequenceActivated) == 0x100);
static_assert(sizeof(FQueuedActivationInfo) == 0x18);
static_assert(sizeof(USeqEvent_RemoteEvent) == 0x100);
static_assert(sizeof(USeqEvent_Used) == 0x10c);
static_assert(offsetof(USeqEvent_Used, InteractDistance) == 0xf8);
static_assert(sizeof(USeqAct_ActivateRemoteEvent) == 0xec);
#endif

IMPLEMENT_CLASS(USequenceEvent);
IMPLEMENT_CLASS(USeqEvent_Mover);
IMPLEMENT_CLASS(USeqEvent_Destroyed);
IMPLEMENT_CLASS(USeqEvent_Used);
IMPLEMENT_CLASS(USeqEvent_LevelBeginning);
IMPLEMENT_CLASS(USeqEvent_LevelLoaded);
IMPLEMENT_CLASS(USeqEvent_LevelStartup);
IMPLEMENT_CLASS(USeqEvent_SequenceActivated);
IMPLEMENT_CLASS(USeqEvent_RemoteEvent);
IMPLEMENT_CLASS(USeqAct_ActivateRemoteEvent);

#include "UnSequenceInventory.inl"
#include "UnSequenceMover.inl"

namespace UE3::RetailEngine
{
UClass* StaticClassSeqEvent_Mover()
{
	return USeqEvent_Mover::StaticClass();
}

UClass* StaticClassSeqEvent_Used()
{
	return USeqEvent_Used::StaticClass();
}

UClass* StaticClassSeqEvent_Destroyed()
{
	return USeqEvent_Destroyed::StaticClass();
}

UClass* StaticClassSeqEvent_GetInventory()
{
	return USeqEvent_GetInventory::StaticClass();
}

UClass* StaticClassSeqEvent_LevelBeginning()
{
	return USeqEvent_LevelBeginning::StaticClass();
}

UClass* StaticClassSeqEvent_LevelLoaded()
{
	return USeqEvent_LevelLoaded::StaticClass();
}

UClass* StaticClassSeqEvent_LevelStartup()
{
	return USeqEvent_LevelStartup::StaticClass();
}

UClass* StaticClassSeqEvent_SequenceActivated()
{
	return USeqEvent_SequenceActivated::StaticClass();
}

UClass* StaticClassSeqEvent_RemoteEvent()
{
	return USeqEvent_RemoteEvent::StaticClass();
}

UClass* StaticClassSeqAct_ActivateRemoteEvent()
{
	return USeqAct_ActivateRemoteEvent::StaticClass();
}
}

namespace
{
const Native* FindSequenceEventNative(const TCHAR* Name)
{
	if (appStrcmp(Name, TEXT("intUSequenceEventexecCheckActivate")) == 0)
	{
		static const Native CheckActivate = static_cast<Native>(&USequenceEvent::execCheckActivate);
		return &CheckActivate;
	}
	return NULL;
}
}

void InitializeRetailSequenceEventRegistrant(INT& Lookup)
{
	USequenceEvent::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSequenceEventNative);
}

void USeqEvent_SequenceActivated::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (USequence* Sequence = Cast<USequence>(GetOuter()))
	{
		Sequence->UpdateConnectors();
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void USeqEvent_SequenceActivated::OnCreated()
{
	ObjInstanceVersion = ObjClassVersion;
	if (USequence* Sequence = Cast<USequence>(GetOuter()))
	{
		Sequence->UpdateConnectors();
	}
}

UBOOL USeqEvent_SequenceActivated::CheckActivateSimple()
{
	if (!bEnabled)
	{
		return FALSE;
	}
	if (bClientSideOnly ? !GWorld->IsClient() : (!GWorld->IsServer() && GWorld->GetNetMode() != NM_Standalone))
	{
		return FALSE;
	}
	if (MaxTriggerCount != 0 && TriggerCount >= MaxTriggerCount)
	{
		return FALSE;
	}
	ActivateEvent(NULL, NULL);
	return TRUE;
}

UBOOL USequenceEvent::RegisterEvent()
{
	if (Originator != NULL && !Originator->IsPendingKill())
	{
		Originator->GeneratedEvents.AddUniqueItem(this);
	}
	eventRegisterEvent();
	bRegistered = TRUE;
	return bRegistered;
}

void USequenceEvent::DebugActivateEvent(AActor* InOriginator, AActor* InInstigator, TArray<INT>* ActivateIndices)
{
	ActivateEvent(InOriginator, InInstigator, ActivateIndices);
}

UBOOL USequenceEvent::CheckActivate(AActor* InOriginator, AActor* InInstigator, UBOOL bTest,
	TArray<INT>* ActivateIndices, UBOOL bPushTop)
{
	if (bClientSideOnly ? !GWorld->IsClient() : (!GWorld->IsServer() && GWorld->GetNetMode() != NM_Standalone))
	{
		return FALSE;
	}
	if (!GWorld->HasBegunPlay() || IsPendingKill() ||
		(ParentSequence != NULL && !ParentSequence->IsEnabled()) || InOriginator == NULL)
	{
		return FALSE;
	}
	if (bPlayerOnly && (InInstigator == NULL || !InInstigator->IsPlayerOwned()))
	{
		return FALSE;
	}
	if (MaxTriggerCount != 0 && TriggerCount >= MaxTriggerCount)
	{
		return FALSE;
	}
	if (ReTriggerDelay != 0.f && TriggerCount != 0 &&
		!(static_cast<DOUBLE>(GWorld->GetTimeSeconds()) - ActivationTime > ReTriggerDelay))
	{
		return FALSE;
	}
	if (!bTest && bEnabled)
	{
		ActivateEvent(InOriginator, InInstigator, ActivateIndices, bPushTop);
	}
	return TRUE;
}

UBOOL USeqEvent_Used::CheckActivate(AActor* InOriginator, AActor* InInstigator, UBOOL bTest,
	TArray<INT>* ActivateIndices, UBOOL bPushTop)
{
	if (!((InOriginator->Location - InInstigator->Location).Size() <= InteractDistance))
	{
		return FALSE;
	}
	const UBOOL bActivated = Super::CheckActivate(InOriginator, InInstigator, bTest, ActivateIndices, bPushTop);
	if (bActivated && InOriginator && InInstigator)
	{
		TArray<FLOAT*> Distances;
		GetFloatVars(Distances, TEXT("Distance"));
		if (Distances.Num())
		{
			const FLOAT Distance = (InInstigator->Location - InOriginator->Location).Size();
			for (INT Index = 0; Index < Distances.Num(); ++Index)
			{
				*Distances(Index) = Distance;
			}
		}
	}
	return bActivated;
}

void USequenceEvent::execCheckActivate(FFrame& Stack, RESULT_DECL)
{
	P_GET_ACTOR(InOriginator);
	P_GET_ACTOR(InInstigator);
	P_GET_UBOOL_OPTX(bTest,FALSE);
	P_GET_TARRAY_REF(INT,ActivateIndices);
	P_GET_UBOOL_OPTX(bPushTop,FALSE);
	P_FINISH;

	*static_cast<UBOOL*>(Result) = CheckActivate(InOriginator, InInstigator, bTest,
		pActivateIndices != NULL && pActivateIndices->Num() > 0 ? pActivateIndices : NULL, bPushTop);
}

void USequenceEvent::ActivateEvent(AActor* InOriginator, AActor* InInstigator, TArray<INT>* ActivateIndices,
	UBOOL bPushTop, UBOOL bFromQueued)
{
	Originator = InOriginator;
	Instigator = InInstigator;
	if (!bFromQueued)
	{
		ActivationTime = GWorld->GetTimeSeconds();
		++TriggerCount;
	}
	if (bActive)
	{
		FQueuedActivationInfo& Pending = QueuedActivations(QueuedActivations.AddZeroed());
		Pending.InOriginator = InOriginator;
		Pending.InInstigator = InInstigator;
		Pending.bPushTop = bPushTop;
		if (ActivateIndices != NULL)
		{
			for (INT Index = 0; Index < ActivateIndices->Num(); ++Index)
			{
				Pending.ActivateIndices.AddItem((*ActivateIndices)(Index));
			}
		}
		return;
	}

	bActive = TRUE;
	Activated();
	eventActivated();
	InitializeLinkedVariableValues();
	PopulateLinkedVariableValues();

	if (ActivateIndices != NULL)
	{
		for (INT Index = 0; Index < ActivateIndices->Num(); ++Index)
		{
			const INT OutputIndex = (*ActivateIndices)(Index);
			if (OutputLinks.IsValidIndex(OutputIndex))
			{
				OutputLinks(OutputIndex).ActivateOutputLink();
			}
		}
	}
	else
	{
		for (INT Index = 0; Index < OutputLinks.Num(); ++Index)
		{
			OutputLinks(Index).ActivateOutputLink();
		}
	}
	DisplayObjectComment();
	ParentSequence->QueueSequenceOp(this, bPushTop);
}

void USequenceEvent::DeActivated()
{
}

void USequenceEvent::PostDeActivated()
{
	if (QueuedActivations.Num() > 0)
	{
		FQueuedActivationInfo& Pending = QueuedActivations(0);
		ActivateEvent(Pending.InOriginator, Pending.InInstigator,
			Pending.ActivateIndices.Num() > 0 ? &Pending.ActivateIndices : NULL, Pending.bPushTop, TRUE);
		QueuedActivations.Remove(0);
	}
}

void USequenceEvent::InitializeLinkedVariableValues()
{
	TArray<UObject**> InstigatorVariables;
	GetObjectVars(InstigatorVariables, TEXT("Instigator"));
	for (INT Index = 0; Index < InstigatorVariables.Num(); ++Index)
	{
		*InstigatorVariables(Index) = Instigator;
	}
}

namespace
{
template<class T>
UBOOL HasRemoteEventPeer(FName EventName)
{
	for (TObjectIterator<ULevel> Level; Level; ++Level)
	{
		if (Level->GameSequences.Num() > 0)
		{
			TArray<USequenceObject*> Matches;
			Level->GameSequences(0)->FindSeqObjectsByClass(T::StaticClass(), Matches, TRUE);
			for (INT Index = 0; Index < Matches.Num(); ++Index)
			{
				T* Peer = static_cast<T*>(Matches(Index));
				if (Peer != NULL && Peer->EventName == EventName)
				{
					return TRUE;
				}
			}
		}
	}
	return FALSE;
}
}

void USeqAct_ActivateRemoteEvent::Activated()
{
	AActor* Originator = GWorld != NULL ? GWorld->GetWorldInfo() : NULL;
	if (Instigator == NULL)
	{
		Instigator = Originator;
	}

	USequence* Root = Cast<USequence>(this);
	for (USequence* Parent = ParentSequence; Parent != NULL; Parent = Parent->ParentSequence)
	{
		Root = Parent;
	}
	TArray<USequenceObject*> Matches;
	Root->FindSeqObjectsByClass(USeqEvent_RemoteEvent::StaticClass(), Matches, TRUE);
	for (INT Index = 0; Index < Matches.Num(); ++Index)
	{
		USeqEvent_RemoteEvent* Listener = static_cast<USeqEvent_RemoteEvent*>(Matches(Index));
		if (Listener != NULL && Listener->EventName == EventName && Listener->bEnabled)
		{
			Listener->CheckActivate(Originator, Instigator, FALSE, NULL);
		}
	}
}

void USeqAct_ActivateRemoteEvent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (PropertyChangedEvent.Property != NULL && PropertyChangedEvent.Property->GetFName() == FName(TEXT("EventName")))
	{
		UpdateStatus();
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void USeqAct_ActivateRemoteEvent::UpdateStatus()
{
	bStatusIsOk = HasRemoteEventPeer<USeqEvent_RemoteEvent>(EventName);
}

void USeqEvent_RemoteEvent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (PropertyChangedEvent.Property != NULL && PropertyChangedEvent.Property->GetFName() == FName(TEXT("EventName")))
	{
		UpdateStatus();
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void USeqEvent_RemoteEvent::UpdateStatus()
{
	bStatusIsOk = HasRemoteEventPeer<USeqAct_ActivateRemoteEvent>(EventName);
}

#endif
