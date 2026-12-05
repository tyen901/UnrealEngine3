class SoundNodeRandom extends SoundNode
	native(Sound)
	editinlinenew
	hidecategories(Object);

var() editfixedsize array<float> Weights;
var() bool bRandomizeWithoutReplacement;
var transient array<bool> HasBeenUsed;
var transient int NumRandomUsed;

defaultproperties
{
	bRandomizeWithoutReplacement=True
}
