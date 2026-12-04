class CrowdAttractor extends Actor
	native
	placeable
	hidecategories(Navigation, Advanced, Collision, Display, Actor);

enum ECrowdAttractorMode
{
	ECAM_MoveTarget,
	ECAM_Repulsor
};

var() interp float Attraction;
var() bool bAttractorEnabled, bAttractionFalloff, bActionAtThisAttractor, bKillWhenReached;
var() float ActionRadiusScale;
var() export editinline CylinderComponent CylinderComponent;
var float AttractionRadius, AttractionHeight;
var() float KillDist;
var() Actor ActionTarget;
var() ECrowdAttractorMode Mode;

simulated function OnToggle(SeqAct_Toggle Action)
{
	if (Action.InputLinks[0].bHasImpulse)
	{
		bAttractorEnabled = true;
	}
	else if (Action.InputLinks[1].bHasImpulse)
	{
		bAttractorEnabled = false;
	}
	else if (Action.InputLinks[2].bHasImpulse)
	{
		bAttractorEnabled = !bAttractorEnabled;
	}
}

cpptext
{
	virtual void PostLoad();
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
	virtual void EditorApplyScale(const FVector& DeltaScale, const FMatrix& ScaleMatrix, const FVector* PivotLocation,
		UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown);
}

defaultproperties
{
	Begin Object Class=CylinderComponent Name=CollisionCylinder
		CollisionHeight=40
		CollisionRadius=200
		CylinderColor=(R=0,G=255,B=0,A=255)
		bDrawBoundingBox=false
		bDrawNonColliding=true
	End Object

	Begin Object Class=SpriteComponent Name=Sprite
		HiddenGame=true
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
	End Object

	Attraction=1
	bAttractorEnabled=true
	bAttractionFalloff=true
	ActionRadiusScale=1
	CylinderComponent=CollisionCylinder
	AttractionRadius=200
	AttractionHeight=40
	KillDist=256
	bNoDelete=true
	Components(0)=CollisionCylinder
	Components(1)=Sprite
	TickGroup=TG_DuringAsyncWork
	CollisionComponent=CollisionCylinder
}
