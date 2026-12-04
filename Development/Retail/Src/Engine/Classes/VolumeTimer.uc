class VolumeTimer extends Info
	notplaceable
	hidecategories(Navigation, Movement, Collision);

var PhysicsVolume V;

event PostBeginPlay()
{
	Super.PostBeginPlay();
	SetTimer(1.0, true);
	V = PhysicsVolume(Owner);
}

event Timer()
{
	V.TimerPop(self);
}

defaultproperties
{
	Components(0)=Sprite
}
