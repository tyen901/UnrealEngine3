/*-----------------------------------------------------------------------------
	Helper classes.
-----------------------------------------------------------------------------*/

FNetViewer::FNetViewer(UNetConnection* InConnection, FLOAT DeltaSeconds)
	: InViewer(InConnection->Actor), Viewer(InConnection->Viewer)
{
	// Get viewer coordinates.
	ViewLocation = Viewer->Location;
	FRotator ViewRotation = InViewer->Rotation;
	InViewer->eventGetPlayerViewPoint(ViewLocation, ViewRotation);
	ViewDir = ViewRotation.Vector();

	// Compute ahead-vectors for prediction.
	FVector Ahead = FVector(0,0,0);
	if (InConnection->TickCount & 1)
	{
		FLOAT PredictSeconds = (InConnection->TickCount & 2) ? 0.4f : 0.9f;
		Ahead = PredictSeconds * Viewer->Velocity;
		if( Viewer->Base )
		{
			Ahead += PredictSeconds * Viewer->Base->Velocity;
		}
		if (!Ahead.IsZero())
		{
			FCheckResult Hit(1.0f);
			Hit.Location = ViewLocation + Ahead;
			GWorld->BSPLineCheck(Hit, NULL, Hit.Location, ViewLocation, FVector(0,0,0), TRACE_Visible);
			ViewLocation = Hit.Location;
		}
	}
}

//
// Priority sortable list.
//
struct FActorPriority
{
	INT			    Priority;	// Update priority, higher = more important.
	AActor*			Actor;		// Actor.
	UActorChannel*	Channel;	// Actor channel.
	FActorPriority()
	{}
	FActorPriority(UNetConnection* InConnection, UActorChannel* InChannel, AActor* InActor, const TArray<FNetViewer>& Viewers, UBOOL bLowBandwidth)
		: Actor(InActor), Channel(InChannel)
	{	
		FLOAT Time  = Channel ? (InConnection->Driver->Time - Channel->LastUpdateTime) : InConnection->Driver->SpawnPrioritySeconds;
		// take the highest priority of the viewers on this connection
		Priority = 0;
		for (INT i = 0; i < Viewers.Num(); i++)
		{
			Priority = Max<INT>(Priority, appRound(65536.0f * Actor->GetNetPriority(Viewers(i).ViewLocation, Viewers(i).ViewDir, Viewers(i).InViewer, InChannel, Time, bLowBandwidth)));
		}
	}
};

IMPLEMENT_COMPARE_POINTER( FActorPriority, UnLevTic, { return B->Priority - A->Priority; } )

/**
 * Process as many clients as allowed given Engine.NetClientTicksPerSecond, first building a list of actors to consider for relevancy checking,
 * and then attempting to replicate each actor for each connection that it is relevant to until the connection becomes saturated.
 *
 * NetClientTicksPerSecond is used to throttle how many clients are updated each frame, hoping to avoid saturating the server's upstream bandwidth, although
 * the current solution is far from optimal.  Ideally the throttling could be based upon the server connection becoming saturated, at which point each
 * connection is reduced to priority only updates, and spread out amongst several ticks.  Also might want to investigate eliminating the redundant consider/relevancy
 * checks for Actors that were successfully replicated for some channels but not all, since that would make a decent CPU optimization.
 */
