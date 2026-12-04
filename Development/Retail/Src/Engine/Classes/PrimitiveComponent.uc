class PrimitiveComponent extends ActorComponent
	dependson(Scene,LightComponent)
	native(Mesh)
	noexport
	abstract;

struct MaterialViewRelevance
{
	var bool bOpaque;
	var bool bTranslucent;
	var bool bDistortion;
	var bool bLit;
	var bool bUsesSceneColor;

	structdefaultproperties
	{
		bOpaque=false
		bTranslucent=false
		bDistortion=false
		bLit=false
		bUsesSceneColor=false
	}
};

enum ERBCollisionChannel
{
	RBCC_Default,
	RBCC_Nothing,
	RBCC_Pawn,
	RBCC_Vehicle,
	RBCC_Water,
	RBCC_GameplayPhysics,
	RBCC_EffectPhysics,
	RBCC_Untitled1,
	RBCC_Untitled2,
	RBCC_Untitled3,
	RBCC_Untitled4,
	RBCC_Cloth,
	RBCC_FluidDrain
};

struct RBCollisionChannelContainer
{
	var() const bool Default;
	var const bool Nothing;
	var() const bool Pawn;
	var() const bool Vehicle;
	var() const bool Water;
	var() const bool GameplayPhysics;
	var() const bool EffectPhysics;
	var() const bool Untitled1;
	var() const bool Untitled2;
	var() const bool Untitled3;
	var() const bool Untitled4;
	var() const bool Cloth;
	var() const bool FluidDrain;

	structdefaultproperties
	{
		Default=false
		Nothing=false
		Pawn=false
		Vehicle=false
		Water=false
		GameplayPhysics=false
		EffectPhysics=false
		Untitled1=false
		Untitled2=false
		Untitled3=false
		Untitled4=false
		Cloth=false
		FluidDrain=false
	}
};

enum ERadialImpulseFalloff
{
	RIF_Constant,
	RIF_Linear
};

var private native transient const Pointer SceneInfo{FPrimitiveSceneInfo};
var private native const int DetachFence;
var native transient const float LocalToWorldDeterminant;
var native transient const Matrix LocalToWorld;
var native transient const int MotionBlurInfoIndex;
var private noimport native const array<Pointer> DecalList{class FDecalInteraction};
var native transient const int Tag;
var export editinline const PrimitiveComponent ShadowParent;
var export editinline transient const FogVolumeDensityComponent FogVolumeComponent;
var native transient const BoxSphereBounds Bounds;
var export editinline const LightEnvironmentComponent LightEnvironment;
var(Rendering) private noexport const float CullDistance;
var(Rendering) editconst float CachedCullDistance;
var(Rendering) const ESceneDepthPriorityGroup DepthPriorityGroup;
var const ESceneDepthPriorityGroup ViewOwnerDepthPriorityGroup;
var(Rendering) const EDetailMode DetailMode;
var(Rendering) float MotionBlurScale;
var const bool bUseViewOwnerDepthPriorityGroup;
var(Rendering) const bool bAllowCullDistanceVolume;
var(Rendering) const bool HiddenGame;
var(Rendering) const bool HiddenEditor;
var bool bOwnerNoSeeWithShadow;
var bool bRenderInLiteMirror;
var bool bForceOcclusionTest;
var const bool bIsTransparentToPlayerAndAI;
var const bool bDenyHandMoves;
var const bool bDenyFootMoves;
var(Rendering) const bool bOwnerNoSee;
var(Rendering) const bool bOnlyOwnerSee;
var(Rendering) const bool bIgnoreOwnerHidden;
var(Rendering) bool bUseAsOccluder;
var(Rendering) bool bUseAsOccluderAlways;
var(Rendering) bool bAllowApproximateOcclusion;
var(Rendering) const bool bForceMipStreaming;
var(Rendering) const bool bAcceptsDecals;
var(Rendering) const bool bAcceptsDecalsDuringGameplay;
var native transient const bool bIsRefreshingDecals;
var(Rendering) const bool bAcceptsFoliage;
var(Rendering) int TranslucencySortPriority;
var(Lighting) bool CastShadow;
var(Lighting) const bool bForceDirectLightMap;
var(Lighting) bool bCastDynamicShadow;
var(Lighting) bool bCastHiddenShadow;
var(Lighting) const bool bAcceptsLights;
var(Lighting) const bool bAcceptsDynamicLights;
var(Lighting) const LightingChannelContainer LightingChannels;
var(Lighting) const bool bUsePrecomputedShadows;
var(Lighting) bool bCullModulatedShadowOnBackfaces;
var const bool CollideActors;
var const bool BlockActors;
var const bool BlockZeroExtent;
var const bool BlockNonZeroExtent;
var(Collision) const bool BlockRigidBody;
var const bool RigidBodyIgnorePawns;
var(Collision) const ERBCollisionChannel RBChannel;
var(Collision) const RBCollisionChannelContainer RBCollideWithChannels;
var(Physics) const bool bDisableAllRigidBody;
var(Physics) const bool bNotifyRigidBodyCollision;
var(Physics) const bool bFluidDrain;
var(Physics) const bool bFluidTwoWay;
var(Physics) bool bIgnoreRadialImpulse;
var(Physics) bool bIgnoreRadialForce;
var(Physics) bool bIgnoreForceField;
var(Physics) const bool bUseCompartment;
var private const bool AlwaysLoadOnClient;
var private const bool AlwaysLoadOnServer;
var() bool bIgnoreHiddenActorsMembership;
var native transient const bool bWasSNFiltered;
var native transient const array<int> OctreeNodes;
var(Physics) const PhysicalMaterial PhysMaterialOverride;
var native const RB_BodyInstance BodyInstance;
var(Physics) byte RBDominanceGroup;
var native transient const Matrix CachedParentToWorld;
var() const Vector Translation;
var() const Rotator Rotation;
var() const float Scale;
var() const Vector Scale3D;
var() const bool AbsoluteTranslation;
var() const bool AbsoluteRotation;
var() const bool AbsoluteScale;
var transient const float LastSubmitTime;
var transient float LastRenderTime;
var transient bool PendingRenderCommandExecution;
var float ScriptRigidBodyCollisionThreshold;

