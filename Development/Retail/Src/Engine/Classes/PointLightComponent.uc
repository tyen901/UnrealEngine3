class PointLightComponent extends LightComponent
	native
	editinlinenew
	collapsecategories
	hidecategories(Object);

var() interp float ShadowRadiusMultiplier;
var() float PointLightRadius;
var(Baker) bool bUseBakerCutOffRadius;
var(Baker) float BakerCutOffRadius;
var() int Photons;
var() int PhotonIntensity;
var() interp float Radius;
var() interp float FalloffExponent;
var() float ShadowFalloffExponent;
var const Matrix CachedParentToWorld;
var() const Vector Translation;
var const export editinline DrawLightRadiusComponent PreviewLightRadius;

native final function SetTranslation(Vector NewTranslation);

defaultproperties
{
	ShadowRadiusMultiplier=1.1000000
	PointLightRadius=20.0000000
	BakerCutOffRadius=1024.0000000
	Photons=100000
	PhotonIntensity=1
	Radius=1024.0000000
	FalloffExponent=2.0000000
	ShadowFalloffExponent=2.0000000
}
