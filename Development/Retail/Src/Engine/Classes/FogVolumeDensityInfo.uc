class FogVolumeDensityInfo extends Info
	abstract
	native
	notplaceable
	hidecategories(Navigation, Collision);

var() const export editinline FogVolumeDensityComponent DensityComponent;
var repnotify bool bEnabled;

replication
{
	if(int(Role) == int(ROLE_Authority))
		bEnabled;
}

event PostBeginPlay()
{
	super(Actor).PostBeginPlay();
	bEnabled = DensityComponent.bEnabled;
}

simulated event ReplicatedEvent(name VarName)
{
	if(VarName == 'bEnabled')
	{
		DensityComponent.SetEnabled(bEnabled);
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
		DensityComponent.SetEnabled(true);
	}
	else
	{
		if(Action.InputLinks[1].bHasImpulse)
		{
			DensityComponent.SetEnabled(false);
		}
		else
		{
			if(Action.InputLinks[2].bHasImpulse)
			{
				DensityComponent.SetEnabled(DensityComponent.bEnabled!);
			}
		}
	}
	bEnabled = DensityComponent.bEnabled;
	ForceNetRelevant();
	SetForcedInitialReplicatedProperty(BoolProperty'Engine.FogVolumeDensityInfo.bEnabled', bEnabled == default.bEnabled);
}

defaultproperties
{
	bNoDelete=true
	begin object name="Sprite"
	end object
	Components(0)=Sprite
}
