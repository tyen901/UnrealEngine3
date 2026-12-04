class SceneCaptureReflectComponent extends SceneCaptureComponent
	native
	hidecategories(Object);

var(Capture) TextureRenderTarget2D TextureTarget;
var(Capture) float ScaleFOV, FarCullingDistance;
var(Capture) bool bLiteReflection;

defaultproperties
{
	ScaleFOV=1.0
	FarCullingDistance=10000.0
	FrameRate=1000.0
}
