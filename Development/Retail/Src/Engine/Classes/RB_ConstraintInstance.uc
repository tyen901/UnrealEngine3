class RB_ConstraintInstance extends Object
	hidecategories(Object)
	native(Physics);

var const transient Actor Owner;
var const transient PrimitiveComponent OwnerComponent;
var const int ConstraintIndex;
var native const int SceneIndex;
var native const bool bInHardware;
var(Linear) const bool bLinearXPositionDrive;
var(Linear) const bool bLinearXVelocityDrive;
var(Linear) const bool bLinearYPositionDrive;
var(Linear) const bool bLinearYVelocityDrive;
var(Linear) const bool bLinearZPositionDrive;
var(Linear) const bool bLinearZVelocityDrive;
var(Angular) const bool bSwingPositionDrive;
var(Angular) const bool bSwingVelocityDrive;
var(Angular) const bool bTwistPositionDrive;
var(Angular) const bool bTwistVelocityDrive;
var(Angular) const bool bAngularSlerpDrive;
var bool bTerminated;
var const native pointer ConstraintData{class NxJoint};
var(Linear) const vector LinearPositionTarget;
var(Linear) const vector LinearVelocityTarget;
var(Linear) const float LinearDriveSpring;
var(Linear) const float LinearDriveDamping;
var(Linear) const float LinearDriveForceLimit;
var(Angular) const quat AngularPositionTarget;
var(Angular) const vector AngularVelocityTarget;
var(Angular) const float AngularDriveSpring;
var(Angular) const float AngularDriveDamping;
var(Angular) const float AngularDriveForceLimit;
var const native private pointer DummyKinActor;

cpptext
{
	virtual void FinishDestroy();

	UBOOL TermConstraint(FRBPhysScene* Scene, UBOOL bFireBrokenEvent);

	void CopyInstanceParamsFrom(class URB_ConstraintInstance* fromInstance);
	UPhysicsAssetInstance* GetPhysicsAssetInstance();
}

final native function InitConstraint(PrimitiveComponent PrimComp1, PrimitiveComponent PrimComp2, RB_ConstraintSetup Setup, float Scale, Actor InOwner, PrimitiveComponent InPrimComp, bool bMakeKinForBody1);
final native noexport function TermConstraint();
final native function vector GetConstraintLocation();
final native function SetLinearPositionDrive(bool bEnableXDrive, bool bEnableYDrive, bool bEnableZDrive);
final native function SetLinearVelocityDrive(bool bEnableXDrive, bool bEnableYDrive, bool bEnableZDrive);
final native function SetAngularPositionDrive(bool bEnableSwingDrive, bool bEnableTwistDrive);
final native function SetAngularVelocityDrive(bool bEnableSwingDrive, bool bEnableTwistDrive);
final native function SetLinearPositionTarget(vector InPosTarget);
final native function SetLinearVelocityTarget(vector InVelTarget);
final native function SetLinearDriveParams(float InSpring, float InDamping, float InForceLimit);
final native function SetAngularPositionTarget(const out quat InPosTarget);
final native function SetAngularVelocityTarget(vector InVelTarget);
final native function SetAngularDriveParams(float InSpring, float InDamping, float InForceLimit);
final native function SetAngularDOFLimitScale(float InSwing1LimitScale, float InSwing2LimitScale, float InTwistLimitScale, RB_ConstraintSetup InSetup);
final native function SetLinearLimitSize(float NewLimitSize);
final native function MoveKinActorTransform(out matrix NewTM);

defaultproperties
{
	LinearDriveSpring=50.0
	LinearDriveDamping=1.0
	AngularPositionTarget=(W=1.0)
	AngularDriveSpring=50.0
	AngularDriveDamping=1.0
}
