class Material extends MaterialInterface
	native
	collapsecategories
	hidecategories(Object);

enum EBlendMode
{
	BLEND_Opaque,
	BLEND_Masked,
	BLEND_Translucent,
	BLEND_Additive,
	BLEND_Modulate
};

enum EMaterialLightingModel
{
	MLM_Phong,
	MLM_NonDirectional,
	MLM_Unlit,
	MLM_SHPRT,
	MLM_Custom
};

struct MaterialInput
{
	var MaterialExpression Expression;
	var int Mask;
	var int MaskR;
	var int MaskG;
	var int MaskB;
	var int MaskA;
	var int GCC64_Padding;

	structdefaultproperties
	{
		Expression=none
		Mask=0
		MaskR=0
		MaskG=0
		MaskB=0
		MaskA=0
		GCC64_Padding=0
	}
};

struct ColorMaterialInput extends MaterialInput
{
	var bool UseConstant;
	var Color Constant;
};

struct ScalarMaterialInput extends MaterialInput
{
	var bool UseConstant;
	var float Constant;
};

struct VectorMaterialInput extends MaterialInput
{
	var bool UseConstant;
	var Vector Constant;
};

struct Vector2MaterialInput extends MaterialInput
{
	var bool UseConstant;
	var float ConstantX;
	var float ConstantY;
};

var() PhysicalMaterial PhysMaterial;
var Class<PhysicalMaterial> PhysicalMaterial;
var ColorMaterialInput DiffuseColor;
var ScalarMaterialInput DiffusePower;
var ColorMaterialInput SpecularColor;
var ScalarMaterialInput SpecularPower;
var VectorMaterialInput Normal;
var ColorMaterialInput EmissiveColor;
var ScalarMaterialInput Opacity;
var ScalarMaterialInput OpacityMask;
var() float OpacityMaskClipValue;
var Vector2MaterialInput Distortion;
var() Material.EBlendMode BlendMode;
var() Material.EMaterialLightingModel LightingModel;
var ColorMaterialInput CustomLighting;
var ScalarMaterialInput TwoSidedLightingMask;
var ColorMaterialInput TwoSidedLightingColor;
var() bool TwoSided;
var() bool bDisableDepthTest;
var(Usage) const bool bUsedAsLightFunction;
var(Usage) const bool bUsedWithFogVolumes;
var(Usage) const bool bUsedAsSpecialEngineMaterial;
var(Usage) const bool bUsedWithSkeletalMesh;
var const bool bUsedWithParticleSystem;
var(Usage) const bool bUsedWithParticleSprites;
var(Usage) const bool bUsedWithBeamTrails;
var(Usage) const bool bUsedWithParticleSubUV;
var(Usage) const bool bUsedWithFoliage;
var(Usage) const bool bUsedWithSpeedTree;
var(Usage) const bool bUsedWithStaticLighting;
var(Usage) const bool bUsedWithLensFlare;
var(Usage) const bool bUsedWithGammaCorrection;
var(Usage) const bool bUsedWithInstancedMeshParticles;
var() bool Wireframe;
var(Usage) bool bIsFallbackMaterial;
var private bool bUsesDistortion;
var private bool bUsesSceneColor;
var private bool bIsMasked;
var private duplicatetransient transient bool bIsPreviewMaterial;
var private transient bool bDeferredProcessing;
var() Material FallbackMaterial;
var duplicatetransient native const Pointer MaterialResources[2];
var duplicatetransient native const Pointer DefaultMaterialInstances[2];
var int EditorX;
var int EditorY;
var int EditorPitch;
var int EditorYaw;
var array<MaterialExpression> Expressions;
var editoronly array<MaterialExpressionComment> EditorComments;
var editoronly array<MaterialExpressionCompound> EditorCompounds;
var native map{VOID,VOID} EditorParameters;
var private const array<Texture> ReferencedTextures;

function array<Texture> GetTextures()
{
	return ReferencedTextures;
}

defaultproperties
{
	DiffuseColor=(UseConstant=false,Constant=(R=128,G=128,B=128,A=0),Expression=none,Mask=0,MaskR=0,MaskG=0,MaskB=0,MaskA=0,GCC64_Padding=0)
	DiffusePower=(UseConstant=false,Constant=1.0000000,Expression=none,Mask=0,MaskR=0,MaskG=0,MaskB=0,MaskA=0,GCC64_Padding=0)
	SpecularColor=(UseConstant=false,Constant=(R=128,G=128,B=128,A=0),Expression=none,Mask=0,MaskR=0,MaskG=0,MaskB=0,MaskA=0,GCC64_Padding=0)
	SpecularPower=(UseConstant=false,Constant=15.0000000,Expression=none,Mask=0,MaskR=0,MaskG=0,MaskB=0,MaskA=0,GCC64_Padding=0)
	Opacity=(UseConstant=false,Constant=1.0000000,Expression=none,Mask=0,MaskR=0,MaskG=0,MaskB=0,MaskA=0,GCC64_Padding=0)
	OpacityMask=(UseConstant=false,Constant=1.0000000,Expression=none,Mask=0,MaskR=0,MaskG=0,MaskB=0,MaskA=0,GCC64_Padding=0)
	OpacityMaskClipValue=0.3333000
	TwoSidedLightingColor=(UseConstant=false,Constant=(R=255,G=255,B=255,A=0),Expression=none,Mask=0,MaskR=0,MaskG=0,MaskB=0,MaskA=0,GCC64_Padding=0)
	bUsedWithStaticLighting=true
}
