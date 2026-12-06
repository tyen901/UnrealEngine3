class UIScreenObject extends UIRoot
	native(UserInterface)
	abstract
	placeable
	hidecategories(Object, UIRoot)
	dependson(OnlineSubsystem);

var(Presentation) UIScreenValue_Bounds Position;
var(Presentation) float ZDepth;
var(Presentation) bool bHidden;
var transient bool bInitialized;
var(Focus) const bool bNeverFocus;
var const bool bSupports3DPrimitives;
var noimport array<UIObject> Children;
var const array<class<UIState> > DefaultStates;
var class<UIState> InitialState;
var(States) const export editinline array<UIState> InactiveStates;
var const transient array<UIState> StateStack;
var const transient array<PlayerInteractionData> FocusControls;
var(Focus) transient array<UIFocusPropagationData> FocusPropagation;
var(Splitscreen) byte PlayerInputMask;
var(Presentation) float Opacity;
var export editinline UIComp_Event EventProvider;
var(Sound) name FocusedCue, MouseEnterCue, NavigateUpCue, NavigateDownCue, NavigateLeftCue, NavigateRightCue;

delegate NotifyActiveSkinChanged();

delegate bool OnRawInputKey(const out InputEventParameters EventParms);

delegate bool OnRawInputAxis(const out InputEventParameters EventParms);

delegate bool OnProcessInputKey(const out SubscribedInputEventParameters EventParms);

delegate bool OnProcessInputAxis(const out SubscribedInputEventParameters EventParms);

delegate NotifyPositionChanged(UIScreenObject Sender);

delegate NotifyResolutionChanged(const out Vector2D OldViewportsize, const out Vector2D NewViewportSize);

transient delegate NotifyActiveStateChanged(
	UIScreenObject Sender,
	int PlayerIndex,
	UIState NewlyActiveState,
	optional UIState PreviouslyActiveState
);

delegate NotifyVisibilityChanged(UIScreenObject SourceWidget, bool bIsVisible);

delegate OnPreRenderCallBack();

native final function bool IsInitialized();

native final function CreatePlayerData(int PlayerIndex, LocalPlayer AddedPlayer);

native final function RemovePlayerData(int PlayerIndex, LocalPlayer RemovedPlayer);

native final function InitializePlayerTracking();

native final function LocalPlayer GetPlayerOwner(optional int PlayerIndex);

native final static function bool PlayUISound(name SoundCueName, optional int PlayerIndex);

native final function UIObject CreateWidget(
	UIScreenObject Owner,
	class<UIObject> WidgetClass,
	optional Object WidgetArchetype,
	optional name WidgetName
);

native final function Initialize(UIScene inOwnerScene, optional UIObject inOwner);

native function int InsertChild(UIObject NewChild, optional int InsertIndex, optional bool bRenameExisting);

native final function bool RemoveChild(UIObject ExistingChild, optional array<UIObject> ExclusionSet);

native final function array<UIObject> RemoveChildren(array<UIObject> ChildrenToRemove);

native final function bool ReplaceChild(UIObject ExistingChild, UIObject NewChild);

native final function UIObject FindChild(name WidgetName, optional bool bRecurse);

native final function UIObject FindChildUsingID(WIDGET_ID WidgetID, optional bool bRecurse);

native final function int FindChildIndex(name WidgetName);

native final function bool ContainsChild(UIObject Child, optional bool bRecurse);

native final function bool ContainsChildOfClass(class<UIObject> SearchClass, optional bool bRecurse);

native final function array<UIObject> GetChildren(optional bool bRecurse, optional array<UIObject> ExclusionSet);

native final function int GetObjectCount();

native final function RequestSceneUpdate(
	bool bDockingStackChanged,
	bool bPositionsChanged,
	optional bool bNavLinksOutdated,
	optional bool bWidgetStylesChanged
);

native final function RequestFormattingUpdate();

native final function RequestPrimitiveReview(bool bReinitializePrimitives, bool bReviewPrimitiveUsage);

native function RebuildNavigationLinks();

native final function bool GetViewportOffset(out Vector2D out_ViewportOffset);

native final function float GetViewportScale();

native final function bool GetViewportOrigin(out Vector2D out_ViewportOrigin);

native final function bool GetViewportSize(out Vector2D out_ViewportSize);

native final function float GetViewportWidth();

native final function float GetViewportHeight();

native final function ActivateEventByClass(
	int PlayerIndex,
	class<UIEvent> EventClassToActivate,
	optional Object InEventActivator,
	optional bool bActivateImmediately,
	optional array<int> IndicesToActivate,
	optional out array<UIEvent> out_ActivatedEvents
);

