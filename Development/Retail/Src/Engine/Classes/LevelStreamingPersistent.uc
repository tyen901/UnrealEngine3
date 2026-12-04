class LevelStreamingPersistent extends LevelStreaming
	transient
	native;

cpptext
{
	virtual UBOOL ShouldBeLoaded(const FVector& ViewLocation)
	{
		return TRUE;
	}

	virtual UBOOL ShouldBeVisible(const FVector& ViewLocation)
	{
		return TRUE;
	}
}
