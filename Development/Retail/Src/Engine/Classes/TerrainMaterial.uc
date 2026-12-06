class TerrainMaterial extends Object
	native
	hidecategories(Object);

enum ETerrainMappingType
{
	TMT_Auto,
	TMT_XY,
	TMT_XZ,
	TMT_YZ
};

struct native TerrainFoliageMesh
{
	var() StaticMesh StaticMesh;
	var() MaterialInterface Material;
	var() int Density;
	var() float MaxDrawRadius;
	var() float MinTransitionRadius;
	var() float MinScale;
	var() float MaxScale;
	var() int Seed;
	var() float SwayScale;
	var() float AlphaMapThreshold;
	var() float SlopeRotationBlend;

	structdefaultproperties
	{
		StaticMesh=none
		Material=none
		Density=0
		MaxDrawRadius=1024.0000000
		MinTransitionRadius=0.0000000
		MinScale=1.0000000
		MaxScale=1.0000000
		Seed=0
		SwayScale=1.0000000
		AlphaMapThreshold=0.0000000
		SlopeRotationBlend=0.0000000
	}
};

var Matrix LocalToMapping;
var(Material) TerrainMaterial.ETerrainMappingType MappingType;
var(Material) float MappingScale;
var(Material) float MappingRotation;
var(Material) float MappingPanU;
var(Material) float MappingPanV;
var(Material) MaterialInterface Material;
var(Displacement) Texture2D DisplacementMap;
var(Displacement) float DisplacementScale;
var(Foliage) array<TerrainFoliageMesh> FoliageMeshes;

defaultproperties
{
	MappingScale=4.0000000
	DisplacementScale=0.2500000
}
