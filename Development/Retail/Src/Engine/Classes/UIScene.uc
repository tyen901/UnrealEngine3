class UIScene extends UIScreenObject
	native(UserInterface)
	placeable
	hidecategories(Object, UIRoot);

enum ESceneTransitionAnim
{
	ANIM_All,
	ANIM_Self,
	ANIM_Target,
	ANIM_None
};

var() name SceneTag;
var const transient UISceneClient SceneClient;
var const export editinline SceneDataStore SceneData;
var const transient LocalPlayer PlayerOwner;
var const transient UIToolTip ActiveToolTip, StandardToolTip;
var(Overlays) const class<UIToolTip> DefaultToolTipClass;
var const transient UIContextMenu ActiveContextMenu, StandardContextMenu;
var(Overlays) const class<UIContextMenu> DefaultContextMenuClass;
var const native transient array<UIDockingNode> DockingStack;
var const transient array<UIObject> RenderStack;
var const native transient Map_Mirror InputSubscriptions{TMap<FName,TArray<FInputEventSubscription> >};
var transient int LastPlayerIndex;
var transient bool bUpdateDockingStack, bUpdateScenePositions, bUpdateNavigationLinks, bUpdatePrimitiveUsage, bRefreshWidgetStyles, bRefreshStringFormatting, bIssuedPreRenderCallback;
var const transient bool bResolvingScenePositions, bUsesPrimitives;
var(Flags) bool bDisplayCursor, bRenderParentScenes, bAlwaysRenderScene, bPauseGameWhileActive, bExemptFromAutoClose, bCloseOnLevelChange, bSaveSceneValuesOnClose, bEnableScenePostProcessing, bEnableSceneDepthTesting, bRequiresNetwork, bRequiresOnlineService, bMenuLevelRestoresScene, bFlushPlayerInput, bDisableWorldRendering;
var editoronly Texture2D ScenePreview;
var(Splitscreen) EScreenInputMode SceneInputMode;
var(Splitscreen) ESplitscreenRenderMode SceneRenderMode;
var Vector2D CurrentViewportSize;
var(Sound) name SceneOpenedCue, SceneClosedCue;
var const transient editoronly UILayerBase SceneLayerRoot;

delegate EScreenInputMode GetSceneInputMode()
{
	return SceneInputMode;
}

delegate OnSceneActivated(UIScene ActivatedScene, bool bInitialActivation);

delegate OnSceneDeactivated(UIScene DeactivatedScene);

delegate OnTopSceneChanged(UIScene NewTopScene);

delegate bool ShouldModulateBackgroundAlpha(out float AlphaModulationPercent);

native final function ForceImmediateSceneUpdate();

native final function RebuildDockingStack();

native final function ResolveScenePositions();

native final function SceneDataStore GetSceneDataStore();

native final function LoadSceneDataValues();

native final function SaveSceneDataValues(optional bool bUnbindSubscribers);

native final function UnbindSubscribers();

native final function UIDataStore ResolveDataStore(name DataStoreTag, optional LocalPlayer InPlayerOwner);

native final function UIScene GetPreviousScene(optional bool bRequireMatchingPlayerOwner);

native final function SetSceneInputMode(EScreenInputMode NewInputMode);

native function WorldInfo GetWorldInfo();

native final function bool IsSceneActive(optional bool bTopmostScene);

native final function UIToolTip GetDefaultToolTip();

native final function UIContextMenu GetDefaultContextMenu();

native final function UIToolTip GetActiveToolTip();

native final function bool SetActiveToolTip(UIToolTip NewToolTip);

native final function UIContextMenu GetActiveContextMenu();

native final function bool SetActiveContextMenu(UIContextMenu NewContextMenu, int PlayerIndex);

event SceneActivated(bool bInitialActivation)
{
	local int EventIndex;
	local array<UIEvent> EventList;
	local UIEvent_SceneActivated SceneActivatedEvent;

	FindEventsOfClass(class'UIEvent_SceneActivated', EventList);
	EventIndex = 0;
	while (EventIndex < EventList.Length)
	{
		SceneActivatedEvent = UIEvent_SceneActivated(EventList[EventIndex]);
		if (SceneActivatedEvent != None)
		{
			SceneActivatedEvent.bInitialActivation = bInitialActivation;
			SceneActivatedEvent.ConditionalActivateUIEvent(LastPlayerIndex, self, self, bInitialActivation);
		}
		EventIndex++;
	}
}

