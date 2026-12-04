class TriggerVolume extends Volume
	native
	placeable
	hidecategories(Navigation, Object, Movement, Display);

simulated event PostBeginPlay()
{
	Super.PostBeginPlay();
	if (BrushComponent != None)
	{
		bProjTarget = BrushComponent.BlockZeroExtent;
	}
}

simulated function bool StopsProjectile(Projectile P)
{
	return false;
}

defaultproperties
{
	BrushColor=(B=100,G=255,R=100,A=255)
	bColored=True
	BrushComponent=BrushComponent0
	bProjTarget=True
	Components(0)=BrushComponent0
	CollisionComponent=BrushComponent0
	SupportedEvents(0)=class'SeqEvent_Touch'
	SupportedEvents(1)=class'SeqEvent_TakeDamage'
}
