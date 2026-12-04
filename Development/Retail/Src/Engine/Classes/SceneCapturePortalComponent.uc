class SceneCapturePortalComponent extends SceneCaptureComponent
	native
	hidecategories(Object);

var(Capture) const TextureRenderTarget2D TextureTarget;
var(Capture) const float ScaleFOV;
var(Capture) const Actor ViewDestination;

native final function SetCaptureParameters(
	optional TextureRenderTarget2D NewTextureTarget,
	optional float NewScaleFOV,
	optional Actor NewViewDest
);

defaultproperties
{
	ScaleFOV=1.0
	bSkipUpdateIfOwnerOccluded=true
	FrameRate=1000.0
}
