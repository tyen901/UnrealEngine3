class CullDistanceVolume extends Volume
	native
	placeable
	hidecategories(Navigation, Object, Movement, Display, Advanced, Attachment, Collision, Volume);

struct native CullDistanceSizePair
{
	var() float Size;
	var() float CullDistance;

	structdefaultproperties
	{
		Size=0.0000000
		CullDistance=0.0000000
	}
};

var() array<CullDistanceSizePair> CullDistances;
var() bool bEnabled;

defaultproperties
{
	Begin Object Name=BrushComponent0
		CollideActors=false
		BlockNonZeroExtent=false
	End Object
	CullDistances=((Size=0.0,CullDistance=0.0),(Size=10000.0,CullDistance=0.0))
	bEnabled=true
	BrushComponent=BrushComponent0
	bCollideActors=false
	Components=(BrushComponent0)
	CollisionComponent=BrushComponent0
	SupportedEvents=()
}
