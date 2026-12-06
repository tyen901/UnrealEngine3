class SkelControlWheel extends SkelControlSingleBone
	native
	hidecategories(Object, Translation, Rotation);

var(Wheel) transient float WheelDisplacement;
var(Wheel) float WheelMaxRenderDisplacement;
var(Wheel) transient float WheelRoll;
var(Wheel) Object.EAxis WheelRollAxis;
var(Wheel) Object.EAxis WheelSteeringAxis;
var(Wheel) transient float WheelSteering;
var(Wheel) bool bInvertWheelRoll;
var(Wheel) bool bInvertWheelSteering;

defaultproperties
{
	WheelMaxRenderDisplacement=50.0000000
	WheelRollAxis=AXIS_X
	WheelSteeringAxis=AXIS_Z
	bApplyTranslation=true
	bAddTranslation=true
	bApplyRotation=true
	bAddRotation=true
	BoneTranslationSpace=BCS_BoneSpace
	BoneRotationSpace=BCS_BoneSpace
	bIgnoreWhenNotRendered=true
}
