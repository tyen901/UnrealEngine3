class MaterialInstance extends MaterialInterface
	abstract
	native;

var() PhysicalMaterial PhysMaterial;
var() const MaterialInterface Parent;
var bool bHasStaticPermutationResource;
var native transient bool bStaticPermutationDirty;
var bool BakerColorOverride;
var bool BakerBleedBounceAmountOverride;
var bool BakerBleedEmissiveAmountOverride;
var bool BakerAlphaOverride;
var bool BakerAlphaTextureOverride;
var private native const bool ReentrantFlag;
var duplicatetransient native const Pointer StaticParameters[2];
var duplicatetransient native const Pointer StaticPermutationResources[2];
var duplicatetransient native const Pointer Resources[2];
var private const array<Texture> ReferencedTextures;

native function SetParent(MaterialInterface NewParent);

native function SetVectorParameterValue(name ParameterName, LinearColor Value);

native function SetScalarParameterValue(name ParameterName, float Value);

native function SetScalarCurveParameterValue(name ParameterName, InterpCurveFloat Value);

native function SetTextureParameterValue(name ParameterName, Texture Value);

native function SetFontParameterValue(name ParameterName, Font FontValue, int FontPage);

native function ClearParameterValues();
