class CoverSlotMarker extends NavigationPoint
	native
	hidecategories(Navigation, Lighting, LightColor, Force)
	dependson(CoverLink);

var() editconst CoverLink.CoverInfo OwningSlot;

event PostBeginPlay()
{
	Super(Actor).PostBeginPlay();
	if (OwningSlot.Link != None)
	{
		bBlocked = OwningSlot.Link.bBlocked;
	}
}

native simulated function Vector GetSlotLocation();

native simulated function Rotator GetSlotRotation();

native final function bool IsValidClaim(
	Controller ChkClaim,
	optional bool bSkipTeamCheck,
	optional bool bSkipOverlapCheck
);

defaultproperties
{
	Begin Object Name=CollisionCylinder
		CollisionHeight=40
		CollisionRadius=40
	End Object

	bSpecialMove=True
	Cost=300
	CylinderComponent=CollisionCylinder
	GoodSprite=Sprite
	BadSprite=Sprite2
	Abbrev="CSM"
	bCollideWhenPlacing=False
	Components.Empty
	Components.Add(CollisionCylinder)
	Components.Add(PathRenderer)
	CollisionComponent=CollisionCylinder
}