native final function FindEventsOfClass(
	class<UIEvent> EventClassToFind,
	out array<UIEvent> out_EventInstances,
	optional UIState LimitScope,
	optional bool bExactClass
);

native function bool SetEnabled(bool bEnabled, optional int PlayerIndex);

native final function UIState GetCurrentState(optional int PlayerIndex);

native final function bool HasActiveStateOfClass(
	class<UIState> StateClass,
	int PlayerIndex,
	optional out int StateIndex
);

native final function bool ActivateState(UIState StateToActivate, int PlayerIndex);

native final function bool ActivateStateByClass(
	class<UIState> StateToActivate,
	int PlayerIndex,
	optional out UIState StateThatWasAdded
);

native final function bool DeactivateState(UIState StateToRemove, int PlayerIndex);

native final function bool DeactivateStateByClass(
	class<UIState> StateToRemove,
	int PlayerIndex,
	optional out UIState StateThatWasRemoved
);

native final function bool ConditionalPropagateEnabledState(int PlayerIndex, optional bool bForce);

native final function bool IsHoldingCtrl(int ControllerId);

native final function bool IsHoldingAlt(int ControllerId);

native final function bool IsHoldingShift(int ControllerId);

native function bool FocusFirstControl(UIScreenObject Sender, optional int PlayerIndex);

native function bool FocusLastControl(UIScreenObject Sender, optional int PlayerIndex);

native function bool NextControl(UIScreenObject Sender, optional int PlayerIndex);

native function bool PrevControl(UIScreenObject Sender, optional int PlayerIndex);

native function bool NavigateFocus(UIScreenObject Sender, EUIWidgetFace Direction, optional int PlayerIndex);

native final function bool IsNeverFocused();

native function bool CanAcceptFocus(optional int PlayerIndex);

native final function bool CanPropagateFocusFor(UIObject TestChild);

native function bool SetFocus(UIScreenObject Sender, optional int PlayerIndex);

native function bool SetFocusToChild(optional UIObject ChildToFocus, optional int PlayerIndex);

native function bool KillFocus(UIScreenObject Sender, optional int PlayerIndex);

native final function UIObject GetFocusedControl(optional bool bRecurse, optional int PlayerIndex);

native final function UIObject GetLastFocusedControl(optional bool bRecurse, optional int PlayerIndex);

native final function OverrideLastFocusedControl(int PlayerIndex, UIObject ChildToFocus);

native final function bool IsEnabled(optional int PlayerIndex, optional bool bCheckOwnerChain);

native final function bool IsFocused(optional int PlayerIndex);

native final function bool IsActive(optional int PlayerIndex);

native final function bool IsPressed(optional int PlayerIndex);

native final function bool AcceptsPlayerInput(int PlayerIndex);

native final static function int GetActivePlayerCount();

native final function int GetSupportedPlayerCount();

native final function int GetBestPlayerIndex();

native final function SetPosition(
	float NewValue,
	EUIWidgetFace Face,
	optional EPositionEvalType InputType,
	optional bool bZeroOrigin
);

native final function float GetPosition(
	EUIWidgetFace Face,
	optional EPositionEvalType OutputType,
	optional bool bZeroOrigin,
	optional bool bIgnoreDockPadding
);

native final function float GetBounds(
	EUIOrientation Dimension,
	optional EPositionEvalType OutputType,
	optional bool bIgnoreDockPadding
);

native final function Vector GetPositionVector(optional bool bIncludeParentPosition);

native final function GetDockedWidgets(
	out array<UIObject> out_DockedWidgets,
	optional EUIWidgetFace SourceFace,
	optional EUIWidgetFace TargetFace
);

native final function Vector Project(const out Vector CanvasPosition);

native final function Vector DeProject(const out Vector PixelPosition);

native final function Vector4 CanvasToScreen(const out Vector CanvasPosition);

native final function Vector2D ScreenToPixel(const out Vector4 ScreenPosition);

native final function Vector4 PixelToScreen(const out Vector2D PixelPosition);

native final function Vector ScreenToCanvas(const out Vector4 ScreenPosition);

native final function Vector PixelToCanvas(const out Vector2D PixelPosition);

native final function Matrix GetCanvasToScreen();

native final function Matrix GetInverseCanvasToScreen();

native final function float GetAspectRatioAutoScaleFactor(optional Font BaseFont);

native final function string GetWidgetPathName();

event Initialized();

event PostInitialize();

event AddedChild(UIScreenObject WidgetOwner, UIObject NewChild);

event RemovedChild(UIScreenObject WidgetOwner, UIObject OldChild, optional array<UIObject> ExclusionSet);

event RemovedFromParent(UIScreenObject WidgetOwner);

