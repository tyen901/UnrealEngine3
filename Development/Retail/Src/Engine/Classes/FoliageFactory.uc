class FoliageFactory extends Volume
	native
	placeable;

struct native FoliageMesh
{
	var() StaticMesh InstanceStaticMesh;
	var() MaterialInterface Material;
	var() float MaxDrawRadius;
	var() float MinTransitionRadius;
	var() Vector MinScale;
	var() Vector MaxScale;
	var() float SwayScale;
	var() int Seed;
	var() float SurfaceAreaPerInstance;
	var() bool bCreateInstancesOnBSP;
	var() bool bCreateInstancesOnStaticMeshes;
	var() bool bCreateInstancesOnTerrain;
	var export editinline FoliageComponent Component;

	structdefaultproperties
	{
		MaxDrawRadius=2000.0
		MinScale=(X=1.0,Y=1.0,Z=1.0)
		MaxScale=(X=1.0,Y=1.0,Z=1.0)
		SwayScale=1.0
		SurfaceAreaPerInstance=1000.0
		bCreateInstancesOnBSP=true
		bCreateInstancesOnStaticMeshes=true
		bCreateInstancesOnTerrain=true
	}
};

var() const array<FoliageMesh> Meshes;
var() const float VolumeFalloffRadius;
var() const float VolumeFalloffExponent;
var() const float SurfaceDensityUpFacing;
var() const float SurfaceDensityDownFacing;
var() const float SurfaceDensitySideFacing;
var() const float FacingFalloffExponent;
var() const int MaxInstanceCount;

cpptext
{
	virtual void PostLoad();
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
	virtual void PostEditMove(UBOOL bFinished);

private:
	void RegenerateFoliage();
}

defaultproperties
{
	Begin Object Name=BrushComponent0
		CollideActors=false
		BlockNonZeroExtent=false
	End Object

	bHidden=false
	bMovable=false
	VolumeFalloffExponent=1.0
	SurfaceDensityUpFacing=1.0
	SurfaceDensityDownFacing=1.0
	SurfaceDensitySideFacing=1.0
	FacingFalloffExponent=2.0
	MaxInstanceCount=10000
}
