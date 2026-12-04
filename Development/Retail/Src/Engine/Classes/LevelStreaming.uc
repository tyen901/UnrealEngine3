class LevelStreaming extends Object
	abstract
	editinlinenew
	native;

var() editconst const name PackageName;
var transient const Level LoadedLevel;
var() const vector Offset;
var const vector OldOffset;
var const transient bool bIsVisible;
var const transient bool bHasLoadRequestPending;
var const transient bool bHasUnloadRequestPending;
var() const bool bShouldBeVisibleInEditor;
var const bool bBoundingBoxVisible;
var() const bool bLocked;
var() const bool bIsFullyStatic;
var const transient bool bShouldBeLoaded;
var const transient bool bShouldBeVisible;
var transient bool bShouldBlockOnLoad;
var const transient bool bIsRequestingUnloadAndRemoval;
var() const color DrawColor;
var() const editconst array<LevelStreamingVolume> EditorStreamingVolumes;
var() float MinTimeBetweenVolumeUnloadRequests;
var const transient float LastVolumeUnloadRequestTime;

cpptext
{
	virtual UBOOL ShouldBeLoaded(const FVector& ViewLocation);
	virtual UBOOL ShouldBeVisible(const FVector& ViewLocation);
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent);
}

defaultproperties
{
	bShouldBeVisibleInEditor=true
	DrawColor=(R=255,G=255,B=255,A=255)
	MinTimeBetweenVolumeUnloadRequests=2.0
}
