class LevelStreamingVolume extends Volume
	native
	hidecategories(Advanced, Attachment, Collision, Volume)
	placeable;

var() noimport const editconst array<LevelStreaming> StreamingLevels;
var() bool bEditorPreVisOnly;
var() bool bDisabled;

enum EStreamingVolumeUsage
{
	SVB_Loading,
	SVB_LoadingAndVisibility,
	SVB_VisibilityBlockingOnLoad,
	SVB_BlockingOnLoad,
	SVB_LoadingNotVisible
};

var() EStreamingVolumeUsage Usage;

cpptext
{
	virtual void Serialize(FArchive& Ar);
}

simulated function OnToggle(SeqAct_Toggle Action)
{
	if (Action.InputLinks[0].bHasImpulse)
	{
		bDisabled = false;
	}
	else if (Action.InputLinks[1].bHasImpulse)
	{
		bDisabled = true;
	}
	else if (Action.InputLinks[2].bHasImpulse)
	{
		bDisabled = !bDisabled;
	}
}

defaultproperties
{
	Begin Object Name=BrushComponent0
		CollideActors=false
		BlockNonZeroExtent=false
	End Object

	bCollideActors=false
	SupportedEvents.Empty
	SupportedEvents(0)=class'SeqEvent_Touch'
}
