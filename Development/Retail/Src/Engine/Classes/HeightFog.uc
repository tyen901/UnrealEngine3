class HeightFog extends Info
	placeable
	hidecategories(Navigation, Collision);

var() const editconst export editinline HeightFogComponent Component;
var repnotify bool bEnabled;

replication
{
	if(int(Role) == int(ROLE_Authority))
		bEnabled;
}

event PostBeginPlay()
{
	super(Actor).PostBeginPlay();
	bEnabled = Component.bEnabled;
}

simulated event ReplicatedEvent(name VarName)
{
	if(VarName == 'bEnabled')
	{
		Component.SetEnabled(bEnabled);
	}
	else
	{
		super(Actor).ReplicatedEvent(VarName);
	}
}

simulated function OnToggle(SeqAct_Toggle Action)
{
	if(Action.InputLinks[0].bHasImpulse)
	{
		Component.SetEnabled(true);
	}
	else
	{
		if(Action.InputLinks[1].bHasImpulse)
		{
			Component.SetEnabled(false);
		}
		else
		{
			if(Action.InputLinks[2].bHasImpulse)
			{
				Component.SetEnabled(!Component.bEnabled);
			}
		}
	}
	bEnabled = Component.bEnabled;
	ForceNetRelevant();
	SetForcedInitialReplicatedProperty(BoolProperty'Engine.HeightFog.bEnabled', bEnabled == default.bEnabled);
}

defaultproperties
{
	begin object name="HeightFogComponent0" class=Engine.HeightFogComponent
	end object
	Component=HeightFogComponent0
	bNoDelete=true
	begin object name="Sprite"
	end object
	Components(0)=Sprite
	Components(1)=HeightFogComponent0
}
