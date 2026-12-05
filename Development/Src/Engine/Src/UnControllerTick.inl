/* Controller Tick
Controllers are never animated, and do not look for an owner to be ticked before them
Non-player controllers don't support being an autonomous proxy
*/
UBOOL AController::Tick( FLOAT DeltaSeconds, ELevelTick TickType )
{
	bTicked = GWorld->Ticked;

	if (TickType == LEVELTICK_ViewportsOnly)
	{
		return TRUE;
	}

	if( Role>=ROLE_SimulatedProxy )
	{
		TickAuthoritative(DeltaSeconds);
	}
	
	// Update eyeheight and send visibility updates
	// with PVS, monsters look for other monsters, rather than sending msgs

	if( Role==ROLE_Authority && TickType==LEVELTICK_All )
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		TickPlayerVisibility(DeltaSeconds);
#else
		if( SightCounter < 0.0f )
		{
			if( IsProbing(NAME_EnemyNotVisible) )
			{
				CheckEnemyVisible();
			}
			SightCounter += 0.75f * SightCounterInterval + 0.5f * SightCounterInterval * appSRand();
		}

		SightCounter = SightCounter - DeltaSeconds;
		// for best performance, players show themselves to players and non-players (e.g. monsters),
		// and monsters show themselves to players
		// but monsters don't show themselves to each other
		// also

		if( Pawn && !Pawn->bHidden && !Pawn->bAmbientCreature )
		{
			ShowSelf();
		}
#endif
	}

	if ( Pawn != NULL )
	{
		UpdatePawnRotation();
	}
	return TRUE;
}

#if UE3_RETAIL_NATIVE_LOOKUP
void AController::TickPlayerVisibility(FLOAT DeltaSeconds)
{
	if (SightCounter < 0.f)
	{
		if (IsProbing(NAME_EnemyNotVisible))
		{
			CheckEnemyVisible();
		}
		const FLOAT VisibilityJitter = 0.10f;
		const FLOAT MinimumVisibilityInterval = 0.15f;
		SightCounter += VisibilityJitter * appSRand();
		SightCounter += MinimumVisibilityInterval;
	}
	SightCounter -= DeltaSeconds;
	if (Pawn != NULL && !Pawn->bHidden && !Pawn->bAmbientCreature)
	{
		ShowSelf();
	}
}

#if PLATFORM_32BITS
static_assert(offsetof(APlayerController, SightCounter) == 0x290);
static_assert(offsetof(APlayerController, TargetViewRotation) == 0x31c);
static_assert(offsetof(APlayerController, ServerTimeStamp) == 0x360);
static_assert(offsetof(APlayerController, PendingAdjustment) == 0x388);
static_assert(offsetof(APlayerController, PlayerInput) == 0x420);
static_assert(offsetof(APlayerController, Interactions) == 0x448);
static_assert(offsetof(APawn, Controller) == 0x1cc);
static_assert(offsetof(APawn, BaseEyeHeight) == 0x298);
#endif

