class MorphNodePose extends MorphNodeBase
	native(Anim)
	hidecategories(Object);

var transient MorphTarget Target;
var() name MorphName;
var() float Weight;

native final function SetMorphTarget(name MorphTargetName);

defaultproperties
{
	Weight=1.0
}
