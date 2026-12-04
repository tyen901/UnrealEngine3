class DecalComponent extends PrimitiveComponent
	native(Decal)
	hidecategories(Collision,Object,Physics,PrimitiveComponent)
	editinlinenew;

struct native DecalReceiver
{
	var export editinline const PrimitiveComponent Component;
	var native const Pointer RenderData{class FDecalRenderData};

	structdefaultproperties
	{
		Component=None
	}
};

enum EFilterMode
{
	FM_None,
	FM_Ignore,
	FM_Affect
};

var(Decal) public{private} MaterialInterface DecalMaterial;
var(Decal) float Width;
var(Decal) float Height;
var(Decal) float TileX;
var(Decal) float TileY;
var(Decal) float OffsetX;
var(Decal) float OffsetY;
var(Decal) float DecalRotation;
var float FieldOfView;
var(Decal) float NearPlane;
var(Decal) float FarPlane;
var Vector Location;
var Rotator Orientation;
var Vector HitLocation;
var Vector HitNormal;
var Vector HitTangent;
var Vector HitBinormal;
var(Decal) bool bNoClip;
var const bool bStaticDecal;
var(DecalRender) bool bNeverCull;
var(DecalFilter) bool bProjectOnBackfaces;
var(DecalFilter) bool bProjectOnHidden;
var(DecalFilter) bool bProjectOnBSP;
var(DecalFilter) bool bProjectOnStaticMeshes;
var(DecalFilter) bool bProjectOnSkeletalMeshes;
var(DecalFilter) bool bProjectOnTerrain;
var bool bFlipBackfaceDirection;
var export editinline transient PrimitiveComponent HitComponent;
var transient name HitBone;
var transient int HitNodeIndex;
var transient int HitLevelIndex;
var private transient const array<int> HitNodeIndices;
var private noimport duplicatetransient const array<DecalReceiver> DecalReceivers;
var private noimport native transient duplicatetransient const array<Pointer> StaticReceivers{class FStaticReceiverData};
var native transient duplicatetransient const Pointer ReleaseResourcesFence{FRenderCommandFence};
var private transient array<Plane> Planes;
var(DecalRender) float DepthBias;
var(DecalRender) float SlopeScaleDepthBias;
var(DecalRender) int SortOrder;
var(DecalRender) float BackfaceAngle;
var(DecalFilter) EFilterMode FilterMode;
var(DecalFilter) array<Actor> Filter;
var(DecalFilter) export editinline array<PrimitiveComponent> ReceiverImages;

native final function ResetToDefaults();

defaultproperties
{
	Width=200.0
	Height=200.0
	TileX=1
	TileY=1
	FieldOfView=80.0
	FarPlane=300.0
	bProjectOnBSP=true
	bProjectOnStaticMeshes=true
	bProjectOnSkeletalMeshes=true
	bProjectOnTerrain=true
	HitNodeIndex=-1
	HitLevelIndex=-1
	DepthBias=-0.00006
	BackfaceAngle=0.001
	bCastDynamicShadow=false
	bAcceptsDynamicLights=false
}
