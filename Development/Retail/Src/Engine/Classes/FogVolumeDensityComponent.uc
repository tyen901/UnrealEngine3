class FogVolumeDensityComponent extends ActorComponent
	abstract
	native
	editinlinenew
	collapsecategories
	hidecategories(Object);

var() const bool bEnabled;
var() interp LinearColor ApproxFogLightColor;
var() interp float StartDistance;
var() array<Actor> FogVolumeActors;

native final function SetEnabled(bool bSetEnabled);

defaultproperties
{
	bEnabled=true
	ApproxFogLightColor=(R=0.5000000,G=0.5000000,B=0.7000000,A=1.0000000)
}
