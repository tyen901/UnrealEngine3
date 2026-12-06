class SeqVar_MusicTrackBank extends SeqVar_Object
	native
	dependson(MusicTrackDataStructures)
	hidecategories(Object);

var() array<MusicTrackDataStructures.MusicTrackStruct> MusicTrackBank;

defaultproperties
{
	SupportedClasses=()
	ObjName="Music Track Bank"
	ObjCategory="Sound"
}
