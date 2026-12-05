#if !ENUMS_ONLY && !defined(NAMES_ONLY) && !defined(INCLUDED_ENGINE_FLUID_CLASSES)
#define INCLUDED_ENGINE_FLUID_CLASSES 1

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UFluidSurfaceComponent : public UPrimitiveComponent
{
public:
	//## BEGIN PROPS FluidSurfaceComponent
	UMaterialInterface* FluidMaterial;
	FLOAT FluidSpeed;
	FLOAT FluidDamping;
	FLOAT HeightScale;
	FLOAT GridSpacing;
	BITFIELD bAnimate:1;
	BITFIELD bDrawNormals:1;
	BITFIELD bTestRipple:1;
	FLOAT TestRippleSpeed;
	FLOAT TestRippleStrength;
	FLOAT TestRippleRadius;
	FLOAT TestRippleAngle;
	class FFluidSurfaceInfo* FluidSurfaceInfo;
	//## END PROPS FluidSurfaceComponent
	DECLARE_CLASS(UFluidSurfaceComponent,UPrimitiveComponent,0,Engine)

	UFluidSurfaceComponent();
	virtual void PreEditChange(UProperty* PropertyAboutToChange);
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
	virtual void FinishDestroy();
	virtual void Attach();
	virtual void Tick(FLOAT DeltaTime);
	virtual void UpdateBounds();
	virtual FPrimitiveSceneProxy* CreateSceneProxy();
};

class AFluidSurfaceActor : public AActor
{
public:
	//## BEGIN PROPS FluidSurfaceActor
	UFluidSurfaceComponent* Fluid;
	//## END PROPS FluidSurfaceActor
	DECLARE_CLASS(AFluidSurfaceActor,AActor,0,Engine)
};

#undef DECLARE_CLASS
#undef DECLARE_ABSTRACT_CLASS
#undef DECLARE_CASTED_CLASS
#undef DECLARE_CASTED_ABSTRACT_CLASS
#endif
