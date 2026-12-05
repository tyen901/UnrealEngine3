class SceneCaptureCubeMapActor extends SceneCaptureActor
	native
	placeable;

var const export editinline StaticMeshComponent StaticMesh;
var transient MaterialInstanceConstant CubeMaterialInst;

defaultproperties
{
	Components.Remove(Sprite)

	Begin Object Class=SceneCaptureCubeMapComponent Name=SceneCaptureCubeMapComponent0
	End Object
	SceneCapture=SceneCaptureCubeMapComponent0
	Components.Add(SceneCaptureCubeMapComponent0)

	Begin Object Class=StaticMeshComponent Name=StaticMeshComponent0
		StaticMesh=StaticMesh'EditorMeshes.TexPropSphere'
		HiddenGame=true
		CastShadow=false
		bAcceptsLights=false
		CollideActors=false
		Scale3D=(X=0.6,Y=0.6,Z=0.6)
	End Object
	StaticMesh=StaticMeshComponent0
	Components.Add(StaticMeshComponent0)
}
