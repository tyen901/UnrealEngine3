class SeqVar_MusicTrack extends SeqVar_Object
	native
	dependson(MusicTrackDataStructures)
	hidecategories(Object);

var() MusicTrackDataStructures.MusicTrackStruct MusicTrack;

defaultproperties
{
	MusicTrack=(Params=(FadeInTime=5,FadeInVolumeLevel=1,DelayBetweenOldAndNewTrack=0,FadeOutTime=5,FadeOutVolumeLevel=0),TrackType=None,TheSoundCue=None,bAutoPlay=False)
	SupportedClasses=()
	ObjName="Music Track"
	ObjCategory="Sound"
}