INT UWorld::ServerTickClients( FLOAT DeltaSeconds )
{

	if ( NetDriver->ClientConnections.Num() == 0 )
		return 0;

	INT Updated=0;

	INT NumClientsToTick = NetDriver->ClientConnections.Num();
	// by default only throttle update for listen servers unless specified on the commandline
	static UBOOL bForceClientTickingThrottle = ParseParam(appCmdLine(),TEXT("limitclientticks"));
	if (bForceClientTickingThrottle || GWorld->GetWorldInfo()->NetMode == NM_ListenServer)
	{
		// determine how many clients to tick this frame based on GEngine->NetTickRate (always tick at least one client), double for lan play
		static FLOAT DeltaTimeOverflow = 0.f;
		// updates are doubled for lan play
		static UBOOL LanPlay = ParseParam(appCmdLine(),TEXT("lanplay"));
		//@todo - ideally we wouldn't want to tick more clients with a higher deltatime as that's not going to be good for performance and probably saturate bandwidth in hitchy situations, maybe 
		// come up with a solution that is greedier with higher framerates, but still won't risk saturating server upstream bandwidth
		FLOAT ClientUpdatesThisFrame = GEngine->NetClientTicksPerSecond * (DeltaSeconds + DeltaTimeOverflow) * (LanPlay ? 2.f : 1.f);
		NumClientsToTick = Min<INT>(NumClientsToTick,appTrunc(ClientUpdatesThisFrame));
		//debugf(TEXT("%2.3f: Ticking %d clients this frame, %2.3f/%2.4f"),GWorld->GetTimeSeconds(),NumClientsToTick,DeltaSeconds,ClientUpdatesThisFrame);
		if (NumClientsToTick == 0)
		{
			// if no clients are ticked this frame accumulate the time elapsed for the next frame
			DeltaTimeOverflow += DeltaSeconds;
			return 0;
		}
		DeltaTimeOverflow = 0.f;
	}

	INT NetRelevantActorCount = FActorIteratorBase::GetNetRelevantActorCount() + 2;

	FMemMark Mark(GMainThreadMemStack);
	// initialize connections
	UBOOL bFoundReadyConnection = FALSE; // whether we have at least one connection ready for property replication
	for( INT ConnIdx = 0; ConnIdx < NetDriver->ClientConnections.Num(); ConnIdx++ )
	{
		UNetConnection* Connection = NetDriver->ClientConnections(ConnIdx);
		check(Connection);
		check(Connection->State == USOCK_Pending || Connection->State == USOCK_Open || Connection->State == USOCK_Closed);
		checkSlow(Connection->GetUChildConnection() == NULL);

		// Handle not ready channels.
		//@note: we cannot add Connection->IsNetReady(0) here to check for saturation, as if that's the case we still want to figure out the list of relevant actors
		//			to reset their NetUpdateTime so that they will get sent as soon as the connection is no longer saturated
		if (Connection->Actor != NULL && Connection->State == USOCK_Open && (Connection->Driver->Time - Connection->LastReceiveTime < 1.5f))
		{
			bFoundReadyConnection = TRUE;
			Connection->Viewer = Connection->Actor->GetViewTarget();
			//@todo - eliminate this mallocs if the connection isn't going to actually be updated this frame (currently needed to verify owner relevancy below)
			Connection->OwnedConsiderList = new(GMainThreadMemStack,NetRelevantActorCount)AActor*;
			Connection->OwnedConsiderListSize = 0;

			for (INT ChildIdx = 0; ChildIdx < Connection->Children.Num(); ChildIdx++)
			{
				UNetConnection *Child = Connection->Children(ChildIdx);
				if (Child->Actor != NULL)
				{
					Child->Viewer = Child->Actor->GetViewTarget();
					Child->OwnedConsiderList = new(GMainThreadMemStack, NetRelevantActorCount) AActor*;
					Child->OwnedConsiderListSize = 0;
				}
				else
				{
					Child->Viewer = NULL;
				}
			}
		}
		else
		{
			Connection->Viewer = NULL;
			for (INT ChildIdx = 0; ChildIdx < Connection->Children.Num(); ChildIdx++)
			{
				Connection->Children(ChildIdx)->Viewer = NULL;
			}
		}
	}

	// early out if no connections are ready to receive data
	if (!bFoundReadyConnection)
	{
		return 0;
	}

	// make list of actors to consider to relevancy checking and replication
	AActor **ConsiderList = new(GMainThreadMemStack,NetRelevantActorCount)AActor*;
	INT ConsiderListSize = 0;

	// Add WorldInfo to consider list
	AWorldInfo* WorldInfo = GetWorldInfo();
	if (WorldInfo->RemoteRole != ROLE_None)
	{
		ConsiderList[0] = WorldInfo;
		ConsiderListSize++;
	}

	UBOOL bCPUSaturated		= FALSE;
	FLOAT ServerTickTime	= GEngine->GetMaxTickRate( DeltaSeconds );
	if ( ServerTickTime == 0.f )
	{
		ServerTickTime = DeltaSeconds;
	}
	else
	{
		ServerTickTime	= 1.f/ServerTickTime;
		bCPUSaturated	= DeltaSeconds > 1.2f * ServerTickTime;
	}

	//debugf(NAME_DevNetTraffic, TEXT("UWorld::ServerTickClients, Building ConsiderList %4.2f"), GWorld->GetTimeSeconds());

	for( FNetRelevantActorIterator It; It; ++It )
	{
		AActor* Actor = *It;
		if( (Actor->RemoteRole!=ROLE_None) && (Actor->bPendingNetUpdate || Actor->bForceNetUpdate || WorldInfo->TimeSeconds > Actor->NetUpdateTime) ) 
		{
			// if this actor isn't being considered due to a previous ServerTickClients() call where not all clients were able to replicate the actor
			if (!Actor->bPendingNetUpdate)
			{
				//debugf(NAME_DevNetTraffic, TEXT("actor %s requesting new net update, forced? %s, time: %2.3f"),*Actor->GetName(), Actor->bForceNetUpdate?TEXT("TRUE"):TEXT("FALSE"),WorldInfo->TimeSeconds);
				// then set the next update time
				Actor->NetUpdateTime = WorldInfo->TimeSeconds + appSRand() * ServerTickTime + 1.f/Actor->NetUpdateFrequency; // FIXME - cache 1/netupdatefreq
				// and mark when the actor first requested an update
				//@note: using NetDriver->Time because it's compared against UActorChannel.LastUpdateTime which also uses that value
				Actor->LastNetUpdateTime = NetDriver->Time;
			}
			/*
			else
			{
				debugf(TEXT("actor %s still pending update, time since update request: %2.3f"),*Actor->GetName(),WorldInfo->TimeSeconds-Actor->LastNetUpdateTime);
			}
			*/
			// clear the forced update flag
			Actor->bForceNetUpdate = FALSE;
			// and clear the pending update flag assuming all clients will be able to consider it
			Actor->bPendingNetUpdate = FALSE;
		
			// if this actor is always relevant, or relevant to any client
			if ( Actor->bAlwaysRelevant || !Actor->bOnlyRelevantToOwner ) 
			{
				// add it to the list to consider below
				ConsiderList[ConsiderListSize] = Actor;
				ConsiderListSize++;
			}
			else
			{
				AActor* ActorOwner = Actor->Owner;
				if ( !ActorOwner && (Actor->GetAPlayerController() || Actor->GetAPawn()) ) 
				{
					ActorOwner = Actor;
				}
				if ( ActorOwner )
				{
					// iterate through each connection (and child connections) looking for an owner for this actor
					for ( INT ConnIdx = 0; ConnIdx < NetDriver->ClientConnections.Num(); ConnIdx++ )
					{
						UNetConnection* ClientConnection = NetDriver->ClientConnections(ConnIdx);
						UNetConnection* Connection = ClientConnection;
						INT ChildIndex = 0;
						UBOOL bCloseChannel = TRUE;
						while (Connection != NULL)
						{
							if (Connection->Viewer != NULL)
							{
								if (ActorOwner == Connection->Actor || ActorOwner == Connection->Actor->Pawn || Connection->Viewer->IsRelevancyOwnerFor(Actor, ActorOwner, Connection->Actor))
								{
									Connection->OwnedConsiderList[Connection->OwnedConsiderListSize] = Actor;
									Connection->OwnedConsiderListSize++;
									bCloseChannel = FALSE;
								}
							}
							else
							{
								// don't ever close the channel if one or more child connections don't have a Viewer to check relevancy with
								bCloseChannel = FALSE;
							}
							// iterate to the next child connection if available
							Connection = (ChildIndex < ClientConnection->Children.Num()) ? ClientConnection->Children(ChildIndex++) : NULL;
						}
						// if it's not being considered, but there is an open channel for this actor already, close it
						if (bCloseChannel)
						{
							UActorChannel* Channel = ClientConnection->ActorChannels.FindRef(Actor);
							if (Channel != NULL && NetDriver->Time - Channel->RelevantTime >= NetDriver->RelevantTimeout)
							{
								Channel->Close();
							}
						}
					}
				}
			}
		}
		/*
		else
		{
			if( Actor->GetAPawn() && (Actor->RemoteRole!=ROLE_None) && (GWorld->GetTimeSeconds() <= Actor->NetUpdateTime) ) 
			{
				debugfSuppressed(NAME_DevNetTraffic, TEXT("%s skipped in considerlist because of NetUpdateTime %f"), *Actor->GetName(), (GWorld->GetTimeSeconds() - Actor->NetUpdateTime) );
			}
		}
		*/
	}

	for( INT i=0; i < NetDriver->ClientConnections.Num(); i++ )
	{
		UNetConnection* Connection = NetDriver->ClientConnections(i);

		// if this client shouldn't be ticked this frame
		if (i >= NumClientsToTick)
		{
			//debugf(TEXT("skipping update to %s"),*Connection->GetName());
			// then mark each considered actor as bPendingNetUpdate so that they will be considered again the next frame when the connection is actually ticked
			for (INT ConsiderIdx = 0; ConsiderIdx < ConsiderListSize; ConsiderIdx++)
			{
				AActor *Actor = ConsiderList[ConsiderIdx];
				// if the actor hasn't already been flagged by another connection,
				if (Actor != NULL && !Actor->bPendingNetUpdate)
				{
					// find the channel
					UActorChannel *Channel = Connection->ActorChannels.FindRef(Actor);
					// and if the channel last update time doesn't match the last net update time for the actor
					if (Channel != NULL && Channel->LastUpdateTime < Actor->LastNetUpdateTime)
					{
						//debugf(TEXT("flagging %s for a future update"),*Actor->GetName());
						// flag it for a pending update
						Actor->bPendingNetUpdate = TRUE;
					}
				}
			}
			// clear the time sensitive flag to avoid sending an extra packet to this connection
			Connection->TimeSensitive = FALSE;
		}
		else if (Connection->Viewer)
		{
			// send ClientAdjustment if necessary
			// we do this here so that we send a maximum of one per packet to that client; there is no value in stacking additional corrections
			if (Connection->Actor->PendingAdjustment.TimeStamp > 0.0f)
			{
				Connection->Actor->eventSendClientAdjustment();
			}
			for (INT j = 0; j < Connection->Children.Num(); j++)
			{
				if (Connection->Children(j)->Actor != NULL && Connection->Children(j)->Actor->PendingAdjustment.TimeStamp > 0.0f)
				{
					Connection->Children(j)->Actor->eventSendClientAdjustment();
				}
			}

			// Get list of visible/relevant actors.
			FLOAT PruneActors = 0.f;
			CLOCK_CYCLES(PruneActors);
			FMemMark RelevantActorMark(GMainThreadMemStack);
			NetTag++;
			Connection->TickCount++;

			// Set up to skip all sent temporary actors.
			INT j;
			for( j=0; j<Connection->SentTemporaries.Num(); j++ )
			{
				Connection->SentTemporaries(j)->NetTag = NetTag;
			}

			// set the replication viewers to the current connection (and children) so that actors can determine who is currently being considered for relevancy checks
			TArray<FNetViewer>& ConnectionViewers = WorldInfo->ReplicationViewers;
			ConnectionViewers.Reset();
			new(ConnectionViewers) FNetViewer(Connection, DeltaSeconds);
			for (j = 0; j < Connection->Children.Num(); j++)
			{
				if (Connection->Children(j)->Viewer != NULL)
				{
					new(ConnectionViewers) FNetViewer(Connection->Children(j), DeltaSeconds);
				}
			}

			// Make list of all actors to consider.
			INT					ConsiderCount	= 0;
			INT					NetRelevantCount = FActorIteratorBase::GetNetRelevantActorCount();
			FActorPriority* PriorityList = new(GMainThreadMemStack,NetRelevantCount+2)FActorPriority;
			FActorPriority** PriorityActors = new(GMainThreadMemStack,NetRelevantCount+2)FActorPriority*;

			// determine whether we should priority sort the list of relevant actors based on the saturation/bandwidth of the current connection
			//@note - if the server is currently CPU saturated then do not sort until framerate improves
			UBOOL bLowNetBandwidth = !bCPUSaturated && (Connection->CurrentNetSpeed/FLOAT(WorldInfo->Game->NumPlayers + GWorld->GetGameInfo()->NumBots) < 500.f );
			for (j = 0; j < ConnectionViewers.Num(); j++)
			{
				ConnectionViewers(j).InViewer->bWasSaturated = ConnectionViewers(j).InViewer->bWasSaturated && bLowNetBandwidth;
			}

			for( j=0; j<ConsiderListSize; j++ )
			{
				AActor* Actor = ConsiderList[j];
				if( Actor->NetTag!=NetTag )
				{
					//debugf(NAME_DevNetTraffic, TEXT("Consider %s alwaysrelevant %d frequency %f "),*Actor->GetName(), Actor->bAlwaysRelevant, Actor->NetUpdateFrequency);
					UActorChannel* Channel = Connection->ActorChannels.FindRef(Actor);
					if( Actor->bOnlyDirtyReplication 
					&&	Channel 
					&&	!Channel->ActorDirty 
					&&	Channel->Recent.Num() 
					&&	Channel->Dirty.Num() == 0 
					)
					{
						Channel->RelevantTime = NetDriver->Time;
					}
					else
					{
						Actor->NetTag                 = NetTag;
						PriorityList  [ConsiderCount] = FActorPriority(Connection, Channel, Actor, ConnectionViewers, bLowNetBandwidth);
						PriorityActors[ConsiderCount] = PriorityList + ConsiderCount;
						ConsiderCount++;
					}
				}
			}

			UNetConnection* NextConnection = Connection;
			INT ChildIndex = 0;
			while (NextConnection != NULL)
			{
				for (INT j = 0; j < NextConnection->OwnedConsiderListSize; j++)
				{
					AActor* Actor = NextConnection->OwnedConsiderList[j];
					//debugf(NAME_DevNetTraffic, TEXT("Consider owned %s always relevant %d frequency %f  "),*Actor->GetName(), Actor->bAlwaysRelevant,Actor->NetUpdateFrequency);
					if (Actor->NetTag != NetTag)
					{
						UActorChannel* Channel = Connection->ActorChannels.FindRef(Actor);
						if( Actor->bOnlyDirtyReplication
						&&	Channel
						&&	!Channel->ActorDirty
						&&	Channel->Recent.Num()
						&&	Channel->Dirty.Num() == 0 )
						{
							Channel->RelevantTime = NetDriver->Time;
						}
						else
						{
							Actor->NetTag                 = NetTag;
							PriorityList  [ConsiderCount] = FActorPriority(NextConnection, Channel, Actor, ConnectionViewers, bLowNetBandwidth);
							PriorityActors[ConsiderCount] = PriorityList + ConsiderCount;
							ConsiderCount++;
						}
					}
				}
				NextConnection->OwnedConsiderList = NULL;
				NextConnection->OwnedConsiderListSize = 0;

				NextConnection = (ChildIndex < Connection->Children.Num()) ? Connection->Children(ChildIndex++) : NULL;
			}

			FLOAT RelevantTime = 0.f;

			// Sort by priority
			Sort<USE_COMPARE_POINTER(FActorPriority,UnLevTic)>( PriorityActors, ConsiderCount );

			// Update all relevant actors in sorted order.
			UBOOL bNewSaturated = !Connection->IsNetReady(0);
			if (bNewSaturated)
			{
				j = 0;
			}
			else
			{
				//debugf(TEXT("START"));
				for (j = 0; j < ConsiderCount; j++)
				{
					UActorChannel* Channel     = PriorityActors[j]->Channel;
					//debugf(NAME_DevNetTraffic, TEXT(" Maybe Replicate %s"),*PriorityActors[j]->Actor->GetName());
					if ( !Channel || Channel->Actor ) //make sure didn't just close this channel
					{
						AActor*        Actor       = PriorityActors[j]->Actor;
						UBOOL          bIsRelevant = FALSE;

						// only check visibility on already visible actors every 1.0 + 0.5R seconds
						// bTearOff actors should never be checked
						if ( !Actor->bTearOff && (!Channel || NetDriver->Time-Channel->RelevantTime>1.f) )
						{
							for (INT k = 0; k < ConnectionViewers.Num(); k++)
							{
								if (Actor->IsNetRelevantFor(ConnectionViewers(k).InViewer, ConnectionViewers(k).Viewer, ConnectionViewers(k).ViewLocation))
								{
									bIsRelevant = TRUE;
									break;
								}
							}
						}
						
						// if the actor is now relevant or was recently relevant
						if( bIsRelevant || (Channel && NetDriver->Time-Channel->RelevantTime<NetDriver->RelevantTimeout) )
						{	
							// Find or create the channel for this actor.
							// we can't create the channel if the client is in a different world than we are
							// or the package map doesn't support the actor's class/archetype (or the actor itself in the case of serializable actors)
							// or it's an editor placed actor and the client hasn't initialized the level it's in
							if ( Channel == NULL && Connection->PackageMap->SupportsObject(Actor->GetClass()) &&
									Connection->PackageMap->SupportsObject((Actor->IsStatic() || Actor->bNoDelete) ? Actor : Actor->GetArchetype()) )
							{
								if (Connection->ClientWorldPackageName == GWorld->GetOutermost()->GetFName() && Connection->ClientHasInitializedLevelFor(Actor))
								{
									// Create a new channel for this actor.
									Channel = (UActorChannel*)Connection->CreateChannel( CHTYPE_Actor, 1 );
									if( Channel )
									{
										Channel->SetChannelActor( Actor );
									}
								}
								// if we couldn't replicate it for a reason that should be temporary, and this Actor is updated very infrequently, make sure we update it again soon
								else if (Actor->NetUpdateFrequency < 1.0f)
								{
									//debugf(NAME_DevNetTraffic, TEXT("Unable to replicate %s"),*Actor->GetName());
									Actor->NetUpdateTime = WorldInfo->TimeSeconds + 0.2f * appFrand();
								}
							}

							if( Channel )
							{
								// if it is relevant then mark the channel as relevant for a short amount of time
								if( bIsRelevant )
								{
									Channel->RelevantTime = NetDriver->Time + 0.5f * appSRand();
								}
								// if the channel isn't saturated
								if( Channel->IsNetReady(0) )
								{
									// replicate the actor
									//debugf(NAME_DevNetTraffic, TEXT("- Replicate %s"),*Actor->GetName());
									Channel->ReplicateActor();
									Updated++;
								}
								else
								{							
									//debugf(NAME_DevNetTraffic, TEXT("- Channel saturated, forcing pending update for %s"),*Actor->GetName());
									// otherwise force this actor to be considered in the next tick again
									Actor->bForceNetUpdate = TRUE;
								}
								// second check for channel saturation
								if (!Connection->IsNetReady(0))
								{
									bNewSaturated = TRUE;
									break;
								}
							}
						}
						// otherwise close the actor channel if it exists for this connection
						else if ( Channel != NULL )
						{
							//debugf(TEXT("- Closing channel for no longer relevant actor %s"),*Actor->GetName());
							Channel->Close();

							// streamingServer
							///////////////////Actor->Attached can be null
							// attachments may not be relevant anymore either
							for ( INT k=0; k<Actor->Attached.Num(); k++ )
							{
								if ( Actor->Attached(k) && !Actor->Attached(k)->bAlwaysRelevant 
									&& (Actor->Attached(k)->BaseSkelComponent || ((Actor == Actor->Attached(k)->Owner) && !Actor->Attached(k)->bOnlyOwnerSee)) )
								{
									UChannel *AttachedChannel = Connection->ActorChannels.FindRef(Actor->Attached(k));
									if ( AttachedChannel )
									{
										AttachedChannel->Close();
									}
								}
							}
						}
					}
				}
			}
			for (INT k = 0; k < ConnectionViewers.Num(); k++)
			{
				ConnectionViewers(k).InViewer->bWasSaturated = bNewSaturated;
			}

			// relevant actors that could not be processed this frame are marked to be considered for next frame
			for ( INT k=j; k<ConsiderCount; k++ )
			{
				AActor* Actor = PriorityActors[k]->Actor;
				UActorChannel* Channel = PriorityActors[k]->Channel;
				
				debugfSuppressed(NAME_DevNetTraffic, TEXT("Saturated. %s"), *Actor->GetName());
				if (Channel != NULL && NetDriver->Time - Channel->RelevantTime <= 1.f)
				{
					//debugf(NAME_DevNetTraffic, TEXT(" Saturated. Mark %s NetUpdateTime to be checked for next tick"), *Actor->GetName());
					Actor->bPendingNetUpdate = TRUE;
				}
				else
				{
					for (INT h = 0; h < ConnectionViewers.Num(); h++)
					{
						if (Actor->IsNetRelevantFor(ConnectionViewers(h).InViewer, ConnectionViewers(h).Viewer, ConnectionViewers(h).ViewLocation))
						{
							//debugf(NAME_DevNetTraffic, TEXT(" Saturated. Mark %s NetUpdateTime to be checked for next tick"), *Actor->GetName());
							Actor->bPendingNetUpdate = TRUE;
							if (Channel != NULL)
							{
								Channel->RelevantTime = NetDriver->Time + 0.5f * appSRand();
							}
							break;
						}
					}
				}
			}
			RelevantActorMark.Pop();
			UNCLOCK_CYCLES(RelevantTime);
			//debugf(NAME_DevNetTraffic, TEXT("Potential %04i ConsiderList %03i ConsiderCount %03i Prune=%01.4f Relevance=%01.4f"),NetRelevantCount, 
			//			ConsiderListSize, ConsiderCount, PruneActors * GSecondsPerCycle * 1000.f,RelevantTime * GSecondsPerCycle * 1000.f);
		}
	}
	// shuffle the list of connections if not all connections were ticked
	if (NumClientsToTick < NetDriver->ClientConnections.Num())
	{
		INT NumConnectionsToMove = NumClientsToTick;
		while (NumConnectionsToMove > 0)
		{
			// move all the ticked connections to the end of the list so that the other connections are considered first for the next frame
			UNetConnection *Connection = NetDriver->ClientConnections(0);
			NetDriver->ClientConnections.Remove(0,1);
			NetDriver->ClientConnections.AddItem(Connection);
			NumConnectionsToMove--;
		}
	}
	Mark.Pop();
	return Updated;
}

