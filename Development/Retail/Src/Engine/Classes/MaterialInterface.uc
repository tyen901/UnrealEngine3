class MaterialInterface extends Surface
	abstract
	native;

enum EMaterialUsage
{
	MATUSAGE_SkeletalMesh,
	MATUSAGE_ParticleSprites,
	MATUSAGE_BeamTrails,
	MATUSAGE_ParticleSubUV,
	MATUSAGE_Foliage,
	MATUSAGE_SpeedTree,
	MATUSAGE_StaticLighting,
	MATUSAGE_GammaCorrection,
	MATUSAGE_LensFlare,
	MATUSAGE_InstancedMeshParticles
};

var() Color BakerColor;
var() float BakerBleedBounceAmount;
var() float BakerBleedEmissiveAmount;
var() float BakerAlpha;
var() Texture BakerAlphaTexture;
var() editoronly string PreviewMesh;

native final function Material GetMaterial();

native final function PhysicalMaterial GetPhysicalMaterial();

native function bool GetFontParameterValue(name ParameterName, out Font OutFontValue, out int OutFontPage);

native function bool GetScalarParameterValue(name ParameterName, out float OutValue);

native function bool GetScalarCurveParameterValue(name ParameterName, out InterpCurveFloat OutValue);

native function bool GetTextureParameterValue(name ParameterName, out Texture OutValue);

native function bool GetVectorParameterValue(name ParameterName, out LinearColor OutValue);

native function bool GetVectorCurveParameterValue(name ParameterName, out InterpCurveVector OutValue);

defaultproperties
{
	BakerBleedBounceAmount=1.0000000
	BakerAlpha=1.0000000
}
