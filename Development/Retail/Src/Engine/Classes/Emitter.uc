class Emitter extends Actor
	native
	placeable
	hidecategories(Navigation);

var() const editconst export editinline ParticleSystemComponent ParticleSystemComponent;
var bool bDestroyOnSystemFinish;
var repnotify bool bCurrentlyActive;

replication
{
	if(bNoDelete)
		bCurrentlyActive;
}

native event SetTemplate(ParticleSystem NewTemplate, optional bool bDestroyOnFinish);

simulated event PostBeginPlay()
{
	super.PostBeginPlay();
	if(int(WorldInfo.NetMode) == int(NM_DedicatedServer))
	{
		LifeSpan = 0.2000000;
	}
	if(ParticleSystemComponent != none)
	{
		ParticleSystemComponent.OnSystemFinished = OnParticleSystemFinished;
		bCurrentlyActive = ParticleSystemComponent.bAutoActivate;
	}
}

simulated event ReplicatedEvent(name VarName)
{
	if(VarName == 'bCurrentlyActive')
	{
		if(bCurrentlyActive)
		{
			ParticleSystemComponent.ActivateSystem();
		}
		else
		{
			ParticleSystemComponent.DeactivateSystem();
		}
	}
	else
	{
		super.ReplicatedEvent(VarName);
	}
}

function OnParticleSystemFinished(ParticleSystemComponent FinishedComponent)
{
	if(bDestroyOnSystemFinish)
	{
		LifeSpan = 0.0001000;
	}
	bCurrentlyActive = false;
}

simulated function OnToggle(SeqAct_Toggle Action)
{
	if(Action.InputLinks[0].bHasImpulse)
	{
		ParticleSystemComponent.ActivateSystem();
		bCurrentlyActive = true;
	}
	else
	{
		if(Action.InputLinks[1].bHasImpulse)
		{
			ParticleSystemComponent.DeactivateSystem();
			bCurrentlyActive = false;
		}
		else
		{
			if(Action.InputLinks[2].bHasImpulse)
			{
				if((ParticleSystemComponent.bSuppressSpawning == true) || bCurrentlyActive == false)
				{
					ParticleSystemComponent.ActivateSystem();
					bCurrentlyActive = true;
				}
				else
				{
					ParticleSystemComponent.DeactivateSystem();
					bCurrentlyActive = false;
				}
			}
		}
	}
	ParticleSystemComponent.LastRenderTime = WorldInfo.TimeSeconds;
	ForceNetRelevant();
}

simulated function SetFloatParameter(name ParameterName, float Param)
{
	if(ParticleSystemComponent != none)
	{
		ParticleSystemComponent.super(Emitter).SetFloatParameter(ParameterName, Param);
	}
}

simulated function SetVectorParameter(name ParameterName, Vector Param)
{
	if(ParticleSystemComponent != none)
	{
		ParticleSystemComponent.super(Emitter).SetVectorParameter(ParameterName, Param);
	}
}

simulated function SetColorParameter(name ParameterName, Color Param)
{
	if(ParticleSystemComponent != none)
	{
		ParticleSystemComponent.super(Emitter).SetColorParameter(ParameterName, Param);
	}
}

simulated function SetExtColorParameter(name ParameterName, byte Red, byte Green, byte Blue, byte Alpha)
{
	local Color C;

	if(ParticleSystemComponent != none)
	{
		C.R = Red;
		C.G = Green;
		C.B = Blue;
		C.A = Alpha;
		ParticleSystemComponent.SetColorParameter(ParameterName, C);
	}
}

simulated function SetActorParameter(name ParameterName, Actor Param)
{
	if(ParticleSystemComponent != none)
	{
		ParticleSystemComponent.super(Emitter).SetActorParameter(ParameterName, Param);
	}
}

simulated function OnSetParticleSysParam(SeqAct_SetParticleSysParam Action)
{
	local int Idx, ParamIdx;

	if((ParticleSystemComponent != none) && Action.InstanceParameters.Length > 0)
	{
		Idx = 0;
		J0x2A:
		if(Idx < Action.InstanceParameters.Length)
		{
			if(int(Action.InstanceParameters[Idx].ParamType) != int(0))
			{
				ParamIdx = ParticleSystemComponent.InstanceParameters.Find('Name', Action.InstanceParameters[Idx].Name);
				if(ParamIdx == -1)
				{
					ParamIdx = ParticleSystemComponent.InstanceParameters.Length;
					ParticleSystemComponent.InstanceParameters.Length = ParamIdx + 1;
				}
				ParticleSystemComponent.InstanceParameters[ParamIdx] = Action.InstanceParameters[Idx];
				if(Action.bOverrideScalar)
				{
					ParticleSystemComponent.InstanceParameters[ParamIdx].Scalar = Action.ScalarValue;
				}
			}
			Idx++;
			goto J0x2A;
		}
	}
}

defaultproperties
{
	begin object name="ParticleSystemComponent0" class=Engine.ParticleSystemComponent
		SecondsBeforeInactive=1.0000000
	end object
	ParticleSystemComponent=ParticleSystemComponent0
	bNoDelete=true
	bHardAttach=true
	bGameRelevant=true
	bEdShouldSnap=true
	begin object name="Sprite" class=Engine.SpriteComponent
		Sprite=Texture2D'EngineResources.S_Emitter'
		bIsScreenSizeScaled=true
		ScreenSize=0.0025000
		HiddenGame=true
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
	end object
	Components(0)=Sprite
	Components(1)=ParticleSystemComponent0
	begin object name="ArrowComponent0" class=Engine.ArrowComponent
		ArrowColor=(R=0,G=255,B=128,A=255)
		ArrowSize=1.5000000
	end object
	Components(2)=ArrowComponent0
	TickGroup=TG_DuringAsyncWork
}