native final function AddImpulse(Vector Impulse, optional Vector Position, optional name BoneName, optional bool bVelChange);
native final function AddRadialImpulse(Vector Origin, float Radius, float Strength, ERadialImpulseFalloff Falloff, optional bool bVelChange);
native final function AddForce(Vector Force, optional Vector Position, optional name BoneName);
native final function AddRadialForce(Vector Origin, float Radius, float Strength, ERadialImpulseFalloff Falloff);
native final function SetRBLinearVelocity(Vector NewVel, optional bool bAddToCurrent);
native final function SetRBAngularVelocity(Vector NewAngVel, optional bool bAddToCurrent);
native final function SetRBPosition(Vector NewPos, optional name BoneName);
native final function SetRBRotation(Rotator NewRot, optional name BoneName);
native final function WakeRigidBody(optional name BoneName);
native final function PutRigidBodyToSleep(optional name BoneName);
native final function bool RigidBodyIsAwake(optional name BoneName);
native final function SetBlockRigidBody(bool bNewBlockRigidBody);
native final function SetRBCollidesWithChannel(ERBCollisionChannel Channel, bool bNewCollides);
native final function SetRBChannel(ERBCollisionChannel Channel);
native final function SetNotifyRigidBodyCollision(bool bNewNotifyRigidBodyCollision);
native final function SetPhysMaterialOverride(PhysicalMaterial NewPhysMaterial);
native final function RB_BodyInstance GetRootBodyInstance();
native final function SetRBDominanceGroup(byte InDomGroup);
native final function SetHidden(bool NewHidden);
native final function SetOwnerNoSee(bool bNewOwnerNoSee);
native final function SetOnlyOwnerSee(bool bNewOnlyOwnerSee);
native final function SetOwnerNoSeeWithShadow(bool bNewOwnerNoSeeWithShadow);
native final function SetIgnoreOwnerHidden(bool bNewIgnoreOwnerHidden);
native final function SetShadowParent(PrimitiveComponent NewShadowParent);
native final function SetLightEnvironment(LightEnvironmentComponent NewLightEnvironment);
native final function SetCullDistance(float NewCullDistance);
native final function SetLightingChannels(LightingChannelContainer NewLightingChannels);
native final function SetDepthPriorityGroup(ESceneDepthPriorityGroup NewDepthPriorityGroup);
native final function SetViewOwnerDepthPriorityGroup(bool bNewUseViewOwnerDepthPriorityGroup, ESceneDepthPriorityGroup NewViewOwnerDepthPriorityGroup);
native final function SetTraceBlocking(bool NewBlockZeroExtent, bool NewBlockNonZeroExtent);
native final function SetActorCollision(bool NewCollideActors, bool NewBlockActors);
native function SetTranslation(Vector NewTranslation);
native function SetRotation(Rotator NewRotation);
native function SetScale(float NewScale);
native function SetScale3D(Vector NewScale3D);
native function SetAbsolute(optional bool NewAbsoluteTranslation, optional bool NewAbsoluteRotation, optional bool NewAbsoluteScale);
final function Vector GetPosition()
{
	local vector Position;

	Position.X = LocalToWorld.WPlane.X;
	Position.Y = LocalToWorld.WPlane.Y;
	Position.Z = LocalToWorld.WPlane.Z;
	return Position;
}
native final function Rotator GetRotation();

defaultproperties
{
	DepthPriorityGroup=SDPG_World
	MotionBlurScale=1.0
	bAllowCullDistanceVolume=true
	bAcceptsDecalsDuringGameplay=true
	bAcceptsFoliage=true
	bCastDynamicShadow=true
	bAcceptsDynamicLights=true
	AlwaysLoadOnClient=true
	AlwaysLoadOnServer=true
	RBDominanceGroup=15
	Scale=1.0
	Scale3D=(X=1,Y=1,Z=1)
}