event bool IsLoggedIn(optional int ControllerId = -1, optional bool bRequireOnlineLogin)
{
	if (ControllerId == -1)
	{
		ControllerId = GetBestControllerId();
	}
	return class'UIInteraction'.static.IsLoggedIn(ControllerId, bRequireOnlineLogin);
}

private final function PrivateSetVisibility(bool bVisible)
{
	local bool bCouldAcceptFocus;

	if (bHidden == bVisible)
	{
		bCouldAcceptFocus = CanAcceptFocus(GetBestPlayerIndex());
		bHidden = (!bVisible);
		NotifyVisibilityChanged(self, bVisible);
		if (bCouldAcceptFocus != CanAcceptFocus(GetBestPlayerIndex()))
		{
			RequestSceneUpdate(false, false, true);
		}
	}
}

event SetVisibility(bool bIsVisible)
{
	PrivateSetVisibility(bIsVisible);
}

final function bool IsVisible()
{
	return !bHidden;
}

final function bool IsHidden()
{
	return bHidden;
}

final event EnablePlayerInput(byte PlayerIndex, optional bool bRecurse = true)
{
	local byte NewPlayerInputMask;

	if ((int(PlayerIndex) >= 0) && (int(PlayerIndex) < MAX_SUPPORTED_GAMEPADS))
	{
		if (int(PlayerInputMask) == 255)
		{
			PlayerInputMask = 0;
		}
		NewPlayerInputMask = byte((int(PlayerInputMask) | (1 << int(PlayerIndex))));
		SetInputMask(NewPlayerInputMask, bRecurse);
	}
}

final event DisablePlayerInput(byte PlayerIndex, optional bool bRecurse = true)
{
	local byte NewPlayerInputMask;

	if ((int(PlayerIndex) >= 0) && (int(PlayerIndex) < MAX_SUPPORTED_GAMEPADS))
	{
		NewPlayerInputMask = byte((int(PlayerInputMask) & (~(1 << int(PlayerIndex)))));
		if (int(NewPlayerInputMask) == 0)
		{
			NewPlayerInputMask = 255;
		}
		SetInputMask(NewPlayerInputMask, bRecurse);
	}
}

event SetInputMask(byte NewInputMask, optional bool bRecurse = true)
{
	local int I;

	PlayerInputMask = NewInputMask;
	if (bRecurse)
	{
		I = 0;
		while (I < Children.Length)
		{
			Children[I].SetInputMask(NewInputMask, true);
			I++;
		}
	}
}

event GetSupportedUIActionKeyNames(out array<name> out_KeyNames);

function UIScreenObject GetParent();

function OnChangeVisibility(UIAction_ChangeVisibility Action)
{
	SetVisibility(Action.bVisible);
}

final function bool EnableWidget(int PlayerIndex)
{
	return SetEnabled(true, PlayerIndex);
}

final function bool DisableWidget(int PlayerIndex)
{
	return SetEnabled(false, PlayerIndex);
}

function OnConsoleCommand(UIAction_ConsoleCommand Action)
{
	local LocalPlayer PlayerOwner;

	PlayerOwner = GetPlayerOwner();
	if ((PlayerOwner != None) && (PlayerOwner.Actor != None))
	{
		PlayerOwner.Actor.ConsoleCommand(Action.Command);
	}
}

function int GetBestControllerId()
{
	local LocalPlayer LP;
	local int PlayerIndex;
	local int ControllerId;

	LP = GetPlayerOwner();
	if (LP != None)
	{
		ControllerId = LP.ControllerId;
	}
	else
	{
		PlayerIndex = GetBestPlayerIndex();
		ControllerId = class'UIInteraction'.static.GetPlayerControllerId(PlayerIndex);
	}
	return ControllerId;
}

function OnlineSubsystem.ELoginStatus GetLoginStatus(optional int ControllerId = -1)
{
	if (ControllerId == -1)
	{
		ControllerId = GetBestControllerId();
	}
	return class'UIInteraction'.static.GetLoginStatus(ControllerId);
}

function bool HasLinkConnection()
{
	return class'UIInteraction'.static.HasLinkConnection();
}

function bool CanPlayOnline(optional int ControllerId = GetBestControllerId())
{
	return class'UIInteraction'.static.CanPlayOnline(ControllerId);
}

function OnlineSubsystem.ENATType GetNATType()
{
	return class'UIInteraction'.static.GetNATType();
}

function OnShowFriendsUI(UIAction_ShowFriendsUI Action)
{
	local OnlineSubsystem OnlineSub;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		OnlineSub.PlayerInterface.ShowFriendsUI(byte(class'UIInteraction'.static.GetPlayerControllerId(Action.PlayerIndex)));
	}
}

