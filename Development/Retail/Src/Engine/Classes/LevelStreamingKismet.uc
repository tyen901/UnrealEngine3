class LevelStreamingKismet extends LevelStreaming
	native;

cpptext
{
	virtual UBOOL ShouldBeLoaded(const FVector& ViewLocation);
	virtual UBOOL ShouldBeVisible(const FVector& ViewLocation);
}
