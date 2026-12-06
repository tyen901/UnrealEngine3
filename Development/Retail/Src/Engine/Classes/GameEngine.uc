class GameEngine extends Engine
	transient
	native
	config(Engine);

enum EFullyLoadPackageType
{
	FULLYLOAD_Map,
	FULLYLOAD_Game_PreLoadClass,
	FULLYLOAD_Game_PostLoadClass,
	FULLYLOAD_Always
};

struct native transient URL
{
	var init string Protocol;
	var init string Host;
	var init int Port;
	var init string Map;
	var init array<string> Op;
	var init string Portal;
	var init int Valid;

	structdefaultproperties
	{
		Protocol=""
		Host=""
		Port=0
		Map=""
		Op=none
		Portal=""
		Valid=0
	}
};

struct native LevelStreamingStatus
{
	var name PackageName;
	var bool bShouldBeLoaded;
	var bool bShouldBeVisible;

	structdefaultproperties
	{
		PackageName="None"
		bShouldBeLoaded=false
		bShouldBeVisible=false
	}
};

struct native FullyLoadedPackagesInfo
{
	var GameEngine.EFullyLoadPackageType FullyLoadType;
	var string Tag;
	var array<name> PackagesToLoad;
	var array<Object> LoadedObjects;

	structdefaultproperties
	{
		FullyLoadType=FULLYLOAD_Map
		Tag=""
		PackagesToLoad=none
		LoadedObjects=none
	}
};

var PendingLevel GPendingLevel;
var URL LastURL;
var URL LastRemoteURL;
var config array<config string> ServerActors;
var string TravelURL;
var byte TravelType;
var transient bool bWorldWasLoadedThisTick;
var const bool bShouldCommitPendingMapChange;
var const bool bShouldSkipLevelStartupEventOnMapCommit;
var const bool bShouldSkipLevelBeginningEventOnMapCommit;
var config bool bSmoothFrameRate;
var config bool bClearAnimSetLinkupCachesOnLoadMap;
var OnlineSubsystem OnlineSubsystem;
var const array<name> LevelsToLoadForPendingMapChange;
var const array<Level> LoadedLevelsForPendingMapChange;
var const string PendingMapChangeFailureDescription;
var config float MaxSmoothedFrameRate;
var config float MinSmoothedFrameRate;
var const array<LevelStreamingStatus> PendingLevelStreamingStatusUpdates;
var const array<ObjectReferencer> ObjectReferencers;
var array<FullyLoadedPackagesInfo> PackagesToFullyLoad;

native static final function OnlineSubsystem GetOnlineSubsystem();

event DispatchExternalUIChange(bool bIsOpening)
{
	local OnlineSubsystem Online;

	Online = GetOnlineSubsystem();
	Online.SystemInterface.DispatchExternalUIChange(bIsOpening);
}

defaultproperties
{
	LastURL=(Protocol="",Host="",Port=0,Map="",Op=none,Portal="",Valid=1)
	LastRemoteURL=(Protocol="",Host="",Port=0,Map="",Op=none,Portal="",Valid=1)
	bSmoothFrameRate=true
	MaxSmoothedFrameRate=62.0000000
	MinSmoothedFrameRate=22.0000000
}
