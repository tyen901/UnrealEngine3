IMPLEMENT_CLASS(USeqAct_PlaySound);

#if UE3_RETAIL_NATIVE_LOOKUP
static_assert(sizeof(USeqAct_PlaySound) == 0x10c);

namespace UE3::RetailEngine
{
UClass* StaticClassSeqAct_PlaySound()
{
	return USeqAct_PlaySound::StaticClass();
}
}
#endif

/**
 * Returns the first wave node in the given sound node.
 */
#if UE3_RETAIL_NATIVE_LOOKUP
static FLOAT FindLongestWaveDuration(USoundNode* RootNode)
{
	FLOAT Duration = 0.0f;
	TArray<USoundNode*> Nodes;
	Nodes.AddItem(RootNode);
	while (Nodes.Num() > 0)
	{
		USoundNode* Node = Nodes.Pop();
		if (Node)
		{
			if (USoundNodeWave* Wave = Cast<USoundNodeWave>(Node))
			{
				if (Wave->Duration > Duration)
				{
					Duration = Wave->Duration;
				}
			}
			for (INT Index = 0; Index < Node->ChildNodes.Num(); ++Index)
			{
				Nodes.AddItem(Node->ChildNodes(Index));
			}
		}
	}
	return Duration;
}

void USeqAct_PlaySound::BeginSoundDuration()
{
	SoundDuration = (FindLongestWaveDuration(PlaySound->FirstNode) + ExtraDelay) * GWorld->GetWorldInfo()->TimeDilation;
	InputLinks(0).bHasImpulse = FALSE;
}
#else
static USoundNodeWave* FindFirstWaveNode(USoundNode *rootNode)
{
	USoundNodeWave* waveNode = NULL;
	TArray<USoundNode*> chkNodes;
	chkNodes.AddItem(rootNode);
	while (waveNode == NULL &&
		   chkNodes.Num() > 0)
	{
		USoundNode *node = chkNodes.Pop();
		if (node != NULL)
		{
			waveNode = Cast<USoundNodeWave>(node);
			for (INT Idx = 0; Idx < node->ChildNodes.Num() && waveNode == NULL; Idx++)
			{
				chkNodes.AddItem(node->ChildNodes(Idx));
			}
		}
	}
	return waveNode;
}
#endif

static void CollectSoundTargets(const TArray<UObject**>& ObjVars, TArray<UObject*>& Targets)
{
	for (INT Idx = 0; Idx < ObjVars.Num(); Idx++)
	{
		// use the pawn for any controllers if possible
		AController *Controller = Cast<AController>(*(ObjVars(Idx)));
		if (Controller != NULL && Controller->Pawn != NULL)
		{
			Targets.AddItem(Controller->Pawn);
		}
		else
		{
			Targets.AddItem(*(ObjVars(Idx)));
		}
	}
}

static void StopSoundTargets(const TArray<UObject*>& Targets, UBOOL bHasTargets,
	USoundCue* PlaySound, FLOAT FadeOutTime)
{
	if (!bHasTargets)
	{
		// stop the sound cue on each player
		for (AController* C = GWorld->GetWorldInfo()->ControllerList; C != NULL; C = C->NextController)
		{
			APlayerController* PC = C->GetAPlayerController();
			if (PC != NULL)
			{
				PC->eventKismet_ClientStopSound(PlaySound, PC, FadeOutTime);
			}
		}
	}
	else
	{
		// stop the sound cue on all targets specified
		for (INT VarIdx = 0; VarIdx < Targets.Num(); VarIdx++)
		{
			AActor *Target = Cast<AActor>(Targets(VarIdx));
			if (Target != NULL)
			{
				for (AController* C = GWorld->GetWorldInfo()->ControllerList; C != NULL; C = C->NextController)
				{
					APlayerController* PC = C->GetAPlayerController();
					if (PC != NULL)
					{
						PC->eventKismet_ClientStopSound(PlaySound, Target, FadeOutTime);
					}
				}
			}
		}
	}
}

#if UE3_RETAIL_NATIVE_LOOKUP
void USeqAct_PlaySound::BuildSoundTargets(const TArray<UObject**>& LinkedObjects, TArray<UObject*>& SoundTargets)
{
	CollectSoundTargets(LinkedObjects, SoundTargets);
}

void USeqAct_PlaySound::StopSoundOnTargets(const TArray<UObject*>& SoundTargets, UBOOL bHasTargets)
{
	StopSoundTargets(SoundTargets, bHasTargets, PlaySound, FadeOutTime);
}
#endif