event SceneDeactivated()
{
	local GameUISceneClient GameSceneClient;
	local int SubscriberIndex;
	local UIObject UIObj;

	ActivateEventByClass(LastPlayerIndex, class'UIEvent_SceneDeactivated', self, true);
	GameSceneClient = GetSceneClient();
	if (GameSceneClient != None)
	{
		SubscriberIndex = (GameSceneClient.AnimSubscribers.Length - 1);
		while (SubscriberIndex >= 0)
		{
			UIObj = GameSceneClient.AnimSubscribers[SubscriberIndex];
			if (UIObj != None)
			{
				if (UIObj.GetScene() == self)
				{
					GameSceneClient.AnimUnSubscribe(UIObj);
				}
			}
			SubscriberIndex--;
		}
	}
}

event bool PlayInputKeyNotification(const out InputEventParameters EventParms);

function SceneRestored();

function SceneSavedForRestore();

final event CalculateInputMask()
{
	local EScreenInputMode InputMode;
	local byte PlayerIndex;
	local byte NewMask;
	local GameUISceneClient GameSceneClient;
	local int ActivePlayers;

	NewMask = PlayerInputMask;
	GameSceneClient = GameUISceneClient(SceneClient);
	if (GameSceneClient != None)
	{
		InputMode = GetSceneInputMode();
		switch (InputMode)
		{
		case INPUTMODE_Locked:
		case INPUTMODE_MatchingOnly:
			if (PlayerOwner == None)
			{
				NewMask = 0;
				ActivePlayers = GetActivePlayerCount();
				for (PlayerIndex = 0; PlayerIndex < ActivePlayers; ++PlayerIndex)
				{
					NewMask = byte(int(NewMask) | (1 << int(PlayerIndex)));
				}
			}
			else
			{
				PlayerIndex = byte(GameSceneClient.Outer.Outer.Outer.GamePlayers.Find(PlayerOwner));
				if (int(PlayerIndex) == -1)
				{
					NewMask = 255;
				}
				else
				{
					NewMask = byte(1 << int(PlayerIndex));
				}
			}
			break;
		case INPUTMODE_Free:
		case INPUTMODE_ActiveOnly:
			NewMask = 255;
			break;
		case INPUTMODE_Simultaneous:
			NewMask = 0;
			ActivePlayers = GetActivePlayerCount();
			for (PlayerIndex = 0; PlayerIndex < ActivePlayers; ++PlayerIndex)
			{
				NewMask = byte(int(NewMask) | (1 << int(PlayerIndex)));
			}
			break;
		case INPUTMODE_None:
		default:
			break;
		}
	}
	SetInputMask(NewMask, false);
}

event SetInputMask(byte NewInputMask, optional bool bRecurse = true)
{
	local GameUISceneClient GameSceneClient;

	Super.SetInputMask(NewInputMask, bRecurse);
	GameSceneClient = GameUISceneClient(SceneClient);
	if (GameSceneClient != None)
	{
		GameSceneClient.RequestInputProcessingUpdate();
	}
}

event SetVisibility(bool bIsVisible)
{
	local GameUISceneClient GameSceneClient;

	Super.SetVisibility(bIsVisible);
	GameSceneClient = GameUISceneClient(SceneClient);
	if (GameSceneClient != None)
	{
		GameSceneClient.RequestCursorRenderUpdate();
	}
}

function SceneCreated(UIScene CreatedScene);

function NotifyGameSessionEnded()
{
	if (bCloseOnLevelChange && (SceneClient != None))
	{
		CloseScene(self, true, ANIM_None);
	}
}

function NotifyOnlineServiceStatusChanged(OnlineSubsystem.EOnlineServerConnectionStatus NewConnectionStatus)
{
	local UIScene ParentScene;

	ParentScene = GetPreviousScene(false);
	if ((NewConnectionStatus != OSCS_Connected) && bRequiresOnlineService)
	{
		OnSceneDeactivated = None;
		CloseScene(self, true, ANIM_None);
	}
	if (ParentScene != None)
	{
		ParentScene.NotifyOnlineServiceStatusChanged(NewConnectionStatus);
	}
}