function OnShowPlayersUI(UIAction_ShowPlayersUI Action)
{
	local OnlineSubsystem OnlineSub;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if ((OnlineSub != None) && (OnlineSub.PlayerInterfaceEx != None))
	{
		OnlineSub.PlayerInterfaceEx.ShowPlayersUI(byte(class'UIInteraction'.static.GetPlayerControllerId(Action.PlayerIndex)));
	}
}

function OnShowAchievementsUI(UIAction_ShowAchievementsUI Action)
{
	local OnlineSubsystem OnlineSub;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		if (OnlineSub.PlayerInterfaceEx != None)
		{
			OnlineSub.PlayerInterfaceEx.ShowAchievementsUI(byte(class'UIInteraction'.static.GetPlayerControllerId(Action.PlayerIndex)));
		}
	}
}

function OnShowFriendInviteUI(UIAction_ShowFriendInviteUI Action)
{
	local OnlineSubsystem OnlineSub;
	local OnlineSubsystem.UniqueNetId Friend;

	Friend.Uid[0] = 0;
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if ((OnlineSub != None) && (OnlineSub.PlayerInterfaceEx != None))
	{
		OnlineSub.PlayerInterfaceEx.ShowFriendsInviteUI(byte(class'UIInteraction'.static.GetPlayerControllerId(Action.PlayerIndex)), Friend);
	}
}

function OnShowMessagesUI(UIAction_ShowMessagesUI Action)
{
	local OnlineSubsystem OnlineSub;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		if (OnlineSub.PlayerInterfaceEx != None)
		{
			OnlineSub.PlayerInterfaceEx.ShowMessagesUI(byte(class'UIInteraction'.static.GetPlayerControllerId(Action.PlayerIndex)));
		}
	}
}

function OnShowFeedbackUI(UIAction_ShowFeedbackUI Action)
{
	local OnlineSubsystem OnlineSub;
	local OnlineSubsystem.UniqueNetId Player;

	Player.Uid[0] = 0;
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		if (OnlineSub.PlayerInterfaceEx != None)
		{
			OnlineSub.PlayerInterfaceEx.ShowFeedbackUI(byte(class'UIInteraction'.static.GetPlayerControllerId(Action.PlayerIndex)), Player);
		}
	}
}

function OnShowGamerCardUI(UIAction_ShowGamerCardUI Action)
{
	local OnlineSubsystem OnlineSub;
	local OnlineSubsystem.UniqueNetId Player;

	Player.Uid[0] = 0;
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		if (OnlineSub.PlayerInterfaceEx != None)
		{
			OnlineSub.PlayerInterfaceEx.ShowGamerCardUI(byte(class'UIInteraction'.static.GetPlayerControllerId(Action.PlayerIndex)), Player);
		}
	}
}

function OnShowContentMarketplaceUI(UIAction_ShowContentMarketplaceUI Action)
{
	local OnlineSubsystem OnlineSub;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		if (OnlineSub.PlayerInterfaceEx != None)
		{
			OnlineSub.PlayerInterfaceEx.ShowContentMarketplaceUI(byte(class'UIInteraction'.static.GetPlayerControllerId(Action.PlayerIndex)));
		}
	}
}

function OnShowMembershipMarketplaceUI(UIAction_ShowMembershipMarketplaceUI Action)
{
	local OnlineSubsystem OnlineSub;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		if (OnlineSub.PlayerInterfaceEx != None)
		{
			OnlineSub.PlayerInterfaceEx.ShowMembershipMarketplaceUI(byte(class'UIInteraction'.static.GetPlayerControllerId(Action.PlayerIndex)));
		}
	}
}

function OnSetControllerId(UIAction_SetControllerId Action)
{
	local LocalPlayer PlayerOwner;

	if (((Action != None) && (Action.GamepadID >= 0)) && (Action.GamepadID < 4))
	{
		PlayerOwner = GetPlayerOwner();
		if (PlayerOwner != None)
		{
			PlayerOwner.SetControllerId(Action.GamepadID);
			Action.PlayerIndex = class'UIInteraction'.static.GetPlayerIndex(PlayerOwner.ControllerId);
		}
	}
}

function LogCurrentState(int Indent);

defaultproperties
{
	DefaultStates(0)=class'UIState_Enabled'
	DefaultStates(1)=class'UIState_Disabled'
	InitialState=class'UIState_Enabled'
	PlayerInputMask=255
	Opacity=1.0
	FocusedCue=Focused
	NavigateUpCue=NavigateUp
	NavigateDownCue=NavigateDown
	NavigateLeftCue=NavigateLeft
	NavigateRightCue=NavigateRight
}
