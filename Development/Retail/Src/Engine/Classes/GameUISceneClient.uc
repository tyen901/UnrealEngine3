class GameUISceneClient extends UISceneClient
	within UIInteraction
	native
	config(UI)
	transient
	dependson(OnlineSubsystem);

var const transient array<UIScene> ActiveScenes;
var const transient UITexture CurrentMouseCursor;
var const transient bool bRenderCursor;
var const transient bool bUpdateInputProcessingStatus;
var const transient bool bUpdateCursorRenderStatus;
var config bool bEnableDebugInput;
var const transient bool bUpdatePausedStatus;
var config bool bRenderDebugInfo;
var globalconfig bool bRenderDebugInfoAtTop;
var globalconfig bool bRenderActiveControlInfo;
var globalconfig bool bRenderFocusedControlInfo;
var globalconfig bool bRenderTargetControlInfo;
var globalconfig bool bSelectVisibleTargetsOnly;
var globalconfig bool bInteractiveMode;
var globalconfig bool bDisplayFullPaths;
var globalconfig bool bShowWidgetPath;
var globalconfig bool bShowRenderBounds;
var globalconfig bool bShowCurrentState;
var globalconfig bool bShowMousePos;
var transient bool bInputIntercepted;
var globalconfig bool bIgnoreInputIntercepted;
var config bool bRestrictActiveControlToFocusedScene;
var transient bool bKillRestoreMenuProgression;
var const transient float LatestDeltaTime;
var const transient Double DoubleClickStartTime;
var const transient IntPoint DoubleClickStartPosition;
var const transient Texture DefaultUITexture[3];
var const native transient Map_Mirror InitialPressedKeys;
var config float OverlaySceneAlphaModulation;
var const transient UIScreenObject DebugTarget;
var transient array<UIAnimationSeq> AnimSequencePool;
var transient array<UIObject> AnimSubscribers;

native final static function WorldInfo.ENetMode GetCurrentNetMode();

native final function UIScene GetTransientScene();

native final function UIScene CreateScene(
	class<UIScene> SceneClass,
	optional name SceneTag,
	optional UIScene SceneTemplate
);

native final function UIObject CreateTransientWidget(
	class<UIObject> WidgetClass,
	name WidgetTag,
	optional UIObject Owner
);

native final function UIScene FindSceneByTag(name SceneTag, optional LocalPlayer SceneOwner);

native final function RequestInputProcessingUpdate();

native final function RequestCursorRenderUpdate();

native final function RequestPausedUpdate();

native final function bool CanUnpauseInternalUI();

native function bool SetActiveControl(UIObject NewActiveControl);

event ActivateBGSaturation(bool bActive, int Mask);

event ConditionalPause(bool bDesiredPauseState)
{
	local PlayerController PlayerOwner;

	if (Outer.Outer.Outer.GamePlayers.Length > 0)
	{
		PlayerOwner = Outer.Outer.Outer.GamePlayers[0].Actor;
		if (PlayerOwner != None)
		{
			if (bDesiredPauseState != PlayerOwner.IsPaused())
			{
				PlayerOwner.SetPause(bDesiredPauseState, CanUnpauseInternalUI);
			}
		}
	}
}

event bool CanShowToolTips()
{
	if (Outer.bDisableToolTips)
	{
		return false;
	}
	return true;
}

function NotifyGameSessionEnded()
{
	local int I;
	local array<UIScene> CurrentlyActiveScenes;

	SaveMenuProgression();
	CurrentlyActiveScenes = ActiveScenes;
	I = (CurrentlyActiveScenes.Length - 1);
	while (I >= 0)
	{
		if (CurrentlyActiveScenes[I] != None)
		{
			CurrentlyActiveScenes[I].NotifyGameSessionEnded();
		}
		else
		{
			CurrentlyActiveScenes.Remove(I, 1);
		}
		I--;
	}
	I = (CurrentlyActiveScenes.Length - 1);
	while (I >= 0)
	{
		if (CurrentlyActiveScenes[I].bCloseOnLevelChange)
		{
			CurrentlyActiveScenes[I].CloseScene(CurrentlyActiveScenes[I], true, ANIM_None);
		}
		I--;
	}
}

