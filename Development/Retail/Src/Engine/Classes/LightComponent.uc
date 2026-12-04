class LightComponent extends ActorComponent
	native(Light)
	noexport
	collapsecategories
	abstract;

struct LightingChannelContainer
{
	var bool bInitialized;
	var() bool BSP;
	var() bool Static;
	var() bool Dynamic;
	var() bool CompositeDynamic;
	var() bool Skybox;
	var() bool Unnamed_1;
	var() bool Unnamed_2;
	var() bool Unnamed_3;
	var() bool Unnamed_4;
	var() bool Unnamed_5;
	var() bool Unnamed_6;
	var() bool Cinematic_1;
	var() bool Cinematic_2;
	var() bool Cinematic_3;
	var() bool Cinematic_4;
	var() bool Cinematic_5;
	var() bool Cinematic_6;
	var() bool Gameplay_1;
	var() bool Gameplay_2;
	var() bool Gameplay_3;
	var() bool Gameplay_4;

	structdefaultproperties
	{
		bInitialized=false
		BSP=false
		Static=false
		Dynamic=false
		CompositeDynamic=false
		Skybox=false
		Unnamed_1=false
		Unnamed_2=false
		Unnamed_3=false
		Unnamed_4=false
		Unnamed_5=false
		Unnamed_6=false
		Cinematic_1=false
		Cinematic_2=false
		Cinematic_3=false
		Cinematic_4=false
		Cinematic_5=false
		Cinematic_6=false
		Gameplay_1=false
		Gameplay_2=false
		Gameplay_3=false
		Gameplay_4=false
	}
};

enum ELightAffectsClassification
{
	LAC_USER_SELECTED,
	LAC_DYNAMIC_AFFECTING,
	LAC_STATIC_AFFECTING,
	LAC_DYNAMIC_AND_STATIC_AFFECTING
};

enum ELightShadowMode
{
	LightShadow_Normal,
	LightShadow_Modulate,
	LightShadow_ModulateBetter
};

enum EShadowProjectionTechnique
{
	ShadowProjTech_Default,
	ShadowProjTech_PCF,
	ShadowProjTech_VSM,
	ShadowProjTech_BPCF_Low,
	ShadowProjTech_BPCF_Medium,
	ShadowProjTech_BPCF_High
};

enum EShadowFilterQuality
{
	SFQ_Low,
	SFQ_Medium,
	SFQ_High
};

var private noimport native transient const Pointer SceneInfo{FLightSceneInfo};
var native transient const Matrix WorldToLight;
var native transient const Matrix LightToWorld;
var duplicatetransient const Guid LightGuid;
var duplicatetransient const Guid LightmapGuid;
var() interp const float Brightness;
var() interp const Color LightColor;
var() export editinline const LightFunction Function;
var() const bool bEnabled;
var() const bool CastShadows;
var() const bool CastStaticShadows;
var() bool CastDynamicShadows;
var() bool bCastCompositeShadow;
var deprecated const bool RequireDynamicShadows;
var() const bool bForceDynamicLight;
var() const bool UseDirectLightMap;
var const bool bHasLightEverBeenBuiltIntoLightMap;
var() const bool bOnlyAffectSameAndSpecifiedLevels;
var() const bool bCanAffectDynamicPrimitivesOutsideDynamicChannel;
var() export editinline const LightEnvironmentComponent LightEnvironment;
var() const array<name> OtherLevelsToAffect;
var() const LightingChannelContainer LightingChannels;
var() bool bUseVolumes;
var() editoronly const array<Brush> InclusionVolumes;
var() editoronly const array<Brush> ExclusionVolumes;
var native const array<Pointer> InclusionConvexVolumes{FConvexVolume};
var native const array<Pointer> ExclusionConvexVolumes{FConvexVolume};
var() editconst const ELightAffectsClassification LightAffectsClassification;
var() ELightShadowMode LightShadowMode;
var() LinearColor ModShadowColor;
var() float ModShadowFadeoutTime;
var() float ModShadowFadeoutExponent;
var native duplicatetransient const int LightListIndex;
var() EShadowProjectionTechnique ShadowProjectionTechnique;
var() EShadowFilterQuality ShadowFilterQuality;
var() int MinShadowResolution;
var() int MaxShadowResolution;

native final function SetEnabled(bool bSetEnabled);

native final function SetLightProperties(optional float NewBrightness, optional Color NewLightColor, optional LightFunction NewLightFunction);

native final function Vector GetOrigin();

native final function Vector GetDirection();

native final function UpdateColorAndBrightness();

function OnUpdatePropertyLightColor()
{
	UpdateColorAndBrightness();
}

function OnUpdatePropertyBrightness()
{
	UpdateColorAndBrightness();
}

defaultproperties
{
	Brightness=1.0
	LightColor=(R=255,G=255,B=255,A=0)
	bEnabled=true
	CastShadows=true
	CastStaticShadows=true
	CastDynamicShadows=true
	LightingChannels=(bInitialized=true,BSP=true,Static=true,Dynamic=true,CompositeDynamic=true)
	ModShadowColor=(R=0,G=0,B=0,A=1)
	ModShadowFadeoutExponent=3.0
}
