class ReverbVolume extends Volume
	native
	placeable
	hidecategories(Advanced, Attachment, Collision, Volume);

enum ReverbPreset
{
	REVERB_Default,
	REVERB_Bathroom,
	REVERB_StoneRoom,
	REVERB_Auditorium,
	REVERB_ConcertHall,
	REVERB_Cave,
	REVERB_Hallway,
	REVERB_StoneCorridor,
	REVERB_Alley,
	REVERB_Forest,
	REVERB_City,
	REVERB_Mountains,
	REVERB_Quarry,
	REVERB_Plain,
	REVERB_ParkingLot,
	REVERB_SewerPipe,
	REVERB_Underwater,
	REVERB_SmallRoom,
	REVERB_MediumRoom,
	REVERB_LargeRoom,
	REVERB_MediumHall,
	REVERB_LargeHall,
	REVERB_Plate
};

struct native ReverbSettings
{
	var() ReverbPreset ReverbType;
	var() float Volume;
	var() float FadeTime;

	structdefaultproperties
	{
		ReverbType=REVERB_Default
		Volume=0.5
		FadeTime=2.0
	}
};

var() float Priority;
var() ReverbSettings Settings;
var const transient noimport ReverbVolume NextLowerPriorityVolume;

cpptext
{
	virtual void ClearComponents();
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);

protected:
	virtual void UpdateComponentsInternal(UBOOL bCollisionUpdate=FALSE);
public:
}

defaultproperties
{
	Begin Object Name=BrushComponent0
		CollideActors=False
		BlockNonZeroExtent=False
	End Object

	bCollideActors=False
	SupportedEvents.Empty
	SupportedEvents[0]=class'SeqEvent_Touch'
}
