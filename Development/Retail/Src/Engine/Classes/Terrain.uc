class Terrain extends Info
	native
	placeable
	dependson(LightComponent)
	hidecategories(Navigation);

struct TerrainHeight
{
};

struct TerrainInfoData
{
};

struct TerrainWeightedMaterial
{
};

struct TerrainLayer
{
	var() string Name;
	var() TerrainLayerSetup Setup;
	var int AlphaMapIndex;
	var() bool Highlighted;
	var() bool WireframeHighlighted;
	var() bool Hidden;
	var() Color HighlightColor;
	var() Color WireframeColor;
	var int MinX;
	var int MinY;
	var int MaxX;
	var int MaxY;

	structdefaultproperties
	{
		Name=""
		Setup=none
		AlphaMapIndex=-1
		Highlighted=false
		WireframeHighlighted=false
		Hidden=false
		HighlightColor=(R=255,G=255,B=255,A=0)
		WireframeColor=(R=0,G=0,B=0,A=0)
		MinX=0
		MinY=0
		MaxX=0
		MaxY=0
	}
};

struct AlphaMap
{
};

struct TerrainDecorationInstance
{
	var export editinline PrimitiveComponent Component;
	var float X;
	var float Y;
	var float Scale;
	var int Yaw;

	structdefaultproperties
	{
		Component=none
		X=0.0000000
		Y=0.0000000
		Scale=0.0000000
		Yaw=0
	}
};

struct TerrainDecoration
{
	var() editinline PrimitiveComponentFactory Factory;
	var() float MinScale;
	var() float MaxScale;
	var() float Density;
	var() float SlopeRotationBlend;
	var() int RandSeed;
	var array<TerrainDecorationInstance> Instances;

	structdefaultproperties
	{
		Factory=none
		MinScale=1.0000000
		MaxScale=1.0000000
		Density=0.0100000
		SlopeRotationBlend=0.0000000
		RandSeed=0
		Instances=()
	}
};

struct TerrainDecoLayer
{
	var() string Name;
	var() array<TerrainDecoration> Decorations;
	var int AlphaMapIndex;

	structdefaultproperties
	{
		Name=""
		Decorations=()
		AlphaMapIndex=-1
	}
};

struct TerrainMaterialResource
{
};

struct native CachedTerrainMaterialArray
{
	var duplicatetransient native const array<Pointer> CachedMaterials;
};

struct SelectedTerrainVertex
{
	var int X;
	var int Y;
	var int Weight;

	structdefaultproperties
	{
		X=0
		Y=0
		Weight=0
	}
};

var private native const array<TerrainHeight> Heights;
var private native const array<TerrainInfoData> InfoData;
var() const array<TerrainLayer> Layers;
var() int NormalMapLayer;
var() const array<TerrainDecoLayer> DecoLayers;
var native const array<AlphaMap> AlphaMaps;
var nontransactional const export editinline array<export editinline TerrainComponent> TerrainComponents;
var const int NumSectionsX;
var const int NumSectionsY;
var const int SectionSize;
var private native const array<TerrainWeightedMaterial> WeightedMaterials;
var private native const array<TerrainWeightMapTexture> WeightedTextureMaps;
var native const array<byte> CachedDisplacements;
var native const float MaxCollisionDisplacement;
var() int MaxTesselationLevel;
var() int MinTessellationLevel;
var() float TesselationDistanceScale;
var deprecated int TessellationCheckCount;
var() float TessellationCheckDistance;
var deprecated float TessellationCheckBorder;
var(Collision) int CollisionTesselationLevel;
var native const CachedTerrainMaterialArray CachedTerrainMaterials[2];
var const int NumVerticesX;
var const int NumVerticesY;
var() int NumPatchesX;
var() int NumPatchesY;
var() int MaxComponentSize;
var(Lighting) int StaticLightingResolution;
var(Lighting) bool bIsOverridingLightResolution;
var(Lighting) bool bBilinearFilterLightmapGeneration;
var(Lighting) bool bCastShadow;
var(Lighting) const bool bForceDirectLightMap;
var(Lighting) const bool bCastDynamicShadow;
var(Collision) const bool bBlockRigidBody;
var(Collision) const bool bAllowRigidBodyUnderneath;
var(Lighting) const bool bAcceptsDynamicLights;
var() bool bMorphingEnabled;
var() bool bMorphingGradientsEnabled;
var bool bLocked;
var bool bHeightmapLocked;
var bool bShowingCollision;
var() bool bShowWireframe;
var(Lighting) const LightingChannelContainer LightingChannels;
var native const Pointer ReleaseResourcesFence;
var() transient int EditorTessellationLevel;
var transient array<SelectedTerrainVertex> SelectedVertices;
var() Color WireframeColor;

native final function CalcLayerBounds();

simulated event PostBeginPlay()
{
	local int I;

	CalcLayerBounds();
	I = 0;
	J0x0D:
	if(I < Layers.Length)
	{
		if(Layers[I].Setup != none)
		{
			Layers[I].Setup.PostBeginPlay();
		}
		I++;
		goto J0x0D;
	}
}

defaultproperties
{
	NormalMapLayer=-1
	MaxTesselationLevel=4
	MinTessellationLevel=1
	TesselationDistanceScale=1.0000000
	TessellationCheckDistance=-1.0000000
	CollisionTesselationLevel=1
	NumPatchesX=1
	NumPatchesY=1
	MaxComponentSize=16
	StaticLightingResolution=4
	bBilinearFilterLightmapGeneration=true
	bCastShadow=true
	bForceDirectLightMap=true
	bCastDynamicShadow=true
	bBlockRigidBody=true
	bAcceptsDynamicLights=true
	LightingChannels=(bInitialized=true,BSP=false,Static=true,Dynamic=false,CompositeDynamic=false,Skybox=false,Unnamed_1=false,Unnamed_2=false,Unnamed_3=false,Unnamed_4=false,Unnamed_5=false,Unnamed_6=false,Cinematic_1=false,Cinematic_2=false,Cinematic_3=false,Cinematic_4=false,Cinematic_5=false,Cinematic_6=false,Gameplay_1=false,Gameplay_2=false,Gameplay_3=false,Gameplay_4=false)
	WireframeColor=(R=0,G=255,B=255,A=0)
	bStatic=true
	bHidden=false
	bNoDelete=true
	bWorldGeometry=true
	bCollideActors=true
	bBlockActors=true
	bEdShouldSnap=true
	begin object name="Sprite"
		Sprite=Texture2D'EngineResources.S_Terrain'
	end object
	Components(0)=Sprite
	DrawScale3D=(X=256.0000000,Y=256.0000000,Z=256.0000000)
}
