class SceneCaptureReflectActor extends SceneCaptureActor
	native
	placeable
	hidecategories(Navigation);

var() const export editinline StaticMeshComponent StaticMesh;
var transient MaterialInstanceConstant ReflectMaterialInst;
var() const Volume ReflectionVolume;

function PostBeginPlay()
{
	Super.PostBeginPlay();
}

defaultproperties
{
	Begin Object Class=SceneCaptureReflectComponent Name=SceneCaptureReflectComponent0
	End Object
	SceneCapture=SceneCaptureReflectComponent0
	Components(1)=SceneCaptureReflectComponent0

	Begin Object Class=StaticMeshComponent Name=StaticMeshComponent0
		StaticMesh=StaticMesh'EditorMeshes.TexPropPlane'
		HiddenGame=true
		CastShadow=false
		bAcceptsLights=false
		CollideActors=false
		Scale3D=(X=4.0,Y=4.0,Z=4.0)
	End Object
	StaticMesh=StaticMeshComponent0
	Components(2)=StaticMeshComponent0
	Rotation=(Pitch=16384)
}
