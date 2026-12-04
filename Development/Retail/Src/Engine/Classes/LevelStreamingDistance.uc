class LevelStreamingDistance extends LevelStreaming
	native;

var() vector Origin;
var() float MaxDistance;

cpptext
{
	virtual UBOOL ShouldBeLoaded(const FVector& ViewLocation);
}
