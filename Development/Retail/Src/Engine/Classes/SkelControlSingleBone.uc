class SkelControlSingleBone extends SkelControlBase
	native(Anim)
	hidecategories(Object);

var(Adjustments) bool bApplyTranslation;
var(Translation) bool bAddTranslation;
var(Adjustments) bool bApplyRotation;
var(Rotation) bool bAddRotation;
var(Translation) Vector BoneTranslation;
var(Translation) EBoneControlSpace BoneTranslationSpace;
var(Rotation) EBoneControlSpace BoneRotationSpace;
var(Translation) name TranslationSpaceBoneName;
var(Rotation) Rotator BoneRotation;
var(Rotation) name RotationSpaceBoneName;
