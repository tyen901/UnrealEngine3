class TerrainComponent extends PrimitiveComponent
	native
	noexport;

struct TerrainkDOPTree
{
	var private native const array<int> Nodes;
	var private native const array<int> Triangles;
};

struct TerrainBVTree
{
	var private native const array<int> Nodes;
};

var private const array<ShadowMap2D> ShadowMaps;
var const array<Guid> IrrelevantLights;
var native const transient Pointer TerrainObject;
var const int SectionBaseX;
var const int SectionBaseY;
var const int SectionSizeX;
var const int SectionSizeY;
var const int TrueSectionSizeX;
var const int TrueSectionSizeY;
var private native const Pointer LightMap;
var private native const transient array<int> PatchBounds;
var private native const transient array<int> PatchBatches;
var private native const transient array<int> BatchMaterials;
var private native const transient int FullBatch;
var private native const transient Pointer PatchBatchOffsets;
var private native const transient Pointer WorkingOffsets;
var private native const transient Pointer PatchBatchTriangles;
var private native const transient Pointer PatchCachedTessellationValues;
var private native const transient Pointer TesselationLevels;
var private native const transient TerrainBVTree BVTree;
var private native const transient array<Vector> CollisionVertices;
var native const Pointer RBHeightfield;
var private const bool bDisplayCollisionLevel;

defaultproperties
{
	bAllowCullDistanceVolume=false
	bUseAsOccluder=true
	bAcceptsDecals=true
	CastShadow=true
	bAcceptsLights=true
	bUsePrecomputedShadows=true
	CollideActors=true
	BlockActors=true
	BlockZeroExtent=true
	BlockNonZeroExtent=true
	BlockRigidBody=true
}
