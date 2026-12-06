class FluidSurfaceComponent extends PrimitiveComponent
	native(Fluid)
	editinlinenew;

var() MaterialInterface FluidMaterial;
var() float FluidSpeed;
var() float FluidDamping;
var() float HeightScale;
var() float GridSpacing;
var() bool bAnimate;
var() bool bDrawNormals;
var() bool bTestRipple;
var() float TestRippleSpeed;
var() float TestRippleStrength;
var() float TestRippleRadius;
var transient float TestRippleAngle;
var native transient pointer FluidSurfaceInfo{class FFluidSurfaceInfo};

cpptext
{
	UFluidSurfaceComponent();
	virtual void PreEditChange(UProperty* PropertyAboutToChange);
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
	virtual void FinishDestroy();
	virtual void Attach();
	virtual void Tick(FLOAT DeltaTime);
	virtual void UpdateBounds();
	virtual FPrimitiveSceneProxy* CreateSceneProxy();
}

defaultproperties
{
	FluidSpeed=100.0
	FluidDamping=0.1
	HeightScale=1.0
	GridSpacing=6.0
	bAnimate=true
	TestRippleSpeed=1.0
	TestRippleStrength=10.0
	TestRippleRadius=400.0
	bTickInEditor=true
}
