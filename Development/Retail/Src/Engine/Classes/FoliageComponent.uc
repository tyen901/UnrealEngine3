class FoliageComponent extends PrimitiveComponent
	native;

struct native FoliageInstanceBase
{
	var Vector Location;
	var Vector XAxis;
	var Vector YAxis;
	var Vector ZAxis;
};

struct native GatheredFoliageInstance extends FoliageInstanceBase
{
	var Color StaticLighting[4];
};

var const array<GatheredFoliageInstance> Instances;
var const array<Guid> StaticallyRelevantLights;
var const array<Guid> StaticallyIrrelevantLights;
var const float DirectionalStaticLightingScale[3];
var const float SimpleStaticLightingScale[3];
var const StaticMesh InstanceStaticMesh;
var const MaterialInterface Material;
var float MaxDrawRadius;
var float MinTransitionRadius;
var Vector MinScale;
var Vector MaxScale;
var float SwayScale;

cpptext
{
	virtual FPrimitiveSceneProxy* CreateSceneProxy();
	virtual void UpdateBounds();
	virtual void InvalidateLightingCache();
	virtual void GetUsedMaterials(TArray<UMaterialInterface*>& OutMaterials) const;
}

defaultproperties
{
	bForceDirectLightMap=true
	bAcceptsLights=true
	bUsePrecomputedShadows=true
}