function NotifyOnlineServiceStatusChanged(OnlineSubsystem.EOnlineServerConnectionStatus NewConnectionStatus)
{
	local UIScene Scene;

	Scene = GetActiveScene();
	if (Scene != None)
	{
		Scene.NotifyOnlineServiceStatusChanged(NewConnectionStatus);
	}
}

function NotifyLinkStatusChanged(bool bConnected)
{
	local UIScene Scene;

	Scene = GetActiveScene();
	if (Scene != None)
	{
		Scene.NotifyLinkStatusChanged(bConnected);
	}
}

function NotifyPlayerAdded(int PlayerIndex, LocalPlayer AddedPlayer)
{
	local int SceneIndex;

	SceneIndex = 0;
	while (SceneIndex < ActiveScenes.Length)
	{
		ActiveScenes[SceneIndex].CreatePlayerData(PlayerIndex, AddedPlayer);
		SceneIndex++;
	}
}

function NotifyPlayerRemoved(int PlayerIndex, LocalPlayer RemovedPlayer)
{
	local int SceneIndex;

	SceneIndex = 0;
	while (SceneIndex < ActiveScenes.Length)
	{
		ActiveScenes[SceneIndex].RemovePlayerData(PlayerIndex, RemovedPlayer);
		SceneIndex++;
	}
}

function UIScene GetActiveScene()
{
	local UIScene TopmostScene;

	if (ActiveScenes.Length > 0)
	{
		TopmostScene = ActiveScenes[(ActiveScenes.Length - 1)];
	}
	return TopmostScene;
}

function SaveMenuProgression()
{
	local DataStoreClient DSClient;
	local UIDataStore_Registry RegistryDS;
	local UIDynamicFieldProvider RegistryProvider;
	local int I;
	local UIScene SceneResource;
	local UIScene CurrentScene;
	local UIScene NextScene;
	local string ScenePathName;

	if (class'UIInteraction'.static.IsMenuLevel())
	{
		DSClient = class'UIInteraction'.static.GetDataStoreClient();
		if (DSClient != None)
		{
			RegistryDS = UIDataStore_Registry(DSClient.FindDataStore('Registry'));
			if (RegistryDS != None)
			{
				RegistryProvider = RegistryDS.GetDataProvider();
				if (RegistryProvider != None)
				{
					RegistryProvider.ClearCollectionValueArray('MenuProgression');
					I = 0;
					while (I < (ActiveScenes.Length - 1))
					{
						CurrentScene = ActiveScenes[I];
						NextScene = ActiveScenes[(I + 1)];
						if (((CurrentScene != None) && (NextScene != None)) && (CurrentScene != NextScene))
						{
							if (NextScene.bMenuLevelRestoresScene)
							{
								SceneResource = UIScene(NextScene.ObjectArchetype);
								if (SceneResource != None)
								{
									ScenePathName = PathName(SceneResource);
									if (RegistryProvider.InsertCollectionValue('MenuProgression', ScenePathName, -1, false, false, CurrentScene.SceneTag))
									{
										NextScene.SceneSavedForRestore();
									}
									else
									{
										break;
									}
								}
							}
						}
						I++;
					}
				}
			}
		}
	}
}

function ClearMenuProgression()
{
	local DataStoreClient DSClient;
	local UIDataStore_Registry RegistryDS;
	local UIDynamicFieldProvider RegistryProvider;

	DSClient = class'UIInteraction'.static.GetDataStoreClient();
	if (DSClient != None)
	{
		RegistryDS = UIDataStore_Registry(DSClient.FindDataStore('Registry'));
		if (RegistryDS != None)
		{
			RegistryProvider = RegistryDS.GetDataProvider();
			if (RegistryProvider != None)
			{
				RegistryProvider.ClearCollectionValueArray('MenuProgression');
			}
		}
	}
}