/* epic ===============================================
* ::Activated
*
* Plays the given soundcue on all attached actors.
*
* =====================================================
*/
void USeqAct_PlaySound::Activated()
{
#if UE3_RETAIL_NATIVE_LOOKUP
	bStopped = FALSE;
	if (PlaySound)
	{
		TArray<UObject**> LinkedObjects;
		TArray<UObject*> SoundTargets;
		GetObjectVars(LinkedObjects, TEXT("Target"));
		BuildSoundTargets(LinkedObjects, SoundTargets);
		const UBOOL bHasTargets = LinkedObjects.Num() != 0;

		if (InputLinks(0).bHasImpulse)
		{
			PlaySoundOnTargets(SoundTargets, bHasTargets);
			BeginSoundDuration();
		}
		else if (InputLinks(1).bHasImpulse)
		{
			StopSoundOnTargets(SoundTargets, bHasTargets);
		}
	}
#else
	USequenceOp::Activated(); // Required for triggering Kismet visual debugger breakpoints

	bStopped = FALSE;
	bDelayReached = FALSE;
	if (PlaySound != NULL)
	{
		// now that we have the targets, determine which input has the impulse
		if (InputLinks(0).bHasImpulse)
		{
			// no delay, go ahead and play the sound
			if (appIsNearlyZero(ExtraDelay))
			{
				ActivateSound();
			}

			// figure out the Latent duration
			USoundNodeWave *wave = FindFirstWaveNode( PlaySound->FirstNode );
			if (wave != NULL)
			{
				SoundDuration = ( wave->Duration + ExtraDelay ) * GWorld->GetWorldInfo()->TimeDilation;
			}
			else
			{
				SoundDuration = 0.0f;
			}
			KISMET_LOG(TEXT("-> sound duration: %2.1f"),SoundDuration);

			// Set this to false now, so UpdateOp doesn't call Activated again straight away.
			InputLinks(0).bHasImpulse = FALSE;
		}
		else if (InputLinks(1).bHasImpulse)
		{
			Stop();
		}
	}
#endif

	// activate the base output
	OutputLinks(0).ActivateOutputLink();
}

/** stops the sound on all targets */
void USeqAct_PlaySound::Stop()
{
	TArray<UObject**> ObjVars;
	TArray<UObject*> Targets;
	GetObjectVars(ObjVars,TEXT("Target"));
	CollectSoundTargets(ObjVars, Targets);
	StopSoundTargets(Targets, ObjVars.Num() != 0, PlaySound, FadeOutTime);
	SoundDuration = 0.f;
	InputLinks(1).bHasImpulse = FALSE;
	bStopped = TRUE;
#if !UE3_RETAIL_NATIVE_LOOKUP
	bDelayReached = FALSE;
#endif
}

UBOOL USeqAct_PlaySound::UpdateOp(FLOAT DeltaTime)
{
	// catch another attempt to play the sound again
	if (InputLinks(0).bHasImpulse)
	{
		Activated();
	}
	else if (InputLinks(1).bHasImpulse)
	{
		Stop();
	}
	else
	{
		SoundDuration -= DeltaTime;

#if !UE3_RETAIL_NATIVE_LOOKUP
		// check to see if we have a delayed sound to play
		USoundNodeWave* Wave = FindFirstWaveNode(PlaySound->FirstNode);
		if (Wave && !bStopped && !appIsNearlyZero(ExtraDelay) && !bDelayReached)
		{
			if ((Wave->Duration * GWorld->GetWorldInfo()->TimeDilation) >= SoundDuration)
			{
				bDelayReached = TRUE;
				ActivateSound();
			}
		}
		
		if (BeforeEndTime >=0 && SoundDuration <= BeforeEndTime && SoundDuration + DeltaTime > BeforeEndTime && OutputLinks.Num() >= 4)
		{
			OutputLinks(3).ActivateOutputLink();
		}
#endif
	}
	// no more duration, sound finished
	return (SoundDuration <= 0.f);
}

void USeqAct_PlaySound::DeActivated()
{
	INT LinkIndex = bStopped ? 2 : 1;
	if( LinkIndex < OutputLinks.Num() )
	{
		// activate the appropriate output link
		OutputLinks(LinkIndex).ActivateOutputLink();
	}
}

#if UE3_RETAIL_NATIVE_LOOKUP
void USeqAct_PlaySound::PlaySoundOnTargets(const TArray<UObject*>& Targets, UBOOL bHasTargets)
{
#else
void USeqAct_PlaySound::ActivateSound()
{
	TArray<UObject**> ObjVars;
	TArray<UObject*> Targets;
	GetObjectVars(ObjVars,TEXT("Target"));
	CollectSoundTargets(ObjVars, Targets);
	const UBOOL bHasTargets = ObjVars.Num() != 0;
#endif

	if (!bHasTargets)
	{
		// play the sound cue on each player
		for (AController* C = GWorld->GetWorldInfo()->ControllerList; C != NULL; C = C->NextController)
		{
			APlayerController* PC = C->GetAPlayerController();
			if (PC != NULL)
			{
				KISMET_LOG(TEXT("- playing sound %s on target %s"), *PlaySound->GetName(), *PC->GetName());
				PC->eventKismet_ClientPlaySound(PlaySound, PC, VolumeMultiplier, PitchMultiplier, FadeInTime, bSuppressSubtitles, TRUE);
			}
		}
	}
	else
	{
		// play the sound cue on all targets specified
		for (INT VarIdx = 0; VarIdx < Targets.Num(); VarIdx++)
		{
			AActor* Target = Cast<AActor>(Targets(VarIdx));
			if (Target != NULL)
			{
				KISMET_LOG(TEXT("- playing sound %s on target %s"),*PlaySound->GetName(),*Target->GetName());

				for (AController* C = GWorld->GetWorldInfo()->ControllerList; C != NULL; C = C->NextController)
				{
					APlayerController* PC = C->GetAPlayerController();
					if (PC != NULL)
					{
						PC->eventKismet_ClientPlaySound(PlaySound, Target, VolumeMultiplier, PitchMultiplier, FadeInTime, bSuppressSubtitles, FALSE);
					}
				}
			}
		}
	}
}

#if !UE3_RETAIL_NATIVE_LOOKUP
void USeqAct_PlaySound::CleanUp()
{
	Super::CleanUp();

	if (bActive)
	{
		Stop();
	}
}
#endif