/*-----------------------------------------------------------------------------
	Network server tick.
-----------------------------------------------------------------------------*/

void UNetConnection::SetActorDirty(AActor* DirtyActor )
{
	if( Actor && State==USOCK_Open )
	{
		UActorChannel* Channel = ActorChannels.FindRef(DirtyActor);
		if ( Channel )
			Channel->ActorDirty = true;
	}
}

void UWorld::TickNetServer( FLOAT DeltaSeconds )
{
	// first, set which channels have dirty actors (need replication)
	AActor* WorldInfoActor = GetWorldInfo();
	if( WorldInfoActor && WorldInfoActor->bNetDirty )
	{
		for( INT j=NetDriver->ClientConnections.Num()-1; j>=0; j-- )
			NetDriver->ClientConnections(j)->SetActorDirty(WorldInfoActor);
		if (DemoRecDriver != NULL && DemoRecDriver->ClientConnections.Num() > 0)
		{
			DemoRecDriver->ClientConnections(0)->SetActorDirty(WorldInfoActor);
		}
		WorldInfoActor->bNetDirty = 0;
	}

	for( FNetRelevantActorIterator It; It; ++It )
	{
		AActor* Actor = *It;
		if( Actor && Actor->bNetDirty )
		{
			if (Actor->RemoteRole != ROLE_None)
			{
				for( INT j=NetDriver->ClientConnections.Num()-1; j>=0; j-- )
				{
					NetDriver->ClientConnections(j)->SetActorDirty(Actor);
				}
			}
			if (DemoRecDriver != NULL && (Actor->RemoteRole != ROLE_None || Actor->bForceDemoRelevant) && DemoRecDriver->ClientConnections.Num() > 0)
			{
				DemoRecDriver->ClientConnections(0)->SetActorDirty(Actor);
			}
			Actor->bNetDirty = 0;
		}
	}
	ServerTickClients( DeltaSeconds );

#if !UE3_RETAIL_TD
	// Log message.
	if( appTrunc(GWorld->GetTimeSeconds()-DeltaSeconds)!=appTrunc(GWorld->GetTimeSeconds()) )
	{
		debugf( NAME_Title, LocalizeSecure(LocalizeProgress(TEXT("RunningNet"),TEXT("Engine")), *GetWorldInfo()->Title, *URL.Map, NetDriver->ClientConnections.Num()) );
	}
#endif
}
