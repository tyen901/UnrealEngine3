class DirectionalLightComponent extends LightComponent
	native
	editinlinenew
	collapsecategories
	hidecategories(Object);

var() float SoftShadowAngle;
var() int Photons;
var() float PhotonIntensity;
var(AdvancedLighting) float TraceDistance;

defaultproperties
{
	SoftShadowAngle=10.0000000
	Photons=100000
	PhotonIntensity=1.0000000
	TraceDistance=100000.0000000
	bCastCompositeShadow=true
}