function RestoreMenuProgression(optional UIScene BaseScene)
{
	local DataStoreClient DSClient;
	local UIDataStore_Registry RegistryDS;
	local UIDynamicFieldProvider RegistryProvider;
	local UIScene CurrentScene;
	local UIScene NextSceneTemplate;
	local UIScene SceneInstance;
	local string ScenePathName;
	local bool bHasValidNetworkConnection;

	bKillRestoreMenuProgression = false;
	if (class'UIInteraction'.static.IsMenuLevel())
	{
		if ((BaseScene == None) && IsUIActive())
		{
			BaseScene = ActiveScenes[(ActiveScenes.Length - 1)];
		}
		if (BaseScene != None)
		{
			DSClient = class'UIInteraction'.static.GetDataStoreClient();
			if (DSClient != None)
			{
				RegistryDS = UIDataStore_Registry(DSClient.FindDataStore('Registry'));
				if (RegistryDS != None)
				{
					RegistryProvider = RegistryDS.GetDataProvider();
					if (RegistryProvider != None)
					{
						bHasValidNetworkConnection = class'UIInteraction'.static.HasLinkConnection();
						CurrentScene = BaseScene;
						while ((CurrentScene != None) && (!bKillRestoreMenuProgression))
						{
							ScenePathName = "";
							if (RegistryProvider.GetCollectionValue('MenuProgression', 0, ScenePathName, false, CurrentScene.SceneTag))
							{
								if (ScenePathName != "")
								{
									NextSceneTemplate = UIScene(DynamicLoadObject(ScenePathName, class'UIScene'));
									if (NextSceneTemplate != None)
									{
										if (NextSceneTemplate.bRequiresNetwork && (!bHasValidNetworkConnection))
										{
											break;
										}
										if (NextSceneTemplate.bRequiresOnlineService && (Outer.GetLoginStatus(Outer.GetPlayerControllerId(0)) != LS_LoggedIn))
										{
											break;
										}
										SceneInstance = CurrentScene.OpenScene(NextSceneTemplate, ANIM_None);
										if (SceneInstance != None)
										{
											CurrentScene = SceneInstance;
											CurrentScene.SceneRestored();
										}
										else
										{
											break;
										}
									}
									else
									{
										break;
									}
								}
								else
								{
									break;
								}
							}
							else
							{
								break;
							}
						}
						RegistryProvider.ClearCollectionValueArray('MenuProgression');
					}
				}
			}
		}
	}
}

exec function ShowDockingStacks()
{
	local int I;

	I = 0;
	while (I < ActiveScenes.Length)
	{
		ActiveScenes[I].LogDockingStack();
		I++;
	}
}

exec function ShowRenderBounds()
{
	local int I;

	I = 0;
	while (I < ActiveScenes.Length)
	{
		ActiveScenes[I].LogRenderBounds(0);
		I++;
	}
}

exec function ShowMenuStates()
{
	local int I;

	I = 0;
	while (I < ActiveScenes.Length)
	{
		ActiveScenes[I].LogCurrentState(0);
		I++;
	}
}

exec function ToggleDebugInput(optional bool bEnable = (!bEnableDebugInput))
{
	bEnableDebugInput = bEnable;
}

exec function CreateMenu(class<UIScene> SceneClass, optional int PlayerIndex = -1)
{
	local UIScene Scene;
	local LocalPlayer SceneOwner;

	Scene = CreateScene(SceneClass);
	if (Scene != None)
	{
		if (PlayerIndex != -1)
		{
			SceneOwner = Outer.Outer.Outer.GamePlayers[PlayerIndex];
		}
		OpenScene(Scene, SceneOwner);
	}
}

