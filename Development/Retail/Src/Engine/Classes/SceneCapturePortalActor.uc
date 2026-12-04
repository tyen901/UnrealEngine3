class SceneCapturePortalActor extends SceneCaptureReflectActor
	native
	placeable
	hidecategories(Navigation);

defaultproperties
{
	Begin Object Class=SceneCapturePortalComponent Name=SceneCapturePortalComponent0
	End Object
	SceneCapture=SceneCapturePortalComponent0
	Components(0)=SceneCapturePortalComponent0

	Begin Object Class=StaticMeshComponent Name=StaticMeshComponent1
		StaticMesh=StaticMesh'EditorMeshes.MatineeCam_SM'
		HiddenGame=true
		bUseAsOccluder=false
		CastShadow=false
		CollideActors=false
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
		Scale3D=(X=-1.0,Y=1.0,Z=1.0)
	End Object
	Components(1)=StaticMeshComponent1

	Begin Object Class=StaticMeshComponent Name=StaticMeshComponent2
		StaticMesh=StaticMesh'EditorMeshes.TexPropPlane'
		HiddenGame=true
		CastShadow=false
		CollideActors=false
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
	End Object
	StaticMesh=StaticMeshComponent2
	Components(2)=StaticMeshComponent2
	Rotation=(Pitch=0,Yaw=0,Roll=0)
}
