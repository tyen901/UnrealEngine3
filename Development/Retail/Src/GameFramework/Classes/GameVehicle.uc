class GameVehicle extends SVehicle
	abstract
	native
	config(Game)
	hidecategories(Navigation)
	notplaceable;

defaultproperties
{
	begin object name="MyStayUprightSetup"
	end object
	StayUprightConstraintSetup=MyStayUprightSetup
	begin object name="MyStayUprightConstraintInstance"
	end object
	StayUprightConstraintInstance=MyStayUprightConstraintInstance
	begin object name="SceneCaptureCharacterComponent0"
	end object
	SceneCapture=SceneCaptureCharacterComponent0
	begin object name="DrawFrust0"
	end object
	DrawFrustum=DrawFrust0
	begin object name="SVehicleMesh"
	end object
	Mesh=SVehicleMesh
	begin object name="CollisionCylinder"
	end object
	CylinderComponent=CollisionCylinder
	bCanBeAdheredTo=true
	bCanBeFrictionedTo=true
	Components(0)=SceneCaptureCharacterComponent0
	Components(1)=DrawFrust0
	Components(2)=CollisionCylinder
	Components(3)=SVehicleMesh
	CollisionComponent=SVehicleMesh
}
