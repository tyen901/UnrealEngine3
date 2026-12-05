class SceneCaptureCubeMapComponent extends SceneCaptureComponent
	native;

var(Capture) TextureRenderTargetCube TextureTarget;
var(Capture) float NearPlane;
var(Capture) float FarPlane;
var(Capture) bool bTdSpecialCubeMapLayout;
var private const transient native Vector WorldLocation;

defaultproperties
{
	NearPlane=20.0
	FarPlane=500.0
}