exec function OpenMenu(string MenuPath, optional int PlayerIndex = -1)
{
	local UIScene Scene;
	local LocalPlayer SceneOwner;

	Scene = UIScene(DynamicLoadObject(MenuPath, class'UIScene'));
	if (Scene != None)
	{
		if (PlayerIndex != -1)
		{
			SceneOwner = Outer.Outer.Outer.GamePlayers[PlayerIndex];
		}
		OpenScene(Scene, SceneOwner);
	}
}

exec function CloseMenu(name SceneName)
{
	local int I;

	I = 0;
	while (I < ActiveScenes.Length)
	{
		if (ActiveScenes[I].SceneTag == SceneName)
		{
			CloseScene(ActiveScenes[I]);
			return;
		}
		I++;
	}
}

exec function ShowDataStoreField(string DataStoreMarkup)
{
	local string Value;

	if (class'UIRoot'.static.GetDataStoreStringValue(DataStoreMarkup, Value))
	{
	}
}

exec function RefreshFormatting()
{
	local UIScene ActiveScene;

	ActiveScene = GetActiveScene();
	if (ActiveScene != None)
	{
		ActiveScene.RequestFormattingUpdate();
	}
}

exec function ShowDataStores(optional bool bVerbose)
{
	if (DataStoreManager != None)
	{
		DataStoreManager.DebugDumpDataStoreInfo(bVerbose);
	}
}

exec function ShowMenuProgression()
{
	local DataStoreClient DSClient;
	local UIDataStore_Registry RegistryDS;
	local UIDynamicFieldProvider RegistryProvider;
	local array<string> Values;
	local array<name> SceneTags;
	local int SceneIndex;
	local int MenuIndex;

	DSClient = class'UIInteraction'.static.GetDataStoreClient();
	if (DSClient != None)
	{
		RegistryDS = UIDataStore_Registry(DSClient.FindDataStore('Registry'));
		if (RegistryDS != None)
		{
			RegistryProvider = RegistryDS.GetDataProvider();
			if (RegistryProvider != None)
			{
				if (RegistryProvider.GetCollectionValueSchema('MenuProgression', SceneTags))
				{
					SceneIndex = 0;
					while (SceneIndex < SceneTags.Length)
					{
						if (RegistryProvider.GetCollectionValueArray('MenuProgression', Values, false, SceneTags[SceneIndex]))
						{
							MenuIndex = 0;
							while (MenuIndex < Values.Length)
							{
								MenuIndex++;
							}
						}
						SceneIndex++;
					}
				}
			}
		}
	}
}

function AnimSubscribe(UIObject Target)
{
	local int I;

	I = AnimSubscribers.Find(Target);
	if (I == -1)
	{
		AnimSubscribers[AnimSubscribers.Length] = Target;
	}
}

function AnimUnSubscribe(UIObject Target)
{
	local int I;

	I = AnimSubscribers.Find(Target);
	if (I != -1)
	{
		AnimSubscribers.Remove(I, 1);
	}
}

function UIAnimationSeq AnimLookupSequence(name SequenceName)
{
	local int I;

	I = 0;
	while (I < AnimSequencePool.Length)
	{
		if (AnimSequencePool[I].SeqName == SequenceName)
		{
			return AnimSequencePool[I];
		}
		I++;
	}
	return None;
}

defaultproperties
{
	bEnableDebugInput=True
	bRenderDebugInfoAtTop=True
	bRenderActiveControlInfo=True
	bRenderFocusedControlInfo=True
	bRenderTargetControlInfo=True
	bSelectVisibleTargetsOnly=True
	bDisplayFullPaths=True
	bShowWidgetPath=True
	bShowRenderBounds=True
	bShowCurrentState=True
	bShowMousePos=True
	bRestrictActiveControlToFocusedScene=True
	DefaultUITexture(0)=Texture2D'EngineResources.White'
	DefaultUITexture(1)=Texture2D'EngineResources.Black'
	DefaultUITexture(2)=Texture2D'EngineResources.Gray'
	OverlaySceneAlphaModulation=0.25
}