function NotifyLinkStatusChanged(bool bConnected)
{
	local UIScene ParentScene;

	ParentScene = GetPreviousScene(false);
	if ((!bConnected) && bRequiresNetwork)
	{
		CloseScene(self, true, ANIM_None);
	}
	if (ParentScene != None)
	{
		ParentScene.NotifyLinkStatusChanged(bConnected);
	}
}

function UIScene OpenScene(
	UIScene SceneToOpen,
	optional ESceneTransitionAnim SceneAnim = ANIM_All,
	optional delegate<OnSceneActivated> SceneDelegate = None
)
{
	local GameUISceneClient GameSceneClient;
	local UIScene OpenedScene;

	if (SceneToOpen != None)
	{
		GameSceneClient = GetSceneClient();
		if (GameSceneClient != None)
		{
			GameSceneClient.InitializeScene(SceneToOpen, GetPlayerOwner(), OpenedScene);
			if (OpenedScene != None)
			{
				if (SceneDelegate != None)
				{
					OpenedScene.OnSceneActivated = SceneDelegate;
				}
				GameSceneClient.OpenScene(OpenedScene, GetPlayerOwner(), OpenedScene);
			}
		}
	}
	return OpenedScene;
}

function bool CloseScene(
	UIScene SceneToClose,
	optional bool bSkipKismetNotify,
	optional ESceneTransitionAnim SceneAnim = ANIM_All
)
{
	local bool bResult;

	if ((SceneClient != None) && (SceneToClose != None))
	{
		bResult = SceneClient.CloseScene(SceneToClose);
	}
	return bResult;
}

event LogDockingStack();

function LogRenderBounds(int Indent)
{
	local int I;

	I = 0;
	while (I < Children.Length)
	{
		Children[I].LogRenderBounds(3);
		I++;
	}
}

function LogCurrentState(int Indent);

function AnimEnd(UIObject AnimTarget, int AnimIndex, UIAnimationSeq AnimSeq);

defaultproperties
{
	DefaultToolTipClass=class'UIToolTip'
	DefaultContextMenuClass=class'UIContextMenu'
	LastPlayerIndex=-1
	bUpdateDockingStack=true
	bUpdateScenePositions=true
	bUpdateNavigationLinks=true
	bUpdatePrimitiveUsage=true
	bDisplayCursor=true
	bPauseGameWhileActive=true
	bCloseOnLevelChange=true
	bSaveSceneValuesOnClose=true
	bEnableScenePostProcessing=true
	bFlushPlayerInput=true
	SceneInputMode=INPUTMODE_Locked
	SceneRenderMode=SPLITRENDER_PlayerOwner
	CurrentViewportSize=(X=1024,Y=768)
	SceneOpenedCue=SceneOpened
	SceneClosedCue=SceneClosed
	DefaultStates(0)=class'UIState_Enabled'
	DefaultStates(1)=class'UIState_Disabled'
	DefaultStates(2)=class'UIState_Focused'
	DefaultStates(3)=class'UIState_Active'

	Begin Object Class=UIEvent_Initialized Name=SceneInitializedEvent
		OutputLinks(0)=(LinkDesc="Output")
		ObjClassVersion=4
	End Object
	Begin Object Class=UIEvent_SceneActivated Name=SceneActivatedEvent
		OutputLinks(0)=(LinkDesc="Output")
		ObjClassVersion=5
	End Object
	Begin Object Class=UIEvent_SceneDeactivated Name=SceneDeactivatedEvent
		OutputLinks(0)=(LinkDesc="Output")
		ObjClassVersion=5
	End Object
	Begin Object Class=UIEvent_OnEnterState Name=EnteredStateEvent
	End Object
	Begin Object Class=UIEvent_OnLeaveState Name=LeftStateEvent
	End Object
	Begin Object Class=UIComp_Event Name=SceneEventComponent
		DefaultEvents(0)=(EventTemplate=SceneInitializedEvent)
		DefaultEvents(1)=(EventTemplate=SceneActivatedEvent)
		DefaultEvents(2)=(EventTemplate=SceneDeactivatedEvent)
		DefaultEvents(3)=(EventTemplate=EnteredStateEvent)
		DefaultEvents(4)=(EventTemplate=LeftStateEvent)
	End Object
	EventProvider=SceneEventComponent
}
