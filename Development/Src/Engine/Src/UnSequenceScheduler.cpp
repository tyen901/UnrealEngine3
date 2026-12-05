#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"

#if UE3_RETAIL_NATIVE_LOOKUP

#include "UnCoreNative.h"
#include "EngineSoundClasses.h"

#include "UnSequenceHierarchy.inl"
#include "UnSequenceSubgraph.inl"
#include "UnSequenceLifecycle.inl"
#include "UnSequenceLatent.inl"
#include "UnSequenceLogging.inl"
#include "UnSequencePlaySound.inl"

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USequence) == 0x114);
static_assert(sizeof(FActivateOp) == 0x10);
#endif

IMPLEMENT_CLASS(USequence);
IMPLEMENT_CLASS(USequenceObject);

namespace
{
const Native* FindSequenceNative(const TCHAR* Name)
{
	if (appStrcmp(Name, TEXT("intUSequenceexecSetEnabled")) == 0)
	{
		static const Native SetEnabled = static_cast<Native>(&USequence::execSetEnabled);
		return &SetEnabled;
	}
	if (appStrcmp(Name, TEXT("intUSequenceexecFindSeqObjectsByClass")) == 0)
	{
		static const Native FindByClass = static_cast<Native>(&USequence::execFindSeqObjectsByClass);
		return &FindByClass;
	}
	return NULL;
}

const Native* FindSequenceObjectNative(const TCHAR* Name)
{
	if (appStrcmp(Name, TEXT("intUSequenceObjectexecGetWorldInfo")) == 0)
	{
		static const Native GetWorldInfo = static_cast<Native>(&USequenceObject::execGetWorldInfo);
		return &GetWorldInfo;
	}
	if (appStrcmp(Name, TEXT("intUSequenceObjectexecScriptLog")) == 0)
	{
		static const Native ScriptLog = static_cast<Native>(&USequenceObject::execScriptLog);
		return &ScriptLog;
	}
	return NULL;
}
}

void InitializeRetailSequenceRegistrant(INT& Lookup)
{
	USequence::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSequenceNative);
}

void InitializeRetailSequenceObjectRegistrant(INT& Lookup)
{
	USequenceObject::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSequenceObjectNative);
}

// The Steam release thunk consumes both arguments but its logging body returns.
void USequenceObject::ScriptLog(const FString&, UBOOL)
{
}

void USequenceObject::OnExport()
{
}

namespace
{
const INT MaxActiveSequenceSteps = 999;
}

void USequenceObject::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	MarkPackageDirty();
}

void USequenceObject::DisplayObjectComment() const
{
	if (GEngine->bOnScreenKismetWarnings && bOutputObjCommentToScreen)
	{
		for (AController* Controller = GWorld->GetFirstController();
			Controller != NULL; Controller = Controller->NextController)
		{
			if (Controller->IsA(APlayerController::StaticClass()))
			{
				static_cast<APlayerController*>(Controller)->eventClientMessage(ObjComment, NAME_None);
			}
		}
	}
}

void USequence::CheckForErrors()
{
	const UBOOL bOrphaned = HasAnyFlags(RF_PendingKill) ||
		(ParentSequence && !ParentSequence->SequenceObjects.ContainsItem(this));

	for (INT Index = 0; Index < SequenceObjects.Num();)
	{
		USequenceObject* Object = SequenceObjects(Index);
		if (!Object || Object->HasAnyFlags(RF_PendingKill))
		{
			SequenceObjects.Remove(Index);
		}
		else if (bOrphaned)
		{
			Object->CheckForErrors();
			Object->ParentSequence = NULL;
			Object->MarkPendingKill();
			SequenceObjects.Remove(Index);
		}
		else
		{
			Object->ParentSequence = this;
			Object->CheckForErrors();
			++Index;
		}
	}

	if (GetOuter() == GWorld)
	{
		Rename(NULL, GWorld->CurrentLevel);
	}
}

void USequence::BeginPlay()
{
	InitializeSequence();
	for (INT Index = 0; Index < NestedSequences.Num(); ++Index)
	{
		NestedSequences(Index)->BeginPlay();
	}
	for (INT Index = 0; Index < SequenceObjects.Num(); ++Index)
	{
		if (GetOuter()->IsA(ULevel::StaticClass()))
		{
			if (USeqEvent_SequenceActivated* Event = Cast<USeqEvent_SequenceActivated>(SequenceObjects(Index)))
			{
				Event->CheckActivateSimple();
			}
		}
		if (USeqEvent_LevelLoaded* Event = Cast<USeqEvent_LevelLoaded>(SequenceObjects(Index)))
		{
			Event->CheckActivate(GWorld->GetWorldInfo(), NULL, FALSE);
		}
	}
}

