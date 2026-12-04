class UIInteraction extends Interaction
	within GameViewportClient
	native(UserInterface)
	config(UI)
	transient
	inherits(FExec,FGlobalDataStoreClientManager)
	dependson(OnlineSubsystem)
	hidecategories(Object,UIRoot);

const DEFAULT_UISKIN = "DefaultUISkin.DefaultSkin";

struct native UIKeyRepeatData
{
	var name CurrentRepeatKey;
	var Double NextRepeatTime;
};

struct native UIAxisEmulationData extends UIKeyRepeatData
{
	var bool bEnabled;
};

var class<GameUISceneClient> SceneClientClass;
var const transient GameUISceneClient SceneClient;
var config string UISkinName;
var config array<name> UISoundCueNames;
var transient array<name> SupportedDoubleClickKeys;
var const transient DataStoreClient DataStoreManager;
var const transient UIInputConfiguration UIInputConfig;
var const native transient map{UClass*,FUIInputAliasClassMap*} WidgetInputAliasLookupTable;
var const transient bool bProcessInput;
var const config bool bDisableToolTips, bFocusOnActive, bCaptureUnprocessedInput, bFocusedStateRules;
var const transient bool bIsUIPrimitiveSceneInitialized;
var const config float UIJoystickDeadZone, UIAxisMultiplier, AxisRepeatDelay, MouseButtonRepeatDelay, DoubleClickTriggerSeconds;
var const config int DoubleClickPixelTolerance;
var const config float ToolTipInitialDelaySeconds, ToolTipExpirationSeconds;
var const transient UIKeyRepeatData MouseButtonRepeatInfo;
var const native transient map{FName,FUIAxisEmulationDefinition} AxisEmulationDefinitions;
var transient UIAxisEmulationData AxisInputEmulation[4];
var const native transient pointer CanvasScene{FCanvasScene};

native static final function int GetPlayerCount();

native static final function int GetPlayerIndex(int ControllerId);

native static final function int GetPlayerControllerId(int PlayerIndex);

native static final function DataStoreClient GetDataStoreClient();

native static final function bool IsMenuLevel(optional string MapName="");

native final function bool PlayUISound(name SoundCueName, optional int PlayerIndex);

function NotifyPlayerAdded(int PlayerIndex, LocalPlayer AddedPlayer)
{
	local UIAxisEmulationData Empty;

	if ((PlayerIndex >= 0) && (PlayerIndex < 4))
	{
		Empty.CurrentRepeatKey = 'None';
		AxisInputEmulation[PlayerIndex] = Empty;
	}
	if (SceneClient != None)
	{
		SceneClient.NotifyPlayerAdded(PlayerIndex, AddedPlayer);
	}
}

function NotifyPlayerRemoved(int PlayerIndex, LocalPlayer RemovedPlayer)
{
	local int PlayerCount;
	local int NextPlayerIndex;
	local int I;
	local UIAxisEmulationData Empty;

	if ((PlayerIndex >= 0) && (PlayerIndex < 4))
	{
		PlayerCount = GetPlayerCount();
		assert((PlayerCount < 4));
		I = PlayerIndex;
		while (I < PlayerCount)
		{
			NextPlayerIndex = (I + 1);
			AxisInputEmulation[I].NextRepeatTime = AxisInputEmulation[NextPlayerIndex].NextRepeatTime;
			AxisInputEmulation[I].CurrentRepeatKey = AxisInputEmulation[NextPlayerIndex].CurrentRepeatKey;
			AxisInputEmulation[I].bEnabled = AxisInputEmulation[NextPlayerIndex].bEnabled;
			I++;
		}
		Empty.CurrentRepeatKey = 'None';
		AxisInputEmulation[PlayerCount] = Empty;
	}
	if (SceneClient != None)
	{
		SceneClient.NotifyPlayerRemoved(PlayerIndex, RemovedPlayer);
	}
}

native final function UIObject CreateTransientWidget(
	class<UIObject> WidgetClass,
	name WidgetTag,
	optional UIObject Owner
);

final function SetMousePosition(int NewMouseX, int NewMouseY)
{
	SceneClient.SetMousePosition(NewMouseX, NewMouseY);
}

final function UIScene GetTransientScene()
{
	return SceneClient.GetTransientScene();
}

native final function UIScene CreateScene(
	class<UIScene> SceneClass,
	optional name SceneTag,
	optional UIScene SceneTemplate
);

final function bool OpenScene(UIScene Scene, optional LocalPlayer SceneOwner, optional out UIScene OpenedScene)
{
	return SceneClient.OpenScene(Scene, SceneOwner, OpenedScene);
}

function bool MergeScene(UIScene SourceScene, optional UIScene SceneTarget);

