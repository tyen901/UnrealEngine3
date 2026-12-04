class SkelControlBase extends Object
	native(Anim)
	abstract
	hidecategories(Object);

enum EBoneControlSpace
{
	BCS_WorldSpace,
	BCS_ActorSpace,
	BCS_ComponentSpace,
	BCS_ParentBoneSpace,
	BCS_BoneSpace,
	BCS_OtherBoneSpace
};

var const transient export editinline SkeletalMeshComponent SkelComponent;
var(Controller) name ControlName;
var(Controller) float ControlStrength;
var(Controller) float BlendInTime;
var(Controller) float BlendOutTime;
var float StrengthTarget;
var float BlendTimeToGo;
var(Controller) bool bSetStrengthFromAnimNode;
var transient bool bInitializedCachedNodeList;
var(Controller) bool bPropagateSetActive;
var(SkelControlBase) bool bIgnoreWhenNotRendered;
var(SkelControlBase) bool bEnableEaseInOut;
var(Controller) array<name> StrengthAnimNodeNameList;
var transient array<AnimNode> CachedNodeList;
var(Controller) float BoneScale;
var int ControlTickTag;
var(Controller) int IgnoreAtOrAboveLOD;
var SkelControlBase NextControl;
var int ControlPosX;
var int ControlPosY;
var int DrawWidth;

native final function SetSkelControlActive(bool bInActive);

native final function SetSkelControlStrength(float NewStrength, float InBlendTime);

defaultproperties
{
	ControlStrength=1.0
	BlendInTime=0.2
	BlendOutTime=0.2
	StrengthTarget=1.0
	BoneScale=1.0
	IgnoreAtOrAboveLOD=1000
}
