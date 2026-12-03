// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

IMPLEMENT_CLASS(USeqAct_Latent);

#if UE3_RETAIL_NATIVE_LOOKUP
#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USeqAct_Latent) == 0xec);
#endif

namespace
{
const Native* FindLatentActionNative(const TCHAR* Name)
{
	if (appStrcmp(Name, TEXT("intUSeqAct_LatentexecAbortFor")) == 0)
	{
		static const Native AbortFor = static_cast<Native>(&USeqAct_Latent::execAbortFor);
		return &AbortFor;
	}
	return NULL;
}
}

void InitializeRetailSeqAct_LatentRegistrant(INT& Lookup)
{
	USeqAct_Latent::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindLatentActionNative);
}
#endif

void USeqAct_Latent::Activated()
{
	bAborted = FALSE;
	Super::Activated();
	// if no actors handled this action then abort
	if (LatentActors.Num() == 0)
	{
		bAborted = TRUE;
	}
}

/**
 * Overridden to store a reference to the targeted actor.
 */
void USeqAct_Latent::PreActorHandle(AActor *inActor)
{
	if (inActor != NULL)
	{
		KISMET_LOG(TEXT("--> Attaching Latent action %s to actor %s"),*GetName(),*inActor->GetName());
		LatentActors.AddItem(inActor);
		inActor->LatentActions.AddItem(this);
	}
}

void USeqAct_Latent::AbortFor(AActor* LatentActor)
{
	// make sure the actor exists in our list
	check(LatentActor != NULL && "Trying abort Latent action with a NULL actor");
	if (!bAborted)
	{
		UBOOL bFoundEntry = FALSE;
		KISMET_LOG(TEXT("%s attempt abort by %s"),*GetName(),*LatentActor->GetName());
		for (INT Idx = 0; Idx < LatentActors.Num() && !bFoundEntry; Idx++)
		{
			if (LatentActors(Idx) == LatentActor)
			{
				bFoundEntry = TRUE;
			}
		}
		if (bFoundEntry)
		{
			KISMET_LOG(TEXT("%s aborted by %s"),*GetName(),*LatentActor->GetName());
			bAborted = TRUE;
		}
	}
}

/**
 * Checks to see if all actors associated with this action
 * have either been destroyed or have finished the latent action.
 */
UBOOL USeqAct_Latent::UpdateOp(FLOAT DeltaTime)
{
	// check to see if this has been aborted
	if (bAborted)
	{
		// clear the Latent actors list
		LatentActors.Empty();
	}
	else
	{
		// iterate through the Latent actors list,
		for (INT Idx = 0; Idx < LatentActors.Num(); Idx++)
		{
			AActor *Actor = LatentActors(Idx);
			// if the actor is invalid or no longer is referencing this action
			if (Actor == NULL || Actor->IsPendingKill() || !Actor->LatentActions.ContainsItem(this))
			{
				// remove the actor from the latent list
				LatentActors.Remove(Idx--,1);
			}
		}
	}
	// return true when our Latentactors list is empty, to indicate all have finished processing
	return (!eventUpdate(DeltaTime) && LatentActors.Num() == 0);
}

void USeqAct_Latent::DeActivated()
{
	// if aborted then activate second Link, otherwise default Link
	if(OutputLinks.Num() > 0)
	{
		INT LinkIdx = ((bAborted && OutputLinks.Num() > 1) ? 1 : 0);
		OutputLinks(LinkIdx).ActivateOutputLink();
	}
	bAborted = FALSE;
}
