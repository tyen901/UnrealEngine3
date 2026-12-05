class JuiceSubsystem extends Subsystem
	native
	config(Juice)
	transient;

var config string ServerIP;
var config string BackupServerIP;
var config float FPSLowerThreshold;
var config bool bRecordLevelStats;
var config string BuildName;
var Double LevelStartTime;

static native final function JuiceSubsystem GetSubsystem();
static native final function JuiceGameEvent(string Category, string EventName, string Outcome, int IValue, float FValue, string StrResult, string MapName, vector MapLoc);

static final function LevelEvent(string Category, string EventName, string Outcome, int IValue, float FValue, string StrResult, vector MapLoc)
{
	local string NewEventName;
	local string MapName;

	MapName = GetMapName();
	NewEventName = Category $ "_" $ MapName;
	JuiceGameEvent(Category, EventName, Outcome, IValue, FValue, NewEventName, MapName, MapLoc);
}

static native final function LevelEventD(int Group, int Channel, int Level, string Category, string EventName, string Outcome, int IValue, float FValue, string StrResult, vector MapLoc);
static native final function LevelStatI(string Category, string StatName, int StatValue);
static native final function TriggerEvent(string EventName, string EventParam);
static native final function GameEventD(int Group, int Channel, int Level, string Category, string EventName, string Outcome, int IValue, float FValue, string StrResult, string MapName, vector MapLoc);
static native final function GameStatF(string Category, string StatName, float StatValue);
static native final function GameStatI(string Category, string StatName, int StatValue);
static native final function AssetCoverage(string Category, string AssetName, int NumHits);
static native final function SetChannelLevel(int Group, int Category, int Level);
static native final function string GetMapName();
static native final function string GetBuildInfo();
static native final function LevelStart();
native final function int OpenFile(string Filename, optional bool bOpenForWrite = true, optional bool bText = true);
native final function CloseFile(int FileHandle);
native final function WriteToFile(int FileHandle, string TextToWrite);
native final function FlushFile(int FileHandle);

defaultproperties
{
	ServerIP="10.21.160.195"
	BackupServerIP="10.20.9.242"
	FPSLowerThreshold=3.0
	bRecordLevelStats=true
	BuildName="PC_340430"
}
