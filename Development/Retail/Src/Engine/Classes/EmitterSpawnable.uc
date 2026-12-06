class EmitterSpawnable extends Emitter
	notplaceable
	hidecategories(Navigation);

var repnotify ParticleSystem ParticleTemplate;

replication
{
	if(bNetInitial)
		ParticleTemplate;
}

simulated event SetTemplate(ParticleSystem NewTemplate, optional bool bDestroyOnFinish)
{
	super.SetTemplate(NewTemplate, bDestroyOnFinish);
	ParticleTemplate = NewTemplate;
}

simulated event ReplicatedEvent(name VarName)
{
	if(VarName == 'ParticleTemplate')
	{
		SetTemplate(ParticleTemplate, bDestroyOnSystemFinish);
		ParticleSystemComponent.ActivateSystem();
		if((ParticleTemplate == none) && bDestroyOnSystemFinish)
		{
			Destroy();
		}
	}
	else
	{
		super.ReplicatedEvent(VarName);
	}
}

defaultproperties
{
	begin object name="ParticleSystemComponent0"
		SecondsBeforeInactive=0.0000000
	end object
	ParticleSystemComponent=ParticleSystemComponent0
	bDestroyOnSystemFinish=true
	bNoDelete=false
	bNetTemporary=true
	begin object name="Sprite"
	end object
	Components(0)=Sprite
	Components(1)=ParticleSystemComponent0
	begin object name="ArrowComponent0"
	end object
	Components(2)=ArrowComponent0
}
