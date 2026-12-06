class StaticLightCollectionActor extends Light
	native
	config(Engine)
	notplaceable
	hidecategories(Navigation);

var const export editinline array<export editinline LightComponent> LightComponents;
var config int MaxLightComponents;

defaultproperties
{
	MaxLightComponents=1000
	Components=none
}
