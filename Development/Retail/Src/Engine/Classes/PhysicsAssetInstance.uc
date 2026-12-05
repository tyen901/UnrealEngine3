class PhysicsAssetInstance extends Object
	hidecategories(Object)
	native(Physics);

var const transient Actor Owner;
var const transient int RootBodyIndex;
var const instanced array<RB_BodyInstance> Bodies;
var const instanced array<RB_ConstraintInstance> Constraints;
var const native Map_Mirror CollisionDisableTable{TMap<FRigidBodyIndexPair,UBOOL>};
var const float LinearSpringScale;
var const float LinearDampingScale;
var const float LinearForceLimitScale;
var const float AngularSpringScale;
var const float AngularDampingScale;
var const float AngularForceLimitScale;

cpptext
{
	virtual void Serialize(FArchive& Ar);
	void InitInstance(class USkeletalMeshComponent* SkelComp, class UPhysicsAsset* PhysAsset, UBOOL bFixed, FRBPhysScene* InRBScene);
	UBOOL TermInstance(FRBPhysScene* Scene);
	void TermBodiesBelow(FName ParentBoneName, class USkeletalMeshComponent* SkelComp);
	void EnableCollisionBodiesBelow(UBOOL bEnable, FName ParentBoneName, class USkeletalMeshComponent* SkelComp);
	void DisableCollision(class URB_BodyInstance* BodyA, class URB_BodyInstance* BodyB);
	void EnableCollision(class URB_BodyInstance* BodyA, class URB_BodyInstance* BodyB);
}

final native function SetLinearDriveScale(float InLinearSpringScale, float InLinearDampingScale, float InLinearForceLimitScale);
final native function SetAngularDriveScale(float InAngularSpringScale, float InAngularDampingScale, float InAngularForceLimitScale);
final native function SetAllMotorsAngularDriveStrength(float InAngularSpringStrength, float InAngularDampingStrength, float InAngularForceLimitStrength, SkeletalMeshComponent SkelMeshComp);
final native function float GetTotalMassBelowBone(name InBoneName, PhysicsAsset InAsset, SkeletalMesh InSkelMesh);
final native function SetAllBodiesFixed(bool bNewFixed);
final native function SetNamedBodiesFixed(bool bNewFixed, array<name> BoneNames, SkeletalMeshComponent SkelMesh, optional bool bSetOtherBodiesToComplement);
final native function SetAllMotorsAngularPositionDrive(bool bEnableSwingDrive, bool bEnableTwistDrive);
final native function SetNamedMotorsAngularPositionDrive(bool bEnableSwingDrive, bool bEnableTwistDrive, array<name> BoneNames, SkeletalMeshComponent SkelMeshComp, optional bool bSetOtherBodiesToComplement);
final native function SetAllMotorsAngularDriveParams(float InSpring, float InDamping, float InForceLimit);
final native function SetNamedRBBoneSprings(bool bEnable, array<name> BoneNames, float InBoneLinearSpring, float InBoneAngularSpring, SkeletalMeshComponent SkelMeshComp);
final native function SetNamedBodiesBlockRigidBody(bool bNewBlockRigidBody, array<name> BoneNames, SkeletalMeshComponent SkelMesh);
final native function SetFullAnimWeightBonesFixed(bool bNewFixed, SkeletalMeshComponent SkelMesh);
final native function RB_BodyInstance FindBodyInstance(name BodyName, PhysicsAsset InAsset);
final native function RB_ConstraintInstance FindConstraintInstance(name ConName, PhysicsAsset InAsset);

defaultproperties
{
	LinearSpringScale=1.0
	LinearDampingScale=1.0
	LinearForceLimitScale=1.0
	AngularSpringScale=1.0
	AngularDampingScale=1.0
	AngularForceLimitScale=1.0
}
