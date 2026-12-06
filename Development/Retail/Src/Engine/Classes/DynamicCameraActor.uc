class DynamicCameraActor extends CameraActor
	native
	notplaceable
	hidecategories(Navigation);

defaultproperties
{
	Begin Object Name=DrawFrust0
	End Object
	Begin Object Name=CamMesh0
	End Object
	DrawFrustum=DrawFrust0
	MeshComp=CamMesh0
	bNoDelete=false
	Components=(CamMesh0,DrawFrust0)
}