void USequence::NotifyMatchStarted(UBOOL bShouldActivateLevelStartupEvents,
	UBOOL bShouldActivateLevelBeginningEvents, UBOOL bShouldActivateLevelLoadedEvents)
{
	if (bShouldActivateLevelLoadedEvents)
	{
		BeginPlay();
	}
	for (INT Index = 0; Index < NestedSequences.Num(); ++Index)
	{
		NestedSequences(Index)->NotifyMatchStarted(bShouldActivateLevelStartupEvents,
			bShouldActivateLevelBeginningEvents, FALSE);
	}
	for (INT Index = 0; Index < SequenceObjects.Num(); ++Index)
	{
		if (bShouldActivateLevelStartupEvents)
		{
			if (USeqEvent_LevelStartup* Event = Cast<USeqEvent_LevelStartup>(SequenceObjects(Index)))
			{
				Event->CheckActivate(GWorld->GetWorldInfo(), NULL, FALSE);
			}
		}
		if (bShouldActivateLevelBeginningEvents)
		{
			if (USeqEvent_LevelBeginning* Event = Cast<USeqEvent_LevelBeginning>(SequenceObjects(Index)))
			{
				Event->CheckActivate(GWorld->GetWorldInfo(), NULL, FALSE);
			}
		}
	}
}

UBOOL USequence::QueueSequenceOp(USequenceOp* NewSequenceOp, UBOOL bPushTop)
{
	if (NewSequenceOp == NULL)
	{
		return FALSE;
	}

	if (!ActiveSequenceOps.ContainsItem(NewSequenceOp))
	{
		ActiveSequenceOps.InsertItem(NewSequenceOp, bPushTop ? ActiveSequenceOps.Num() : 0);
	}
	return TRUE;
}

void USequence::QueueDelayedSequenceOp(USequenceOp* Activator, const FSeqOpOutputInputLink& Link, FLOAT ActivateDelay)
{
	for (INT Index = 0; Index < DelayedActivatedOps.Num(); ++Index)
	{
		FActivateOp& Pending = DelayedActivatedOps(Index);
		if (Pending.Op == Link.LinkedOp && Pending.InputIdx == Link.InputLinkIdx)
		{
			Pending.ActivatorOp = Activator;
			Pending.RemainingDelay = ActivateDelay;
			return;
		}
	}

	FActivateOp Pending;
	Pending.ActivatorOp = Activator;
	Pending.Op = Link.LinkedOp;
	Pending.InputIdx = Link.InputLinkIdx;
	Pending.RemainingDelay = ActivateDelay;
	DelayedActivatedOps.AddItem(Pending);
}

