class UITabPage extends UIContainer
	native(UserInterface)
	placeable
	hidedropdown
	implements(UIDataStoreSubscriber);

const CAPTION_DATABINDING_INDEX = 0;
const TOOLTIP_DATABINDING_INDEX = 1;
const DESCRIPTION_DATABINDING_INDEX = 2;

var const class<UITabButton> ButtonClass;
var UITabButton TabButton;
var(Data) UIDataStoreBinding ButtonCaption, ButtonToolTip, PageDescription;

public event bool ActivatePage(int PlayerIndex, bool bActivate, optional bool bTakeFocus = true)
{
	local bool bResult;
	local array<int> IndicesToActivate;

	bResult = true;
	if (bActivate)
	{
		if (CanActivatePage(PlayerIndex))
		{
			SetVisibility(true);
			if (bTakeFocus)
			{
				if ((TabButton != None) && TabButton.IsTargeted())
				{
					TabButton.DeactivateStateByClass(class'UIState_TargetedTab', PlayerIndex);
				}
				if (!SetFocus(None, PlayerIndex))
				{
					SetVisibility(false);
					bResult = false;
				}
			}
			else if ((TabButton != None) && (!TabButton.IsTargeted()))
			{
				TabButton.ActivateStateByClass(class'UIState_TargetedTab', PlayerIndex);
			}
		}
		else
		{
			bResult = false;
		}
	}
	else
	{
		if ((TabButton != None) && TabButton.IsTargeted())
		{
			TabButton.DeactivateStateByClass(class'UIState_TargetedTab', PlayerIndex);
		}
		SetVisibility(false);
	}
	if (bResult)
	{
		IndicesToActivate[0] = (bActivate ? 0 : 1);
		ActivateEventByClass(PlayerIndex, class'UIEvent_TabPageActivated', self, false, IndicesToActivate);
	}
	return bResult;
}

protected static event UITabButton CreateTabButton(UITabControl TabControl)
{
	local UITabButton NewTabButton;

	if (TabControl != None)
	{
		NewTabButton = UITabButton(TabControl.CreateWidget(TabControl, default.ButtonClass));
	}
	return NewTabButton;
}

public event bool LinkToTabButton(UITabButton NewButton, UITabControl TabControl)
{
	local bool bResult;
	local UIObject CurrentOwner;
	local UITabControl CurrentTabControl;

	if (NewButton != None)
	{
		CurrentOwner = GetOwner();
		if (CurrentOwner != None)
		{
			CurrentTabControl = GetOwnerTabControl();
			if (CurrentTabControl != TabControl)
			{
				if (CurrentTabControl != None)
				{
					CurrentTabControl.RemovePage(self, GetBestPlayerIndex());
				}
				else
				{
					CurrentOwner.RemoveChild(self);
				}
			}
			else if ((((CurrentOwner == NewButton) && CurrentOwner.ContainsChild(self, false)) && (TabButton == NewButton)) && (NewButton.GetDataStoreBinding() == ButtonCaption.MarkupString))
			{
				bResult = true;
			}
		}
		if ((!bResult) && ((NewButton.InsertChild(self) != -1) || NewButton.ContainsChild(self, false)))
		{
			TabButton = NewButton;
			NewButton.SetDataStoreBinding(ButtonCaption.MarkupString);
			bResult = true;
		}
	}
	return bResult;
}

public event RemovedFromParent(UIScreenObject WidgetOwner)
{
	Super.RemovedFromParent(WidgetOwner);
	if (WidgetOwner == TabButton)
	{
		TabButton = None;
	}
}

native final public function UITabControl GetOwnerTabControl();

public function UITabButton GetTabButton(optional UITabControl TabControl = None)
{
	if ((TabControl != None) && (TabButton == None))
	{
		LinkToTabButton(CreateTabButton(TabControl), TabControl);
	}
	return TabButton;
}

native final public function SetDataStoreBinding(string MarkupText, optional int BindingIndex);

native final public function string GetDataStoreBinding(optional int BindingIndex);

native final public function bool RefreshSubscriberValue(optional int BindingIndex);

native final public function NotifyDataStoreValueUpdated(
	UIDataStore SourceDataStore,
	bool bValuesInvalidated,
	name PropertyTag,
	UIDataProvider SourceProvider,
	int ArrayIndex
);

native final public function GetBoundDataStores(out array<UIDataStore> out_BoundDataStores);

native final public function ClearBoundDataStores();

public function AddedToTabControl(UITabControl TabControl);

public function bool CanActivatePage(int PlayerIndex)
{
	local bool bResult;

	if (TabButton != None)
	{
		if (TabButton.CanActivateButton(PlayerIndex))
		{
			bResult = true;
		}
	}
	return bResult;
}

public function OnActiveStateChanged(
	UIScreenObject Sender,
	int PlayerIndex,
	UIState NewlyActiveState,
	optional UIState PreviouslyActiveState
)
{
	local array<int> IndicesToActivate;
	local bool bEnabledState;
	local bool bDisabledState;

	if (PreviouslyActiveState != None)
	{
		bEnabledState = (UIState_Enabled(NewlyActiveState) != None);
		bDisabledState = (UIState_Disabled(NewlyActiveState) != None);
		if (bEnabledState || bDisabledState)
		{
			IndicesToActivate[0] = (bEnabledState ? 0 : 1);
			ActivateEventByClass(PlayerIndex, class'UIEvent_TabPageEnabled', self, false, IndicesToActivate);
		}
	}
}

public function SetTabCaption(string NewButtonMarkup)
{
	TabButton.SetDataStoreBinding(NewButtonMarkup);
}

public function bool IsActivePage()
{
	local UITabControl TCOwner;

	TCOwner = GetOwnerTabControl();
	return (TCOwner != None) && (TCOwner.ActivePage == self);
}

defaultproperties
{
	ButtonClass=class'UITabButton'
	ButtonToolTip=(RequiredFieldType=DATATYPE_Property,BindingIndex=TOOLTIP_DATABINDING_INDEX)
	PageDescription=(RequiredFieldType=DATATYPE_Property,BindingIndex=DESCRIPTION_DATABINDING_INDEX)
	PrivateFlags=640
	NotifyActiveStateChanged=OnActiveStateChanged
}
