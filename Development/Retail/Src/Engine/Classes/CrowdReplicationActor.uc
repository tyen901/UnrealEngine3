class CrowdReplicationActor extends Actor
	native
	nativereplication
	hidecategories(Navigation);

var repnotify SeqAct_CrowdSpawner Spawner;
var repnotify bool bSpawningActive;
var repnotify int DestroyAllCount;

replication
{
	if (Role == ROLE_Authority)
		Spawner, bSpawningActive, DestroyAllCount;
}

simulated event ReplicatedEvent(name VarName)
{
	if (VarName == 'Spawner' || VarName == 'bSpawningActive')
	{
		if (Spawner != None)
		{
			Spawner.bSpawningActive = bSpawningActive;
		}
	}
	else if (VarName == 'DestroyAllCount')
	{
		Spawner.KillAgents();
		Spawner.bSpawningActive = false;
	}
	else
	{
		Super.ReplicatedEvent(VarName);
	}
}

simulated event Tick(float DeltaTime)
{
	Super.Tick(DeltaTime);
	if (Role < ROLE_Authority && Spawner != None && Spawner.bSpawningActive)
	{
		Spawner.UpdateSpawning(DeltaTime);
	}
}

defaultproperties
{
	bAlwaysRelevant=true
	bReplicateMovement=false
	bSkipActorPropertyReplication=true
	bOnlyDirtyReplication=true
	RemoteRole=ROLE_SimulatedProxy
	NetUpdateFrequency=1
	NetPriority=2.7
}
