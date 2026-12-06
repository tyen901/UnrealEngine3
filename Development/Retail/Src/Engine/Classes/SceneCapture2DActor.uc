class SceneCapture2DActor extends SceneCaptureActor
	native
	placeable
	hidecategories(Navigation);

var const export editinline DrawFrustumComponent DrawFrustum;

defaultproperties
{
	Begin Object Class=Engine.DrawFrustumComponent Name=DrawFrust0
		FrustumColor=(B=255,G=255,R=255,A=255)
	End Object
	Begin Object Class=Engine.SceneCapture2DComponent Name=SceneCapture2DComponent0
	End Object
	Begin Object Class=Engine.StaticMeshComponent Name=CamMesh0
		StaticMesh=StaticMesh'EditorMeshes.MatineeCam_SM'
		HiddenGame=true
		bUseAsOccluder=false
		CastShadow=false
		CollideActors=false
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
	End Object
	DrawFrustum=DrawFrust0
	SceneCapture=SceneCapture2DComponent0
	Components=(SceneCapture2DComponent0,CamMesh0,DrawFrust0)
}
