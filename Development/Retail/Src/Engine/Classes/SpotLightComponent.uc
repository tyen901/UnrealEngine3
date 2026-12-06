class SpotLightComponent extends PointLightComponent
	native
	editinlinenew
	collapsecategories
	hidecategories(Object);

var() float InnerConeAngle;
var() float OuterConeAngle;
var const export editinline DrawLightConeComponent PreviewInnerCone;
var const export editinline DrawLightConeComponent PreviewOuterCone;
var() float SpotLightPenumbraAngle;

defaultproperties
{
	OuterConeAngle=44.0000000
	SpotLightPenumbraAngle=10.0000000
}
