class Volume extends Brush
	native
	nativereplication;

var Actor AssociatedActor;
var(Location) int LocationPriority;
var(Location) const localized string LocationName;
var() bool bForcePawnWalk;
var() bool bProcessAllActors;

cpptext
{
	INT Encompasses(FVector Point);
	void SetVolumes();
	virtual void SetVolumes(const TArray<class AVolume*>& Volumes);
	virtual UBOOL ShouldTrace(UPrimitiveComponent* Primitive, AActor* SourceActor, DWORD TraceFlags);
	virtual UBOOL IsAVolume() const;
	virtual AVolume* GetAVolume();
	virtual INT* GetOptimizedRepList(BYTE* Recent, FPropertyRetirement* Retire, INT* Ptr, UPackageMap* Map, UActorChannel* Channel);

#if WITH_EDITOR
	virtual void CheckForErrors();
#endif
}

native noexport function bool Encompasses(Actor Other);

event PostBeginPlay()
{
	Super.PostBeginPlay();

	if (AssociatedActor != None)
	{
		GotoState('AssociatedTouch');
		InitialState = GetStateName();
	}
}

simulated function string GetLocationStringFor(PlayerReplicationInfo PRI)
{
	return LocationName;
}

simulated function DisplayDebug(HUD HUD, out float out_YL, out float out_YPos)
{
	Super.DisplayDebug(HUD, out_YL, out_YPos);
	HUD.Canvas.DrawText("AssociatedActor " $ AssociatedActor, false);
	out_YPos += out_YL;
	HUD.Canvas.SetPos(4, out_YPos);
}

state AssociatedTouch
{
	event Touch(Actor Other, PrimitiveComponent OtherComp, vector HitLocation, vector HitNormal)
	{
		AssociatedActor.Touch(Other, OtherComp, HitLocation, HitNormal);
	}

	event UnTouch(Actor Other)
	{
		AssociatedActor.UnTouch(Other);
	}

	event BeginState(name PreviousStateName)
	{
		local Actor A;

		foreach TouchingActors(class'Actor', A)
		{
			Touch(A, None, A.Location, vect(0,0,1));
		}
	}
}

simulated function OnToggle(SeqAct_Toggle Action)
{
	if (Action.InputLinks[0].bHasImpulse)
	{
		if (!bCollideActors)
		{
			SetCollision(true, bBlockActors);
		}
		CollisionComponent.SetBlockRigidBody(true);
	}
	else if (Action.InputLinks[1].bHasImpulse)
	{
		if (bCollideActors)
		{
			SetCollision(false, bBlockActors);
		}
		CollisionComponent.SetBlockRigidBody(false);
	}
	else if (Action.InputLinks[2].bHasImpulse)
	{
		SetCollision(!bCollideActors, bBlockActors);
		CollisionComponent.SetBlockRigidBody(!CollisionComponent.BlockRigidBody);
	}

	ForceNetRelevant();
	SetForcedInitialReplicatedProperty(Property'Engine.Actor.bCollideActors', bCollideActors == default.bCollideActors);
}

simulated event CollisionChanged()
{
	CollisionComponent.SetBlockRigidBody(bCollideActors);
}

event ProcessActorSetVolume(Actor Other);

defaultproperties
{
	Begin Object Name=BrushComponent0
		bAcceptsLights=True
		LightingChannels=(bInitialized=True,Dynamic=True)
		CollideActors=True
		BlockNonZeroExtent=True
		AlwaysLoadOnClient=True
		AlwaysLoadOnServer=True
	End Object

	bSkipActorPropertyReplication=True
	bCollideActors=True
}