UBOOL USequence::ExecuteActiveOps(FLOAT DeltaTime, INT MaxSteps)
{
	for (INT Index = 0; Index < DelayedActivatedOps.Num(); ++Index)
	{
		FActivateOp& Pending = DelayedActivatedOps(Index);
		Pending.RemainingDelay -= DeltaTime;
		if (Pending.RemainingDelay <= 0.f)
		{
			USequenceOp* Op = Pending.Op;
			if (Op->InputLinks(Pending.InputIdx).ActivateInputLink())
			{
				Op->OnReceivedImpulse(Pending.ActivatorOp, Pending.InputIdx);
				Op->DisplayObjectComment();
				QueueSequenceOp(Op, FALSE);
			}
			DelayedActivatedOps.Remove(Index--);
		}
	}

	TArray<FActivateOp> Immediate;
	TArray<USequenceOp*> Reactivate;
	for (INT Step = 0; ActiveSequenceOps.Num() > 0 && Step < MaxActiveSequenceSteps &&
		(MaxSteps == 0 || Step < MaxSteps); ++Step)
	{
		USequenceOp* NextOp = ActiveSequenceOps.Pop();
		if (NextOp == NULL)
		{
			continue;
		}

		NextOp->PublishLinkedVariableValues();
		if (!NextOp->bActive)
		{
			NextOp->bActive = TRUE;
			++NextOp->ActivateCount;
			NextOp->Activated();
			NextOp->eventActivated();
		}

		UBOOL bCompleted = FALSE;
		if (NextOp->bActive)
		{
			NextOp->bActive = !NextOp->UpdateOp(DeltaTime);
			if (!NextOp->bActive)
			{
				bCompleted = TRUE;
				NextOp->DeActivated();
				NextOp->eventDeactivated();
				NextOp->PopulateLinkedVariableValues();
			}
			else if (NextOp->bLatentExecution)
			{
				Reactivate.AddUniqueItem(NextOp);
			}

			if (bCompleted || NextOp->bLatentExecution)
			{
				for (INT OutputIndex = 0; OutputIndex < NextOp->OutputLinks.Num(); ++OutputIndex)
				{
					FSeqOpOutputLink& Output = NextOp->OutputLinks(OutputIndex);
					if (Output.bHasImpulse)
					{
						for (INT LinkIndex = 0; LinkIndex < Output.Links.Num(); ++LinkIndex)
						{
							const FSeqOpOutputInputLink& Link = Output.Links(LinkIndex);
							if (Link.LinkedOp != NULL)
							{
								const FLOAT Delay = Link.LinkedOp->InputLinks(Link.InputLinkIdx).ActivateDelay + Output.ActivateDelay;
								if (!(Delay <= 0.f))
								{
									QueueDelayedSequenceOp(NextOp, Link, Delay);
								}
								else
								{
									FActivateOp Pending(EC_EventParm);
									Pending.Op = Link.LinkedOp;
									Pending.InputIdx = Link.InputLinkIdx;
									Immediate.AddItem(Pending);
								}
							}
						}
					}
				}
			}
		}

		for (INT Index = 0; Index < NextOp->InputLinks.Num(); ++Index)
		{
			NextOp->InputLinks(Index).bHasImpulse = FALSE;
		}
		for (INT Index = 0; Index < NextOp->OutputLinks.Num(); ++Index)
		{
			NextOp->OutputLinks(Index).bHasImpulse = FALSE;
		}

		while (Immediate.Num() > 0)
		{
			const FActivateOp Pending = Immediate.Pop();
			if (Pending.Op->InputLinks(Pending.InputIdx).ActivateInputLink())
			{
				Pending.Op->OnReceivedImpulse(NextOp, Pending.InputIdx);
				QueueSequenceOp(Pending.Op, TRUE);
				Pending.Op->DisplayObjectComment();
			}
		}

		if (bCompleted)
		{
			NextOp->PostDeActivated();
		}
	}

	while (Reactivate.Num() > 0)
	{
		USequenceOp* Op = Reactivate.Pop();
		if (Op != NULL && Op->bActive)
		{
			QueueSequenceOp(Op, TRUE);
		}
	}
	return ActiveSequenceOps.Num() == 0;
}

UBOOL USequence::IsEnabled() const
{
	return bEnabled && (ParentSequence == NULL || ParentSequence->IsEnabled());
}

void USequence::SetEnabled(UBOOL bInEnabled)
{
	bEnabled = bInEnabled;
}

UBOOL USequence::UpdateOp(FLOAT DeltaTime)
{
	for (INT Index = 0; Index < UnregisteredEvents.Num(); ++Index)
	{
		if (UnregisteredEvents(Index)->RegisterEvent())
		{
			UnregisteredEvents.Remove(Index--);
		}
	}

	if (IsEnabled())
	{
		ExecuteActiveOps(DeltaTime);
		for (INT Index = 0; Index < NestedSequences.Num(); ++Index)
		{
			if (USequence* Sequence = NestedSequences(Index))
			{
				Sequence->UpdateOp(DeltaTime);
			}
			else
			{
				NestedSequences.Remove(Index--);
			}
		}
	}
	return FALSE;
}

void USequence::UpdateNamedVarStatus()
{
	for (INT Index = 0; Index < SequenceObjects.Num(); ++Index)
	{
		USequenceObject* Object = SequenceObjects(Index);
		if (USeqVar_Named* Variable = Cast<USeqVar_Named>(Object))
		{
			Variable->UpdateStatus();
		}
		else if (USeqAct_ActivateRemoteEvent* Sender = Cast<USeqAct_ActivateRemoteEvent>(Object))
		{
			Sender->UpdateStatus();
		}
		else if (USeqEvent_RemoteEvent* Listener = Cast<USeqEvent_RemoteEvent>(Object))
		{
			Listener->UpdateStatus();
		}
		else if (USeqAct_LevelVisibility* Visibility = Cast<USeqAct_LevelVisibility>(Object))
		{
			Visibility->UpdateStatus();
		}
		else if (USeqAct_LevelStreaming* Streaming = Cast<USeqAct_LevelStreaming>(Object))
		{
			Streaming->UpdateStatus();
		}
		else if (USeqAct_MultiLevelStreaming* MultiStreaming = Cast<USeqAct_MultiLevelStreaming>(Object))
		{
			MultiStreaming->UpdateStatus();
		}
	}
}

void USequence::UpdateInterpActionConnectors()
{
	TArray<USequenceObject*> Actions;
	FindSeqObjectsByClass(USeqAct_Interp::StaticClass(), Actions, TRUE);
	for (INT Index = 0; Index < Actions.Num(); ++Index)
	{
		static_cast<USeqAct_Interp*>(Actions(Index))->UpdateConnectorsFromData();
	}
}

#endif
