class ThumbnailManager extends Object
	native
	config(Editor);

enum EThumbnailPrimType
{
	TPT_None,
	TPT_Sphere,
	TPT_Cube,
	TPT_Plane,
	TPT_Cylinder
};

enum EThumbnailBackgroundType
{
	TBT_None,
	TBT_DefaultBackground,
	TBT_SolidBackground
};

struct native ThumbnailRenderingInfo
{
	var string ClassNeedingThumbnailName;
	var Class ClassNeedingThumbnail;
	var string RendererClassName;
	var ThumbnailRenderer Renderer;
	var string LabelRendererClassName;
	var ThumbnailLabelRenderer LabelRenderer;
	var Color BorderColor;
	var string IconName;

	structdefaultproperties
	{
		ClassNeedingThumbnailName=""
		ClassNeedingThumbnail=none
		RendererClassName=""
		Renderer=none
		LabelRendererClassName=""
		LabelRenderer=none
		BorderColor=(R=0,G=0,B=0,A=0)
		IconName=""
	}
};

var const config array<config ThumbnailRenderingInfo> RenderableThumbnailTypes;
var const config array<config ThumbnailRenderingInfo> ArchetypeRenderableThumbnailTypes;
var const bool bIsInitialized;
var const bool bMapNeedsUpdate;
var bool bPSysRealTime;
var private native const transient Pointer RenderInfoMap;
var private native const transient Pointer ArchetypeRenderInfoMap;
var const ThumbnailRenderingInfo NotSupported;
var const export editinline StaticMeshComponent BackgroundComponent;
var const export editinline StaticMeshComponent SMPreviewComponent;
var const export editinline SkeletalMeshComponent SKPreviewComponent;
var const StaticMesh TexPropCube;
var const StaticMesh TexPropSphere;
var const StaticMesh TexPropCylinder;
var const StaticMesh TexPropPlane;
var const Material ThumbnailBackground;
var const Material ThumbnailBackgroundSolid;
var const MaterialInstanceConstant ThumbnailBackgroundSolidMatInst;

defaultproperties
{
	bMapNeedsUpdate=true
	bPSysRealTime=true
	TexPropCube=StaticMesh'EditorMeshes.TexPropCube'
	TexPropSphere=StaticMesh'EditorMeshes.TexPropSphere'
	TexPropCylinder=StaticMesh'EditorMeshes.TexPropCylinder'
	TexPropPlane=StaticMesh'EditorMeshes.TexPropPlane'
	ThumbnailBackground=Material'EditorMaterials.ThumbnailBack'
	ThumbnailBackgroundSolid=Material'EditorMaterials.ThumbnailSolid'
	ThumbnailBackgroundSolidMatInst=MaterialInstanceConstant'EditorMaterials.ThumbnailSolid_MATInst'
}
