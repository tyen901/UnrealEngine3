class GamePawn extends Pawn
	abstract
	native
	config(Game)
	hidecategories(Navigation)
	notplaceable;

simulated function GetTargetFrictionCylinder(out float CylinderRadius, out float CylinderHeight)
{
	GetBoundingCylinder(CylinderRadius, CylinderHeight);
}

defaultproperties
{
	begin object name="SceneCaptureCharacterComponent0"
	end object
	SceneCapture=SceneCaptureCharacterComponent0
	begin object name="DrawFrust0"
	end object
	DrawFrustum=DrawFrust0
	begin object name="CollisionCylinder"
	end object
	CylinderComponent=CollisionCylinder
	bCanBeAdheredTo=true
	bCanBeFrictionedTo=true
	Components(0)=SceneCaptureCharacterComponent0
	Components(1)=DrawFrust0
	begin object name="Sprite"
	end object
	Components(2)=Sprite
	Components(3)=CollisionCylinder
	begin object name="Arrow"
	end object
	Components(4)=Arrow
	CollisionComponent=CollisionCylinder
}
