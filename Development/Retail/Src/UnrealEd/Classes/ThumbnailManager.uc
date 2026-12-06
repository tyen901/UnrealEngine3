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
	RenderableThumbnailTypes(0)=(ClassNeedingThumbnailName="Engine.Prefab",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.PrefabThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=192,B=128,A=255),IconName="EngineResources.UnrealEdIcon_Prefab")
	RenderableThumbnailTypes(1)=(ClassNeedingThumbnailName="Engine.PhysicsAsset",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.PhysicsAssetLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=192,B=128,A=255),IconName="EngineResources.UnrealEdIcon_PhysAsset")
	RenderableThumbnailTypes(2)=(ClassNeedingThumbnailName="Engine.PhysicalMaterial",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=0,G=0,B=255,A=255),IconName="EngineMaterials.UnrealEdIcon_PhysMat")
	RenderableThumbnailTypes(3)=(ClassNeedingThumbnailName="Engine.AnimTree",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.AnimTreeLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=128,B=192,A=255),IconName="EngineMaterials.UnrealEdIcon_AnimTree")
	RenderableThumbnailTypes(4)=(ClassNeedingThumbnailName="Engine.SoundNodeWave",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.SoundLabelRenderer",LabelRenderer=none,BorderColor=(R=0,G=0,B=255,A=255),IconName="EngineResources.UnrealEdIcon_Sound")
	RenderableThumbnailTypes(5)=(ClassNeedingThumbnailName="Engine.SoundCue",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.SoundLabelRenderer",LabelRenderer=none,BorderColor=(R=0,G=175,B=255,A=255),IconName="EngineResources.UnrealEdIcon_SoundCue")
	RenderableThumbnailTypes(6)=(ClassNeedingThumbnailName="Engine.SpeechRecognition",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=0,G=0,B=255,A=255),IconName="EngineResources.UnrealEdIcon_SoundCue")
	RenderableThumbnailTypes(7)=(ClassNeedingThumbnailName="Engine.Font",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.FontThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=0,G=0,B=255,A=255),IconName="EngineResources.UnrealEdIcon_Font")
	RenderableThumbnailTypes(8)=(ClassNeedingThumbnailName="Engine.Sequence",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=255,B=255,A=255),IconName="EngineMaterials.UnrealEdIcon_Sequence")
	RenderableThumbnailTypes(9)=(ClassNeedingThumbnailName="Engine.AnimSet",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.AnimSetLabelRenderer",LabelRenderer=none,BorderColor=(R=192,G=128,B=255,A=255),IconName="EngineMaterials.UnrealEdIcon_AnimSet")
	RenderableThumbnailTypes(10)=(ClassNeedingThumbnailName="Engine.TerrainMaterial",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=192,G=255,B=192,A=255),IconName="EngineResources.UnrealEdIcon_TerrainMaterial")
	RenderableThumbnailTypes(11)=(ClassNeedingThumbnailName="Engine.TerrainLayerSetup",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=128,G=192,B=255,A=255),IconName="EngineResources.UnrealEdIcon_TerrainLayerSetup")
	RenderableThumbnailTypes(12)=(ClassNeedingThumbnailName="Engine.Texture2D",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.TextureThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=0,B=0,A=255),IconName="")
	RenderableThumbnailTypes(13)=(ClassNeedingThumbnailName="Engine.ShadowMap2D",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.TextureThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=0,B=0,A=255),IconName="")
	RenderableThumbnailTypes(14)=(ClassNeedingThumbnailName="Engine.ShadowMapTexture2D",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.TextureThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=0,B=0,A=255),IconName="")
	RenderableThumbnailTypes(15)=(ClassNeedingThumbnailName="Engine.TextureRenderTarget",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.TextureThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=0,B=0,A=255),IconName="")
	RenderableThumbnailTypes(16)=(ClassNeedingThumbnailName="Engine.TextureRenderTargetCube",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.TextureThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=0,B=0,A=255),IconName="")
	RenderableThumbnailTypes(17)=(ClassNeedingThumbnailName="Engine.TextureFlipBook",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.TextureThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=0,B=0,A=255),IconName="")
	RenderableThumbnailTypes(18)=(ClassNeedingThumbnailName="Engine.TextureMovie",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.TextureThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=0,B=0,A=255),IconName="")
	RenderableThumbnailTypes(19)=(ClassNeedingThumbnailName="Engine.LightMapTexture2D",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.TextureThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=0,B=0,A=255),IconName="")
	RenderableThumbnailTypes(20)=(ClassNeedingThumbnailName="Engine.TextureCube",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.TextureCubeThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=0,B=0,A=255),IconName="")
	RenderableThumbnailTypes(21)=(ClassNeedingThumbnailName="Engine.Material",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.MaterialInstanceThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.MaterialInstanceLabelRenderer",LabelRenderer=none,BorderColor=(R=0,G=255,B=0,A=255),IconName="")
	RenderableThumbnailTypes(22)=(ClassNeedingThumbnailName="Engine.MaterialInterface",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.MaterialInstanceThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.MaterialInstanceLabelRenderer",LabelRenderer=none,BorderColor=(R=0,G=128,B=0,A=255),IconName="")
	RenderableThumbnailTypes(23)=(ClassNeedingThumbnailName="Engine.ParticleSystem",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.ParticleSystemThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=255,B=0,A=255),IconName="")
	RenderableThumbnailTypes(24)=(ClassNeedingThumbnailName="Engine.FracturedStaticMesh",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.StaticMeshThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.FracturedStaticMeshLabelRenderer",LabelRenderer=none,BorderColor=(R=96,G=200,B=255,A=255),IconName="")
	RenderableThumbnailTypes(25)=(ClassNeedingThumbnailName="Engine.StaticMesh",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.StaticMeshThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.StaticMeshLabelRenderer",LabelRenderer=none,BorderColor=(R=0,G=255,B=255,A=255),IconName="")
	RenderableThumbnailTypes(26)=(ClassNeedingThumbnailName="Engine.SkeletalMesh",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.SkeletalMeshThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.SkeletalMeshLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=0,B=255,A=255),IconName="")
	RenderableThumbnailTypes(27)=(ClassNeedingThumbnailName="Engine.MorphTargetSet",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=192,G=128,B=0,A=255),IconName="EngineMaterials.UnrealEdIcon_MorphTargetSet")
	RenderableThumbnailTypes(28)=(ClassNeedingThumbnailName="Engine.MorphWeightSequence",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=128,G=192,B=0,A=255),IconName="EngineMaterials.UnrealEdIcon_MorphWeightSequence")
	RenderableThumbnailTypes(29)=(ClassNeedingThumbnailName="Engine.PostProcessChain",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.PostProcessLabelRenderer",LabelRenderer=none,BorderColor=(R=192,G=128,B=255,A=255),IconName="EngineMaterials.UnrealEdIcon_PostProcessChain")
	RenderableThumbnailTypes(30)=(ClassNeedingThumbnailName="Engine.UIScene",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.UISceneThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=30,G=170,B=200,A=255),IconName="EngineResources.UnrealEdIcon_Archetype")
	RenderableThumbnailTypes(31)=(ClassNeedingThumbnailName="Engine.CurveEdPresetCurve",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=30,G=170,B=200,A=255),IconName="EngineMaterials.UnrealEdIcon_CurveEdPresetCurve")
	RenderableThumbnailTypes(32)=(ClassNeedingThumbnailName="Engine.FaceFXAsset",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=192,B=0,A=255),IconName="EngineResources.UnrealEdIcon_FaceFXAsset")
	RenderableThumbnailTypes(33)=(ClassNeedingThumbnailName="Engine.FaceFXAnimSet",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=128,G=128,B=255,A=255),IconName="EngineResources.UnrealEdIcon_FaceFXAsset")
	RenderableThumbnailTypes(34)=(ClassNeedingThumbnailName="Engine.UISkin",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=15,G=125,B=150,A=255),IconName="EngineResources.UnrealEdIcon_Archetype")
	RenderableThumbnailTypes(35)=(ClassNeedingThumbnailName="Engine.CameraAnim",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=15,G=125,B=150,A=255),IconName="EngineResources.UnrealEdIcon_Archetype")
	RenderableThumbnailTypes(36)=(ClassNeedingThumbnailName="Engine.SpeedTree",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=64,G=255,B=64,A=255),IconName="EditorResources.SpeedTreeLogoBig")
	RenderableThumbnailTypes(37)=(ClassNeedingThumbnailName="Engine.LensFlare",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.LensFlareThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=200,B=64,A=255),IconName="")
	RenderableThumbnailTypes(38)=(ClassNeedingThumbnailName="Engine.PhysXParticleSystem",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.IconThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=200,G=192,B=128,A=255),IconName="EngineResources.UnrealEdIcon_PhysAsset")
	ArchetypeRenderableThumbnailTypes(0)=(ClassNeedingThumbnailName="Core.Object",ClassNeedingThumbnail=none,RendererClassName="UnrealEd.ArchetypeThumbnailRenderer",Renderer=none,LabelRendererClassName="UnrealEd.GenericThumbnailLabelRenderer",LabelRenderer=none,BorderColor=(R=255,G=192,B=128,A=255),IconName="EngineResources.UnrealEdIcon_Archetype")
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