UBOOL APlayerController::Tick(FLOAT DeltaSeconds, ELevelTick TickType)
{
	bTicked = GWorld->Ticked;
	GetViewTarget();

	if (RemoteRole == ROLE_AutonomousProxy && !IsLocalPlayerController())
	{
		if (PlayerReplicationInfo != NULL)
		{
			const AWorldInfo* Info = GWorld->GetWorldInfo();
			AGameInfo* Game = Info->Game;
			const UBOOL bCanIdleKick =
				(Pawn == NULL || (Game != NULL && Game->bKickLiveIdlers && Pawn->Physics == PHYS_Walking))
				&& bShortConnectTimeOut
				&& (!PlayerReplicationInfo->bOnlySpectator || ViewTarget == this)
				&& !PlayerReplicationInfo->bOutOfLives
				&& Info->Pauser == NULL
				&& (Game == NULL || (!Game->bWaitingToStartMatch && !Game->bGameEnded && Game->NumPlayers >= 2))
				&& !PlayerReplicationInfo->bAdmin;
			if (!bCanIdleKick)
			{
				LastActiveTime = GWorld->GetTimeSeconds();
			}
			else if (Game->MaxIdleTime > 0.f
				&& GWorld->GetTimeSeconds() - LastActiveTime > Game->MaxIdleTime - 10.f)
			{
				if (GWorld->GetTimeSeconds() - LastActiveTime > Game->MaxIdleTime)
				{
					Game->eventKickIdler(this);
					LastActiveTime = GWorld->GetTimeSeconds() - GWorld->GetGameInfo()->MaxIdleTime + 3.f;
				}
				else
				{
					eventKickWarning();
				}
			}
		}

		if (Pawn != NULL && !Pawn->bDeleteMe && Pawn->Physics != PHYS_None && Pawn->Physics != PHYS_RigidBody
			&& GWorld->GetTimeSeconds() - ServerTimeStamp > Max<FLOAT>(DeltaSeconds + 0.06f, UCONST_MAXCLIENTUPDATEINTERVAL)
			&& ServerTimeStamp != 0.f)
		{
			if (!Pawn->Velocity.IsZero())
			{
				Pawn->performPhysics(GWorld->GetTimeSeconds() - ServerTimeStamp);
			}
			ServerTimeStamp = GWorld->GetTimeSeconds();
			TimeMargin = 0.f;
			MaxTimeMargin = static_cast<AGameInfo*>(AGameInfo::StaticClass()->GetDefaultActor())->MaxTimeMargin;
		}

		if (ViewTarget != Pawn && ViewTarget != NULL)
		{
			if (APawn* TargetPawn = ViewTarget->GetAPawn())
			{
				AController* Controller = TargetPawn->Controller;
				TargetViewRotation = Controller != NULL && Controller->GetAPlayerController() != NULL
					? Controller->Rotation : TargetPawn->Rotation;
				TargetEyeHeight = TargetPawn->BaseEyeHeight;
			}
		}

		ProcessState(DeltaSeconds);
		UpdateTimers(DeltaSeconds);
		if (PendingAdjustment.TimeStamp > 0.f)
		{
			eventSendClientAdjustment();
		}
	}
	else if (Role >= ROLE_SimulatedProxy)
	{
		if (PlayerInput == NULL)
		{
			eventInitInputSystem();
		}

		for (INT Index = 0; Index < Interactions.Num(); ++Index)
		{
			if (UInteraction* Interaction = Interactions(Index))
			{
				Interaction->Tick(DeltaSeconds);
			}
		}
		if (PlayerInput != NULL && IsProbing(NAME_PlayerTick))
		{
			eventPlayerTick(DeltaSeconds);
		}
		for (INT Index = 0; Index < Interactions.Num(); ++Index)
		{
			if (UInteraction* Interaction = Interactions(Index))
			{
				Interaction->Tick(-1.f);
			}
		}

		ProcessState(DeltaSeconds);
		UpdateTimers(DeltaSeconds);
		if (bDeleteMe)
		{
			return TRUE;
		}
		if (Physics != PHYS_None && Role != ROLE_AutonomousProxy)
		{
			performPhysics(DeltaSeconds);
		}
		if (ViewTarget != Pawn && ViewTarget != NULL)
		{
			if (APawn* TargetPawn = ViewTarget->GetAPawn())
			{
				SmoothTargetViewRotation(TargetPawn, DeltaSeconds);
			}
		}
	}

	if (Role == ROLE_Authority && TickType == LEVELTICK_All)
	{
		if (SightCounter < 0.f)
		{
			SightCounter += 0.2f;
		}
		SightCounter -= DeltaSeconds;
		if (Pawn != NULL && !Pawn->bHidden)
		{
			ShowSelf();
		}
	}
	return TRUE;
}
#endif
