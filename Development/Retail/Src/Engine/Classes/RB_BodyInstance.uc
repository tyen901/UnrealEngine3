class RB_BodyInstance extends Object
	hidecategories(Object)
	native(Physics);

var const transient PrimitiveComponent OwnerComponent;
var const int BodyIndex;
var vector Velocity;
var vector PreviousVelocity;
var native const int SceneIndex;
var native const pointer BodyData;
var native const pointer BoneSpring;
var native const pointer BoneSpringKinActor;
var(BoneSpring) bool bEnableBoneSpringLinear;
var(BoneSpring) bool bEnableBoneSpringAngular;
var(BoneSpring) bool bDisableOnOverextension;
var(BoneSpring) bool bTeleportOnOverextension;
var(BoneSpring) bool bUseKinActorForBoneSpring;
var(BoneSpring) bool bMakeSpringToBaseCollisionComponent;
var(Physics) const bool bOnlyCollideWithPawns;
var(Physics) const bool bEnableCollisionResponse;
var(Physics) const bool bPushBody;
var(BoneSpring) const float BoneLinearSpring;
var(BoneSpring) const float BoneLinearDamping;
var(BoneSpring) const float BoneAngularSpring;
var(BoneSpring) const float BoneAngularDamping;
var(BoneSpring) float OverextensionThreshold;
var() float CustomGravityFactor;
var transient float LastEffectPlayedTime;
var(Physics) const PhysicalMaterial PhysMaterialOverride;

cpptext
{
	virtual void FinishDestroy();

	void InitBody(class URB_BodySetup* setup, const FMatrix& transform, const FVector& Scale3D, UBOOL bFixed, UPrimitiveComponent* PrimComp, FRBPhysScene* InRBScene);
	UBOOL TermBody(FRBPhysScene* Scene);

	FVector GetCOMPosition();
	void DrawCOMPosition( FPrimitiveDrawInterface* PDI, FLOAT COMRenderSize, const FColor& COMRenderColor );

	void CopyBodyInstancePropertiesFrom(URB_BodyInstance* FromInst);
	FLOAT GetBodyMass();
	UPhysicsAssetInstance* GetPhysicsAssetInstance();
	FVector GetUnrealWorldVelocityAtPoint(FVector Point);
	void UpdateMassProperties(class URB_BodySetup* Setup);

	UPhysicalMaterial* GetPhysicalMaterial();

#if WITH_NOVODEX
	class NxActor* GetNxActor();
#endif
#if UE3_GENERIC_EDITOR || WITH_NOVODEX
	void UpdatePhysMaterialOverride();
#endif
}

final native function SetFixed(bool bNewFixed);
final native function bool IsFixed();
final native function bool IsValidBodyInstance();
final native function matrix GetUnrealWorldTM();
final native function vector GetUnrealWorldVelocity();
final native function vector GetUnrealWorldAngularVelocity();
final native function EnableBoneSpring(bool bInEnableLinear, bool bInEnableAngular, const out matrix InBoneTarget);
final native function SetBoneSpringParams(float InLinearSpring, float InLinearDamping, float InAngularSpring, float InAngularDamping);
final native function SetBoneSpringTarget(const out matrix InBoneTarget, bool bTeleport);
final native function SetBlockRigidBody(bool bNewBlockRigidBody);
final native function SetPhysMaterialOverride( PhysicalMaterial NewPhysMaterial );
final native function EnableCollisionResponse(bool bEnableResponse);

defaultproperties
{
	bEnableCollisionResponse=true
	BoneLinearSpring=10.0
	BoneLinearDamping=0.1
	BoneAngularSpring=1.0
	BoneAngularDamping=0.1
	CustomGravityFactor=1.0
}
