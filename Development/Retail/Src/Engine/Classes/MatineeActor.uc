class MatineeActor extends Actor
	native
	nativereplication
	notplaceable
	hidecategories(Navigation);

var const SeqAct_Interp InterpAction;
var bool bIsPlaying;
var bool bReversePlayback;
var bool bPaused;
var float PlayRate;
var float Position;

replication
{
	if(bNetInitial && int(Role) == int(ROLE_Authority))
		InterpAction;

	if(bNetDirty && int(Role) == int(ROLE_Authority))
		PlayRate, Position,
		bIsPlaying, bPaused,
		bReversePlayback;
}

event Update()
{
	bIsPlaying = InterpAction.bIsPlaying;
	bReversePlayback = InterpAction.bReversePlayback;
	bPaused = InterpAction.bPaused;
	PlayRate = InterpAction.PlayRate;
	Position = InterpAction.Position;
	bForceNetUpdate = true;
}

defaultproperties
{
	PlayRate=1.0000000
	Position=-1.0000000
	bAlwaysRelevant=true
	bReplicateMovement=false
	bSkipActorPropertyReplication=true
	bOnlyDirtyReplication=true
	begin object name="Sprite" class=Engine.SpriteComponent
		HiddenGame=true
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
	end object
	Components(0)=Sprite
	RemoteRole=ROLE_SimulatedProxy
	NetUpdateFrequency=1.0000000
	NetPriority=2.7000000
}
