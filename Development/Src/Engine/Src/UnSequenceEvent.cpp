#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"
#include "EngineInterpolationClasses.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_NATIVE_LOOKUP

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USeqEvent_Console) == 0x108);
#endif

IMPLEMENT_CLASS(USeqEvent_Console);


IMPLEMENT_CLASS(USeqEvent_AISeeEnemy);
IMPLEMENT_CLASS(USeqEvent_SeeDeath);
IMPLEMENT_CLASS(USeqEvent_ProjectileLanded);

#include "UnSequenceGameplayEvents.inl"

IMPLEMENT_CLASS(USeqEvent_ConstraintBroken);
#if WITH_EDITORONLY_DATA
#include "UnLinkedObjDrawUtils.h"
#endif

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USequenceEvent) == 0xf4);
static_assert(sizeof(USeqEvent_Mover) == 0xf8);
static_assert(offsetof(USeqEvent_Mover, StayOpenTime) == 0xf4);
static_assert(sizeof(USeqEvent_Destroyed) == 0xf4);
static_assert(sizeof(USeqEvent_GetInventory) == 0xf4);
static_assert(sizeof(USeqEvent_LevelBeginning) == 0xf4);
static_assert(sizeof(USeqEvent_LevelLoaded) == 0xf4);
static_assert(sizeof(USeqEvent_LevelStartup) == 0xf4);
static_assert(sizeof(USeqEvent_SequenceActivated) == 0x100);
static_assert(sizeof(FQueuedActivationInfo) == 0x18);
static_assert(sizeof(USeqEvent_RemoteEvent) == 0x100);
static_assert(sizeof(USeqEvent_Used) == 0x10c);
static_assert(sizeof(USeqEvent_Touch) == 0x11c);
static_assert(offsetof(USeqEvent_Touch, ClassProximityTypes) == 0xf4);
static_assert(offsetof(USeqEvent_Touch, IgnoredClassProximityTypes) == 0x100);
static_assert(offsetof(USeqEvent_Touch, TouchedList) == 0x110);
static_assert(offsetof(USeqEvent_Used, InteractDistance) == 0xf8);
static_assert(sizeof(USeqAct_ActivateRemoteEvent) == 0xec);
#endif

IMPLEMENT_CLASS(USequenceEvent);
IMPLEMENT_CLASS(USeqEvent_Mover);
IMPLEMENT_CLASS(USeqEvent_Destroyed);
IMPLEMENT_CLASS(USeqEvent_Used);
IMPLEMENT_CLASS(USeqEvent_Touch);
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

namespace
{
const Native* FindSeqEventTouchNative(const TCHAR* Name)
{
	if (appStrcmp(Name, TEXT("intUSeqEvent_TouchexecCheckUnTouchActivate")) == 0)
	{
		static const Native Untouch = static_cast<Native>(&USeqEvent_Touch::execCheckUnTouchActivate);
		return &Untouch;
	}
	if (appStrcmp(Name, TEXT("intUSeqEvent_TouchexecCheckTouchActivate")) == 0)
	{
		static const Native Touch = static_cast<Native>(&USeqEvent_Touch::execCheckTouchActivate);
		return &Touch;
	}
	return NULL;
}

AActor* GetTouchInstigator(AActor* Instigator)
{
	if (AProjectile* Projectile = Cast<AProjectile>(Instigator))
	{
		if (Projectile->Instigator != NULL)
		{
			return Projectile->Instigator;
		}
	}
	return Instigator;
}
}

void InitializeRetailSeqEvent_TouchRegistrant(INT& Lookup)
{
	USeqEvent_Touch::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSeqEventTouchNative);
}

UBOOL USeqEvent_Touch::CheckActivate(AActor* InOriginator, AActor* InInstigator, UBOOL,
	TArray<INT>* ActivateIndices, UBOOL bPushTop)
{
	if (!bEnabled || InInstigator == NULL)
	{
		return FALSE;
	}

	for (INT Index = 0; Index < IgnoredClassProximityTypes.Num(); ++Index)
	{
		if (InInstigator->IsA(IgnoredClassProximityTypes(Index)))
		{
			return FALSE;
		}
	}
	if (ClassProximityTypes.Num() != 0)
	{
		UBOOL bMatched = FALSE;
		for (INT Index = 0; Index < ClassProximityTypes.Num() && !bMatched; ++Index)
		{
			bMatched = InInstigator->IsA(ClassProximityTypes(Index));
		}
		if (!bMatched)
		{
			return FALSE;
		}
	}
	return Super::CheckActivate(InOriginator, InInstigator, TRUE, ActivateIndices, bPushTop);
}

UBOOL USeqEvent_Touch::CheckTouchActivate(AActor* InOriginator, AActor* InInstigator, UBOOL bTest)
{
	if (bUseInstigator)
	{
		InInstigator = GetTouchInstigator(InInstigator);
	}
	if (!bAllowDeadPawns && InInstigator != NULL)
	{
		APawn* Pawn = InInstigator->GetAPawn();
		if (Pawn != NULL && Pawn->Health <= 0)
		{
			return FALSE;
		}
	}
	if (!CheckActivate(InOriginator, InInstigator, bTest) ||
		(bForceOverlapping && !InInstigator->IsOverlapping(InOriginator)))
	{
		return FALSE;
	}
	if (!bTest)
	{
		TArray<INT> Outputs;
		Outputs.AddItem(0);
		ActivateEvent(InOriginator, InInstigator, &Outputs, FALSE, FALSE);
		TouchedList.AddItem(InInstigator);
	}
	return TRUE;
}

UBOOL USeqEvent_Touch::CheckUnTouchActivate(AActor* InOriginator, AActor* InInstigator, UBOOL bTest)
{
	if (bUseInstigator)
	{
		InInstigator = GetTouchInstigator(InInstigator);
	}
	INT TouchIndex = INDEX_NONE;
	if (!TouchedList.FindItem(InInstigator, TouchIndex))
	{
		return FALSE;
	}

	const FLOAT SavedActivationTime = ActivationTime;
	const UBOOL bSavedPlayerOnly = bPlayerOnly;
	ActivationTime = 0.f;
	bPlayerOnly = FALSE;
	const UBOOL bAccepted = CheckActivate(InOriginator, InInstigator, bTest);
	bPlayerOnly = bSavedPlayerOnly;
	ActivationTime = SavedActivationTime;

	if (bAccepted && !bTest)
	{
		TArray<INT> Outputs;
		Outputs.AddItem(1);
		ActivateEvent(InOriginator, InInstigator, &Outputs, FALSE, FALSE);
		TouchedList.Remove(TouchIndex, 1);
	}
	return bAccepted;
}

void USeqEvent_Touch::execCheckTouchActivate(FFrame& Stack, RESULT_DECL)
{
	P_GET_ACTOR(InOriginator);
	P_GET_ACTOR(InInstigator);
	P_GET_UBOOL_OPTX(bTest, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = CheckTouchActivate(InOriginator, InInstigator, bTest);
}

void USeqEvent_Touch::execCheckUnTouchActivate(FFrame& Stack, RESULT_DECL)
{
	P_GET_ACTOR(InOriginator);
	P_GET_ACTOR(InInstigator);
	P_GET_UBOOL_OPTX(bTest, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = CheckUnTouchActivate(InOriginator, InInstigator, bTest);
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
