class UIComboBox extends UIObject
	native(UserInterface)
	placeable
	implements(UIDataStorePublisher);

var const class<UIEditBox> ComboEditboxClass;
var const class<UIToggleButton> ComboButtonClass;
var const class<UIList> ComboListClass;
var() const editinline noclear UIEditBox ComboEditbox;
var() const editinline noclear UIToggleButton ComboButton;
var() const editinline noclear UIList ComboList;
var(Presentation) const export editinline UIComp_DrawCaption CaptionRenderComponent;
var(Presentation) const export editinline UIComp_DrawImage BackgroundRenderComponent;
var(Data) const editconst databinding UIDataStoreBinding CaptionDataSource;
var(Sound) name OpenList, DecrementCue;
var() bool bLockSelectedItem;
var(Presentation) bool bDockListToButton;

public delegate UIEditBox CreateCustomComboEditbox(UIComboBox EditboxOwner);

public delegate UIToggleButton CreateCustomComboButton(UIComboBox ButtonOwner);

public delegate UIList CreateCustomComboList(UIComboBox ListOwner);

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

native public function GetBoundDataStores(out array<UIDataStore> out_BoundDataStores);

native public function ClearBoundDataStores();

native public function bool SaveSubscriberValue(out array<UIDataStore> out_BoundDataStores, optional int BindingIndex);

public event PostInitialize()
{
	Super.PostInitialize();
	if (ComboButton != None)
	{
		ComboButton.OnPressed = ButtonPressed;
		ComboButton.OnClicked = None;
	}
	if (ComboList != None)
	{
		ComboList.OnValueChanged = SelectedItemChanged;
		ComboList.OnSubmitSelection = ListItemSelected;
	}
	if (ComboEditbox != None)
	{
		ComboEditbox.OnValueChanged = EditboxTextChanged;
		ComboEditbox.OnPressed = EditboxPressed;
		if (ComboEditbox.IsReadOnly())
		{
			ComboEditbox.OnClicked = None;
		}
	}
	ConditionalPropagateEnabledState(GetBestPlayerIndex());
}

public event SetVisibility(bool bIsVisible)
{
	Super.SetVisibility(bIsVisible);
	HideList();
}

public event ShowList(optional int PlayerIndex = GetBestPlayerIndex())
{
	if (ComboList != None)
	{
		ComboList.SetVisibility(true);
		ComboButton.SetValue(true, PlayerIndex);
		ComboList.SetFocus(None, PlayerIndex);
		ComboList.SetTopIndex(ComboList.Index);
	}
}

public event HideList(optional int PlayerIndex = GetBestPlayerIndex())
{
	if (ComboList != None)
	{
		ComboButton.SetValue(false, PlayerIndex);
		ComboList.SetVisibility(false);
	}
}

public function SetEditboxText(
	string NewText,
	int PlayerIndex,
	optional bool bListItemsOnly,
	optional bool bSkipNotification
)
{
	if (ComboEditbox != None)
	{
		ComboEditbox.SetValue(NewText, PlayerIndex, bSkipNotification);
	}
}

final public function bool IsListDockedToButton()
{
	return bDockListToButton;
}

public function SetListDocking(bool bDockToButton)
{
	if (bDockListToButton != bDockToButton)
	{
		bDockListToButton = bDockToButton;
		if (ComboList != None)
		{
			if (bDockListToButton && (ComboButton != None))
			{
				ComboList.SetDockTarget(UIFACE_Right, ComboButton, UIFACE_Left);
			}
			else
			{
				ComboList.SetDockTarget(UIFACE_Right, self, UIFACE_Right);
			}
			ComboList.RequestFormattingUpdate();
		}
	}
}

public function EditboxPressed(UIScreenObject EventObject, int PlayerIndex)
{
	if (((ComboList != None) && ComboList.IsHidden()) && ComboEditbox.IsReadOnly())
	{
		ComboEditbox.OnClicked = ShowListClickHandler;
	}
}

public function ButtonPressed(UIScreenObject EventObject, int PlayerIndex)
{
	if ((ComboList != None) && ComboList.IsHidden())
	{
		ComboButton.OnClicked = ShowListClickHandler;
	}
}

public function bool ShowListClickHandler(UIScreenObject EventObject, int PlayerIndex)
{
	local bool bResult;

	if (ComboList != None)
	{
		ShowList(PlayerIndex);
		UIObject(EventObject).OnClicked = None;
		bResult = true;
	}
	return bResult;
}

public function EditboxTextChanged(UIObject Sender, int PlayerIndex)
{
	NotifyValueChanged(PlayerIndex, 1);
}

public function SelectedItemChanged(UIObject Sender, int PlayerIndex)
{
	local string SelectedItemText;

	if ((((ComboEditbox != None) && (Sender == ComboList)) && (ComboList != None)) && ComboList.IsHidden())
	{
		SelectedItemText = ComboList.GetElementValue(ComboList.Index);
		SetEditboxText(SelectedItemText, PlayerIndex, true, true);
		NotifyValueChanged(PlayerIndex, 2);
	}
}

public function ListItemSelected(UIList Sender, optional int PlayerIndex = GetBestPlayerIndex())
{
	if (ComboEditbox != None)
	{
		SetEditboxText(Sender.GetElementValue(Sender.Index), PlayerIndex, true, true);
		HideList();
		ComboEditbox.SetFocus(None, PlayerIndex);
		NotifyValueChanged(PlayerIndex, 2);
	}
}

public function OnGetTextValue(UIAction_GetTextValue Action)
{
	if (ComboEditbox != None)
	{
		ComboEditbox.OnGetTextValue(Action);
	}
}

defaultproperties
{
	ComboEditboxClass=class'UIEditBox'
	ComboButtonClass=class'UIToggleButton'
	ComboListClass=class'UIList'
	CaptionDataSource=(RequiredFieldType=DATATYPE_Property,BindingIndex=2)
	PrivateFlags=1024
	bSupportsPrimaryStyle=false
	Position=(Value(2)=256,Value(3)=32,ScaleType(2)=EVALPOS_PixelOwner,ScaleType(3)=EVALPOS_PixelOwner)
	DefaultStates=(class'UIState_Enabled',class'UIState_Disabled',class'UIState_Active',class'UIState_Focused',class'UIState_Pressed')

	Begin Object Name=WidgetEventComponent
	End Object
	EventProvider=WidgetEventComponent
}
