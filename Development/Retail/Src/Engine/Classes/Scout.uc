class Scout extends Pawn
	transient
	native
	config(Game)
	notplaceable
	hidecategories(Navigation);

struct native PathSizeInfo
{
	var name Desc;
	var float Radius;
	var float Height;
	var float CrouchHeight;
	var byte PathColor;

	structdefaultproperties
	{
		Desc="None"
		Radius=0.0000000
		Height=0.0000000
		CrouchHeight=0.0000000
		PathColor=0
	}
};

var array<PathSizeInfo> PathSizes;
var float TestJumpZ;
var float TestGroundSpeed;
var float TestMaxFallSpeed;
var float TestFallSpeed;
var const float MaxLandingVelocity;
var int MinNumPlayerStarts;
var Class<ReachSpec> DefaultReachSpecClass;

simulated event PreBeginPlay()
{
	if(bCollideActors)
	{
		SetCollision(false, false);
	}
}

defaultproperties
{
	PathSizes(0)=(Desc="Human",Radius=48.0000000,Height=80.0000000,CrouchHeight=0.0000000,PathColor=0)
	PathSizes(1)=(Desc="Common",Radius=72.0000000,Height=100.0000000,CrouchHeight=0.0000000,PathColor=0)
	PathSizes(2)=(Desc="Max",Radius=120.0000000,Height=120.0000000,CrouchHeight=0.0000000,PathColor=0)
	PathSizes(3)=(Desc="Vehicle",Radius=260.0000000,Height=120.0000000,CrouchHeight=0.0000000,PathColor=0)
	TestJumpZ=420.0000000
	TestGroundSpeed=600.0000000
	TestMaxFallSpeed=2500.0000000
	TestFallSpeed=1200.0000000
	MinNumPlayerStarts=1
	DefaultReachSpecClass=Class'Engine.ReachSpec'
	AccelRate=1.0000000
	begin object name="SceneCaptureCharacterComponent0"
	end object
	SceneCapture=SceneCaptureCharacterComponent0
	begin object name="DrawFrust0"
	end object
	DrawFrustum=DrawFrust0
	begin object name="CollisionCylinder"
	end object
	CylinderComponent=CollisionCylinder
	bCollideActors=false
	bCollideWorld=false
	bBlockActors=false
	bProjTarget=false
	bPathColliding=true
	Components(0)=SceneCaptureCharacterComponent0
	Components(1)=DrawFrust0
	Components(2)=CollisionCylinder
	RemoteRole=ROLE_None
	CollisionComponent=CollisionCylinder
}
