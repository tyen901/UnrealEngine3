class PlayerStart extends NavigationPoint
	native
	placeable
	hidecategories(Navigation, Lighting, LightColor, Force, Collision);

cpptext
{
	virtual void Serialize(FArchive& Ar);
#if WITH_EDITOR
	void addReachSpecs(AScout* Scout, UBOOL bOnlyChanged=0);
#endif
}

var const export editinline RequestedTextureResources PlayerStartTextureResources;
var() bool bEnabled;
var() bool bPrimaryStart;

simulated function OnToggle(SeqAct_Toggle Action)
{
	if (Action.InputLinks[0].bHasImpulse)
	{
		bEnabled = true;
	}
	else if (Action.InputLinks[1].bHasImpulse)
	{
		bEnabled = false;
	}
	else if (Action.InputLinks[2].bHasImpulse)
	{
		bEnabled = !bEnabled;
	}
}

defaultproperties
{
	Begin Object Name=Arrow
	End Object

	Begin Object Name=CollisionCylinder
		CollisionHeight=80
		CollisionRadius=40
	End Object

	Begin Object Name=PathRenderer
	End Object

	Begin Object Class=RequestedTextureResources Name=PlayerStartTextureResourcesObject
	End Object

	Begin Object Name=Sprite
		Sprite=Texture2D'EngineResources.S_Player'
	End Object

	Begin Object Name=Sprite2
	End Object

	PlayerStartTextureResources=PlayerStartTextureResourcesObject
	bEnabled=True
	bPrimaryStart=True
	CylinderComponent=CollisionCylinder
	GoodSprite=Sprite
	BadSprite=Sprite2
	Components(0)=Sprite
	Components(1)=Sprite2
	Components(2)=Arrow
	Components(3)=CollisionCylinder
	Components(4)=PathRenderer
	CollisionComponent=CollisionCylinder
}
