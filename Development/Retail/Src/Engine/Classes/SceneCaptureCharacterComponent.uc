class SceneCaptureCharacterComponent extends SceneCaptureComponent
	native
	hidecategories(Object);

var(Capture) const transient TextureRenderTarget2D TextureTarget, RenderTarget1, RenderTarget2;
var(Capture) const float FieldOfView, NearPlane, FarPlane;
var bool bUpdateMatrices;
var transient bool bHasEverCaptured;
var transient float LastRenderTime;
var transient Vector LastRenderLocation;
var const transient Matrix ViewMatrix, ProjMatrix;

native final function SetCaptureParameters(
	optional TextureRenderTarget2D NewTextureTarget,
	optional float NewFOV,
	optional float NewNearPlane,
	optional float NewFarPlane
);

native final function SetView(Vector NewLocation, Rotator NewRotation);

defaultproperties
{
	FieldOfView=80.0
	NearPlane=20.0
	FarPlane=500.0
	bUpdateMatrices=true
	LastRenderLocation=(X=-200000.0,Y=-200000.0,Z=-200000.0)
	ViewMatrix=(XPlane=(X=1.0),YPlane=(Y=1.0),ZPlane=(Z=1.0),WPlane=(W=1.0))
	ProjMatrix=(XPlane=(X=1.0),YPlane=(Y=1.0),ZPlane=(Z=1.0),WPlane=(W=1.0))
	FrameRate=1.0
}