final function bool CloseScene(UIScene Scene)
{
	return SceneClient.CloseScene(Scene);
}

final function UIScene FindSceneByTag(name SceneTag, optional LocalPlayer SceneOwner)
{
	return SceneClient.FindSceneByTag(SceneTag, SceneOwner);
}

static final event OnlineSubsystem.ELoginStatus GetLoginStatus(int ControllerId)
{
	local OnlineSubsystem.ELoginStatus Result;
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInterface;

	Result = LS_NotLoggedIn;
	if (ControllerId != INDEX_NONE)
	{
		OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
		if (OnlineSub != None)
		{
			PlayerInterface = OnlineSub.PlayerInterface;
			if (PlayerInterface != None)
			{
				Result = PlayerInterface.GetLoginStatus(byte(ControllerId));
			}
		}
	}
	return Result;
}

static final event bool HasLinkConnection()
{
	local bool bResult;
	local OnlineSubsystem OnlineSub;
	local OnlineSystemInterface SystemInterface;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		SystemInterface = OnlineSub.SystemInterface;
		if (SystemInterface != None)
		{
			bResult = SystemInterface.HasLinkConnection();
		}
	}
	return bResult;
}

static final event bool IsLoggedIn(int ControllerId, optional bool bRequireOnlineLogin)
{
	local bool bResult;
	local OnlineSubsystem.ELoginStatus LoginStatus;

	LoginStatus = GetLoginStatus(ControllerId);
	bResult = LoginStatus == LS_LoggedIn || (LoginStatus == LS_UsingLocalProfile && !bRequireOnlineLogin);
	return bResult;
}

static final event bool CanPlayOnline(int ControllerId)
{
	local OnlineSubsystem.EFeaturePrivilegeLevel Result;
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInterface;

	Result = FPL_Disabled;
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInterface = OnlineSub.PlayerInterface;
		if (PlayerInterface != None)
		{
			Result = PlayerInterface.CanPlayOnline(byte(ControllerId));
		}
	}
	return int(Result) != 0;
}

static final event OnlineSubsystem.ENATType GetNATType()
{
	local OnlineSubsystem OnlineSub;
	local OnlineSystemInterface SystemInterface;
	local OnlineSubsystem.ENATType Result;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		SystemInterface = OnlineSub.SystemInterface;
		if (SystemInterface != None)
		{
			Result = SystemInterface.GetNATType();
		}
	}
	return Result;
}

function NotifyGameSessionEnded()
{
	if (DataStoreManager != None)
	{
		DataStoreManager.NotifyGameSessionEnded();
	}
	if (SceneClient != None)
	{
		SceneClient.NotifyGameSessionEnded();
	}
}

defaultproperties
{
	SceneClientClass=class'GameUISceneClient'
	UISkinName="UI_Skins.UI_Skins_TDUISkins2"
	UISoundCueNames(0)=GenericError
	UISoundCueNames(1)=MouseEnter
	UISoundCueNames(2)=MouseExit
	UISoundCueNames(3)=Clicked
	UISoundCueNames(4)=Focused
	UISoundCueNames(5)=SceneOpened
	UISoundCueNames(6)=SceneClosed
	UISoundCueNames(7)=ListSubmit
	UISoundCueNames(8)=ListUp
	UISoundCueNames(9)=ListDown
	UISoundCueNames(10)=SliderIncrement
	UISoundCueNames(11)=SliderDecrement
	UISoundCueNames(12)=NavigateUp
	UISoundCueNames(13)=NavigateDown
	UISoundCueNames(14)=NavigateLeft
	UISoundCueNames(15)=NavigateRight
	UISoundCueNames(16)=CheckboxChecked
	UISoundCueNames(17)=CheckboxUnchecked
	UISoundCueNames(18)=Accept
	UISoundCueNames(19)=Cancel
	UISoundCueNames(20)=Default
	UISoundCueNames(21)=Dialogue
	UISoundCueNames(22)=TabChangeLeft
	UISoundCueNames(23)=TabChangeRight
	bCaptureUnprocessedInput=true
	UIJoystickDeadZone=0.9
	UIAxisMultiplier=1.0
	AxisRepeatDelay=0.2
	MouseButtonRepeatDelay=0.15
	DoubleClickTriggerSeconds=0.5
	DoubleClickPixelTolerance=1
	ToolTipInitialDelaySeconds=0.25
	ToolTipExpirationSeconds=5.0
	AxisInputEmulation(0)=(bEnabled=true)
	AxisInputEmulation(1)=(bEnabled=true)
	AxisInputEmulation(2)=(bEnabled=true)
	AxisInputEmulation(3)=(bEnabled=true)
}
