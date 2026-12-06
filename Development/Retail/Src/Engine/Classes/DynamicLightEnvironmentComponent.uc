class DynamicLightEnvironmentComponent extends LightEnvironmentComponent
	native;

var private native const transient Pointer State;
var() float InvisibleUpdateTime;
var() float MinTimeBetweenFullUpdates;
var() int NumVolumeVisibilitySamples;
var() LinearColor AmbientShadowColor;
var() Vector AmbientShadowSourceDirection;
var() LinearColor AmbientGlow;
var() float LightDesaturation;
var() float LightDistance;
var() float ShadowDistance;
var() bool bCastShadows;
var() bool bDynamic;
var() bool bSynthesizePointLight;
var() bool bSynthesizeSHLight;
var() float ModShadowFadeoutTime;
var() float ModShadowFadeoutExponent;
var() LightComponent.EShadowFilterQuality ShadowFilterQuality;
var() LightComponent.ELightShadowMode LightShadowMode;
var() float BouncedLightingIntensity;
var() float BouncedLightingDesaturation;

defaultproperties
{
	InvisibleUpdateTime=4.0000000
	MinTimeBetweenFullUpdates=0.3000000
	NumVolumeVisibilitySamples=1
	AmbientShadowColor=(R=0.1500000,G=0.1500000,B=0.1500000,A=1.0000000)
	AmbientShadowSourceDirection=(X=0.0000000,Y=0.0000000,Z=1.0000000)
	AmbientGlow=(R=0.0000000,G=0.0000000,B=0.0000000,A=1.0000000)
	LightDistance=1.5000000
	ShadowDistance=1.0000000
	bCastShadows=true
	bDynamic=true
	bSynthesizePointLight=true
	bSynthesizeSHLight=true
	ModShadowFadeoutExponent=3.0000000
	LightShadowMode=LightShadow_Modulate
	BouncedLightingIntensity=0.1000000
	BouncedLightingDesaturation=-1.0000000
	TickGroup=TG_PostUpdateWork
}
