#pragma once

#if UE3_RETAIL_TD

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

struct FFoliageInstanceBase
{
	FVector Location;
	FVector XAxis;
	FVector YAxis;
	FVector ZAxis;
};

struct FGatheredFoliageInstance : FFoliageInstanceBase
{
	FColor StaticLighting[4];
};

class UFoliageComponent : public UPrimitiveComponent
{
public:
	TArrayNoInit<FGatheredFoliageInstance> Instances;
	TArrayNoInit<FGuid> StaticallyRelevantLights;
	TArrayNoInit<FGuid> StaticallyIrrelevantLights;
	FLOAT DirectionalStaticLightingScale[3];
	FLOAT SimpleStaticLightingScale[3];
	UStaticMesh* InstanceStaticMesh;
	UMaterialInterface* Material;
	FLOAT MaxDrawRadius;
	FLOAT MinTransitionRadius;
	FVector MinScale;
	FVector MaxScale;
	FLOAT SwayScale;

	DECLARE_CLASS(UFoliageComponent, UPrimitiveComponent, 0, Engine)

	virtual FPrimitiveSceneProxy* CreateSceneProxy();
	virtual void UpdateBounds();
	virtual void InvalidateLightingCache();
	virtual void GetUsedMaterials(TArray<UMaterialInterface*>& OutMaterials) const;
};

struct FFoliageMesh
{
	UStaticMesh* InstanceStaticMesh;
	UMaterialInterface* Material;
	FLOAT MaxDrawRadius;
	FLOAT MinTransitionRadius;
	FVector MinScale;
	FVector MaxScale;
	FLOAT SwayScale;
	INT Seed;
	FLOAT SurfaceAreaPerInstance;
	BITFIELD bCreateInstancesOnBSP : 1;
	BITFIELD bCreateInstancesOnStaticMeshes : 1;
	BITFIELD bCreateInstancesOnTerrain : 1;
	UFoliageComponent* Component;
};

class AFoliageFactory : public AVolume
{
public:
	TArrayNoInit<FFoliageMesh> Meshes;
	FLOAT VolumeFalloffRadius;
	FLOAT VolumeFalloffExponent;
	FLOAT SurfaceDensityUpFacing;
	FLOAT SurfaceDensityDownFacing;
	FLOAT SurfaceDensitySideFacing;
	FLOAT FacingFalloffExponent;
	INT MaxInstanceCount;

	DECLARE_CLASS(AFoliageFactory, AVolume, 0, Engine)

	virtual void PostLoad();
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
	virtual void PostEditMove(UBOOL bFinished);

private:
	void RegenerateFoliage();
};

#endif
