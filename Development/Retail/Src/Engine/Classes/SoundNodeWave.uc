class SoundNodeWave extends SoundNode
	native
	perobjectconfig
	editinlinenew
	hidecategories(Object);

enum EDecompressionType
{
	DTYPE_Setup,
	DTYPE_Invalid,
	DTYPE_Preview,
	DTYPE_Native,
	DTYPE_RealTime
};

enum ETTSSpeaker
{
	TTSSPEAKER_Paul,
	TTSSPEAKER_Harry,
	TTSSPEAKER_Frank,
	TTSSPEAKER_Dennis,
	TTSSPEAKER_Kit,
	TTSSPEAKER_Betty,
	TTSSPEAKER_Ursula,
	TTSSPEAKER_Rita,
	TTSSPEAKER_Wendy
};

struct native SubtitleCue
{
	var() const localized string Text;
	var() const localized float Time;

	structdefaultproperties
	{
		Text=""
		Time=0.0000000
	}
};

var(Compression) int CompressionQuality;
var(Compression) bool bForceRealtimeDecompression;
var const transient bool bDynamicResource;
var const transient bool bOneTimeUse;
var(TTS) bool bUseTTS;
var(Subtitles) bool bAlwaysLocalise;
var(Subtitles) bool bSuppressSubtitles;
var(Subtitles) const localized bool bMature;
var(Subtitles) const localized bool bManualWordWrap;
var(Playstation3) bool bUseVolatileMemory;
var(TTS) SoundNodeWave.ETTSSpeaker TTSSpeaker;
var const transient SoundNodeWave.EDecompressionType DecompressionType;
var(TTS) const localized string SpokenText;
var(Info) const editconst float Volume;
var(Info) const editconst float Pitch;
var(Info) const editconst float Duration;
var(Info) const editconst int NumChannels;
var(Info) const editconst int SampleRate;
var const int SampleDataSize;
var const array<int> ChannelOffsets;
var const array<int> ChannelSizes;
var native const UntypedBulkData_Mirror RawData;
var native const Pointer RawPCMData;
var native const Pointer VorbisDecompressor;
var const transient array<byte> PCMData;
var native const UntypedBulkData_Mirror CompressedPCData;
var native const UntypedBulkData_Mirror CompressedXbox360Data;
var native const UntypedBulkData_Mirror CompressedPS3Data;
var const transient int ResourceID;
var const transient int ResourceSize;
var native const Pointer ResourceData;
var(Subtitles) const localized array<localized SubtitleCue> Subtitles;
var(Subtitles) const localized string Comment;

defaultproperties
{
	CompressionQuality=40
	Volume=0.7500000
	Pitch=1.0000000
}
