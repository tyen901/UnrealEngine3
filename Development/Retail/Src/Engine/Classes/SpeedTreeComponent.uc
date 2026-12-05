class SpeedTreeComponent extends PrimitiveComponent
	native(SpeedTree)
	autoexpandcategories(Collision,Rendering,Lighting)
	hidecategories(Object)
	editinlinenew;

var(SpeedTree) const SpeedTree SpeedTree;
var(SpeedTree) bool bUseLeaves;
var(SpeedTree) bool bUseBranches;
var(SpeedTree) bool bUseFronds;
var(SpeedTree) bool bUseBillboards;
var(SpeedTree) float LodNearDistance;
var(SpeedTree) float LodFarDistance;
var(SpeedTree) float LodLevelOverride;
var(SpeedTree) MaterialInterface BranchMaterial;
var(SpeedTree) MaterialInterface FrondMaterial;
var(SpeedTree) MaterialInterface LeafMaterial;
var(SpeedTree) MaterialInterface BillboardMaterial;

var private editoronly Texture2D SpeedTreeIcon;

struct native SpeedTreeStaticLight
{
	var private const Guid Guid;
	var private const ShadowMap1D BranchAndFrondShadowMap;
	var private const ShadowMap1D LeafMeshShadowMap;
	var private const ShadowMap1D LeafCardShadowMap;
	var private const ShadowMap1D BillboardShadowMap;
};

struct native LightMapRef
{
	var native const pointer Reference{class FLightMap};
};

var private const array<SpeedTreeStaticLight> StaticLights;
var native private const LightMapRef BranchAndFrondLightMap;
var native private const LightMapRef LeafMeshLightMap;
var native private const LightMapRef LeafCardLightMap;
var native private const LightMapRef BillboardLightMap;
var native private const Matrix RotationOnlyMatrix;
var native private const float WindMatrixOffset;

cpptext
{
	USpeedTreeComponent();
	virtual UBOOL IsValidComponent() const;
	virtual void Serialize(FArchive& Ar);
	virtual void PostLoad();
	virtual void PostEditUndo();

private:
	void InitLightMapResources();
}

defaultproperties
{
	bUseLeaves=TRUE
	bUseBranches=TRUE
	bUseFronds=TRUE
	bUseBillboards=TRUE
	LodNearDistance=500.0
	LodFarDistance=3000.0
	LodLevelOverride=1.0
	SpeedTreeIcon=Texture2D'EditorResources.SpeedTreeLogo'
	bUseAsOccluder=TRUE
	CastShadow=TRUE
	bAcceptsLights=TRUE
	bUsePrecomputedShadows=TRUE
	CollideActors=TRUE
	BlockActors=TRUE
	BlockZeroExtent=TRUE
	BlockNonZeroExtent=TRUE
	BlockRigidBody=TRUE
}
