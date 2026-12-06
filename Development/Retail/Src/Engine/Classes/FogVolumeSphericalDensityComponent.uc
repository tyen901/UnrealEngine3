class FogVolumeSphericalDensityComponent extends FogVolumeDensityComponent
	native
	editinlinenew
	collapsecategories
	hidecategories(Object);

var() interp float MaxDensity;
var() interp Vector SphereCenter;
var() interp float SphereRadius;
var const export editinline DrawLightRadiusComponent PreviewSphereRadius;

defaultproperties
{
	MaxDensity=0.0020000
	SphereRadius=600.0000000
}
