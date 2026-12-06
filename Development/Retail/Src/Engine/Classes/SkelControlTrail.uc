class SkelControlTrail extends SkelControlBase
	native
	hidecategories(Object);

var(Trail) int ChainLength;
var(Trail) Object.EAxis ChainBoneAxis;
var(Trail) bool bInvertChainBoneAxis;
var(Trail) bool bLimitStretch;
var bool bHadValidStrength;
var(Trail) float TrailRelaxation;
var(Trail) float StretchLimit;
var float ThisTimstep;
var transient array<Vector> TrailBoneLocations;

defaultproperties
{
	ChainLength=2
	ChainBoneAxis=AXIS_X
	TrailRelaxation=10.0000000
}
