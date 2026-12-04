class WaterVolume extends PhysicsVolume
	notplaceable
	hidecategories(Navigation, Object, Movement, Display);

var() SoundCue EntrySound;
var() SoundCue ExitSound;
var() class<Actor> EntryActor;
var() class<Actor> ExitActor;
var() class<Actor> PawnEntryActor;

simulated event Touch(Actor Other, PrimitiveComponent OtherComp, Vector HitLocation, Vector HitNormal)
{
	Super.Touch(Other, OtherComp, HitLocation, HitNormal);
	if (Other.CanSplash())
	{
		PlayEntrySplash(Other);
	}
}

function PlayEntrySplash(Actor Other)
{
	if (EntrySound != None)
	{
		Other.PlaySound(EntrySound);
		if (Other.Instigator != None)
		{
			Other.MakeNoise(1.0);
		}
	}
	if (EntryActor != None)
	{
		Spawn(EntryActor);
	}
}

event UnTouch(Actor Other)
{
	if (Other.CanSplash())
	{
		PlayExitSplash(Other);
	}
}

function PlayExitSplash(Actor Other)
{
	if (ExitSound != None)
	{
		Other.PlaySound(ExitSound);
		if (Other.Instigator != None)
		{
			Other.MakeNoise(1.0);
		}
	}
	if (ExitActor != None)
	{
		Spawn(ExitActor);
	}
}

defaultproperties
{
	Begin Object Name=BrushComponent0
		RBChannel=RBCC_Water
	End Object

	bWaterVolume=True
	FluidFriction=2.4
	LocationName="under water"
	BrushComponent=BrushComponent0
	Components(0)=BrushComponent0
	CollisionComponent=BrushComponent0
}
