class Light extends Actor
	native
	notplaceable
	hidecategories(Navigation);

var() const editconst export editinline LightComponent LightComponent;
var(Baker) Color BakerColor;
var(Baker) float BakerBrightness;
var(Baker) bool bUseBakerColorAndBrightness;
var repnotify bool bEnabled;
var(Baker) float SampleFactor;

replication
{
	if(int(Role) == int(ROLE_Authority))
		bEnabled;
}

simulated event ReplicatedEvent(name VarName)
{
	if(VarName == 'bEnabled')
	{
		LightComponent.SetEnabled(bEnabled);
	}
	else
	{
		super.ReplicatedEvent(VarName);
	}
}

simulated function OnToggle(SeqAct_Toggle Action)
{
	if(!bStatic)
	{
		if(Action.InputLinks[0].bHasImpulse)
		{
			LightComponent.SetEnabled(true);
		}
		else
		{
			if(Action.InputLinks[1].bHasImpulse)
			{
				LightComponent.SetEnabled(false);
			}
			else
			{
				if(Action.InputLinks[2].bHasImpulse)
				{
					LightComponent.SetEnabled(!LightComponent.bEnabled);
				}
			}
		}
		bEnabled = LightComponent.bEnabled;
		ForceNetRelevant();
		SetForcedInitialReplicatedProperty(BoolProperty'Engine.Light.bEnabled', bEnabled == default.bEnabled);
	}
}

defaultproperties
{
	SampleFactor=1.0000000
	bStatic=true
	bHidden=true
	bNoDelete=true
	bRouteBeginPlayEvenIfStatic=false
	bMovable=false
	begin object name="Sprite" class=Engine.SpriteComponent
		Sprite=Texture2D'EngineResources.LightIcons.Light_Point_Stationary_Statics'
		HiddenGame=true
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
		Scale=0.2500000
	end object
	Components(0)=Sprite
}
