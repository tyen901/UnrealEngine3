class Texture extends Surface
	native(Texture)
	abstract;

enum TextureCompressionSettings
{
	TC_Default,
	TC_Normalmap,
	TC_Displacementmap,
	TC_NormalmapAlpha,
	TC_Grayscale,
	TC_HighDynamicRange
};

enum EPixelFormat
{
	PF_Unknown,
	PF_A32B32G32R32F,
	PF_A8R8G8B8,
	PF_G8,
	PF_G16,
	PF_DXT1,
	PF_DXT3,
	PF_DXT5,
	PF_UYVY,
	PF_FloatRGB,
	PF_FloatRGBA,
	PF_DepthStencil,
	PF_ShadowDepth,
	PF_FilteredShadowDepth,
	PF_R32F,
	PF_G16R16,
	PF_G16R16F,
	PF_G16R16F_FILTER,
	PF_G32R32F,
	PF_A2B10G10R10,
	PF_A16B16G16R16,
	PF_D24,
	PF_NULL
};

enum TextureFilter
{
	TF_Nearest,
	TF_Linear
};

enum TextureAddress
{
	TA_Wrap,
	TA_Clamp,
	TA_Mirror
};

enum TextureGroup
{
	TEXTUREGROUP_World,
	TEXTUREGROUP_WorldNormalMap,
	TEXTUREGROUP_WorldSpecular,
	TEXTUREGROUP_Character,
	TEXTUREGROUP_CharacterNormalMap,
	TEXTUREGROUP_CharacterSpecular,
	TEXTUREGROUP_Weapon,
	TEXTUREGROUP_WeaponNormalMap,
	TEXTUREGROUP_WeaponSpecular,
	TEXTUREGROUP_Vehicle,
	TEXTUREGROUP_VehicleNormalMap,
	TEXTUREGROUP_VehicleSpecular,
	TEXTUREGROUP_Cinematic,
	TEXTUREGROUP_Effects,
	TEXTUREGROUP_Skybox,
	TEXTUREGROUP_UI,
	TEXTUREGROUP_LightAndShadowMap,
	TEXTUREGROUP_RenderTarget
};

var() bool SRGB;
var bool RGBE;
var() bool CompressionNoAlpha;
var bool CompressionNone;
var bool CompressionNoMipmaps;
var() bool CompressionFullDynamicRange;
var() bool DeferCompression;
var() bool NeverStream;
var() bool bDitherMipMapAlpha;
var() bool bPreserveBorderR;
var() bool bPreserveBorderG;
var() bool bPreserveBorderB;
var() bool bPreserveBorderA;
var transient const bool bAsyncResourceReleaseHasBeenStarted;
var transient bool bDeferredProcessing;
var() float UnpackMin[4];
var() float UnpackMax[4];
var native const UntypedBulkData_Mirror SourceArt{FByteBulkData};
var() TextureCompressionSettings CompressionSettings;
var() TextureFilter Filter;
var() TextureGroup LODGroup;
var() int LODBias;
var transient int CachedCombinedLODBias;
var() string SourceFilePath;
var() editconst string SourceFileTimestamp;
var native const pointer Resource{FTextureResource};

defaultproperties
{
	SRGB=True
	UnpackMax(0)=1
	UnpackMax(1)=1
	UnpackMax(2)=1
	UnpackMax(3)=1
	Filter=TF_Linear
}
