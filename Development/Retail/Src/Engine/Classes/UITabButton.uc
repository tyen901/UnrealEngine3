class UITabButton extends UILabelButton
	native(UserInterface)
	notplaceable;

var() editconst editinline UITabPage TabPage;

public delegate bool IsActivationAllowed(UITabButton Sender, int PlayerIndex);

public event AddedChild(UIScreenObject WidgetOwner, UIObject NewChild)
{
	local UITabPage ChildPage;

	Super.AddedChild(WidgetOwner, NewChild);
	if (WidgetOwner == self)
	{
		ChildPage = UITabPage(NewChild);
		if (ChildPage != None)
		{
			if ((TabPage != None) && (TabPage != ChildPage))
			{
				RemoveChild(TabPage);
			}
			TabPage = ChildPage;
			ChildPage.TabIndex = 0;
		}
	}
}

public event RemovedChild(UIScreenObject WidgetOwner, UIObject OldChild, optional array<UIObject> ExclusionSet)
{
	Super.RemovedChild(WidgetOwner, OldChild, ExclusionSet);
	if ((WidgetOwner == self) && (OldChild == TabPage))
	{
		TabPage = None;
	}
}

public event RemovedFromParent(UIScreenObject WidgetOwner)
{
	Super.RemovedFromParent(WidgetOwner);
	OnClicked = None;
}

native final public function bool CanActivateButton(int PlayerIndex);

native final public function bool IsTargeted(optional int PlayerIndex, optional out int StateIndex);

public function UITabPage GetTabPage()
{
	return TabPage;
}

public function OnStateChanged(
	UIScreenObject Sender,
	int PlayerIndex,
	UIState NewlyActiveState,
	optional UIState PreviouslyActiveState
)
{
	local int StateIndex;

	if ((Sender == self) && (UIState_Focused(NewlyActiveState) != None))
	{
		while (IsTargeted(PlayerIndex, StateIndex))
		{
			if (!DeactivateState(StateStack[StateIndex], PlayerIndex))
			{
				break;
			}
		}
	}
}

defaultproperties
{
	Begin Object Name=BackgroundImageTemplate
		StyleResolverTag=TabButtonBackgroundStyle
	End Object
	BackgroundImageComponent=BackgroundImageTemplate
	Begin Object Name=LabelStringRenderer
		StyleResolverTag=TabButtonCaptionStyle
	End Object
	StringRenderComponent=LabelStringRenderer
	Begin Object Name=WidgetEventComponent
		DisabledEventAliases(0)=NextControl
		DisabledEventAliases(1)=PrevControl
		DisabledEventAliases(2)=NavFocusUp
		DisabledEventAliases(3)=NavFocusDown
		DisabledEventAliases(4)=NavFocusLeft
		DisabledEventAliases(5)=NavFocusRight
	End Object
	EventProvider=WidgetEventComponent
	PrivateFlags=931
	DefaultStates(5)=class'UIState_TargetedTab'
	NotifyActiveStateChanged=OnStateChanged
}
