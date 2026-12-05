class UIOptionListBase extends UIObject
	native(UIPrivate)
	abstract
	implements(UIDataStorePublisher);

var(Style) UIStyleReference DecrementStyle;
var(Style) UIStyleReference IncrementStyle;
var const instanced UIOptionListButton DecrementButton;
var const instanced UIOptionListButton IncrementButton;
var class<UIOptionListButton> OptionListButtonClass;
var(OptionList) UIScreenValue_Extent ButtonSpacing;
var(Image) const editinline export noclear UIComp_DrawImage BackgroundImageComponent;
var(Data) const editinline export noclear UIComp_DrawString StringRenderComponent;
var(Sound) name IncrementCue;
var(Sound) name DecrementCue;
var(OptionList) bool bWrapOptions;
var(Data) UIDataStoreBinding DataSource;

const UIKEY_MoveCursorLeft = 'MoveCursorLeft';
const UIKEY_MoveCursorRight = 'MoveCursorRight';

native final function SetDataStoreBinding(string MarkupText, optional int BindingIndex=INDEX_NONE);
native final function string GetDataStoreBinding(optional int BindingIndex=INDEX_NONE);
native function bool RefreshSubscriberValue(optional int BindingIndex=INDEX_NONE);
native final function NotifyDataStoreValueUpdated(UIDataStore SourceDataStore, bool bValuesInvalidated,
	name PropertyTag, UIDataProvider SourceProvider, int ArrayIndex);
native final function GetBoundDataStores(out array<UIDataStore> OutBoundDataStores);
native final function ClearBoundDataStores();
native function bool SaveSubscriberValue(out array<UIDataStore> OutBoundDataStores, optional int BindingIndex=INDEX_NONE);
native function bool HasPrevValue();
native function bool HasNextValue();
native function OnMoveSelectionLeft(int PlayerIndex);
native function OnMoveSelectionRight(int PlayerIndex);

delegate UIOptionListButton CreateCustomDecrementButton(UIObject ButtonOwner);
delegate UIOptionListButton CreateCustomIncrementButton(UIObject ButtonOwner);

function Created(UIObject CreatedWidget, UIScreenObject CreatorContainer)
{
	if (CreatorContainer != None)
	{
		InitializeInternalControls();
	}
}

event Initialized()
{
	Super.Initialized();
	InitializeInternalControls();
}

function InitializeInternalControls()
{
	if (DecrementButton != None)
	{
		if (DecrementButton.BackgroundImageComponent != None)
		{
			DecrementButton.BackgroundImageComponent.ImageStyle=IncrementStyle;
		}
		DecrementButton.SetDockTarget(UIFACE_Top, self, UIFACE_Top);
		DecrementButton.SetDockTarget(UIFACE_Bottom, self, UIFACE_Bottom);
		DecrementButton.SetDockTarget(UIFACE_Right, self, UIFACE_Right);
		DecrementButton.OnClicked=OnButtonClicked;
	}
	if (IncrementButton != None)
	{
		if (IncrementButton.BackgroundImageComponent != None)
		{
			IncrementButton.BackgroundImageComponent.ImageStyle=DecrementStyle;
		}
		IncrementButton.SetDockTarget(UIFACE_Top, self, UIFACE_Top);
		IncrementButton.SetDockTarget(UIFACE_Bottom, self, UIFACE_Bottom);
		IncrementButton.SetDockTarget(UIFACE_Left, self, UIFACE_Left);
		IncrementButton.OnClicked=OnButtonClicked;
	}
}

function bool OnButtonClicked(UIScreenObject Sender, int PlayerIndex)
{
	if (Sender == None)
	{
		return false;
	}
	if (!Super.IsFocused(PlayerIndex))
	{
		SetFocus(None, PlayerIndex);
	}
	if (Sender == DecrementButton)
	{
		OnMoveSelectionLeft(PlayerIndex);
	}
	else
	{
		OnMoveSelectionRight(PlayerIndex);
	}
	return true;
}

defaultproperties
{
	DecrementStyle=(DefaultStyleTag=DefaultIncrementButtonStyle,RequiredStyleClass=class'UIStyle_Image')
	IncrementStyle=(DefaultStyleTag=DefaultDecrementButtonStyle,RequiredStyleClass=class'UIStyle_Image')
	OptionListButtonClass=class'UIOptionListButton'
	IncrementCue=SliderIncrement
	DecrementCue=SliderDecrement
	DataSource=(RequiredFieldType=DATATYPE_Collection,BindingIndex=-1)
	bSupportsPrimaryStyle=false
	PrivateFlags=1024
	OnCreate=Created
	Position=(Value[2]=256.0,Value[3]=32.0,ScaleType[2]=EVALPOS_PixelOwner,ScaleType[3]=EVALPOS_PixelOwner)
	DefaultStates=(class'UIState_Enabled',class'UIState_Disabled',class'UIState_Focused',class'UIState_Active',class'UIState_Pressed')

	Begin Object Class=UIComp_DrawImage Name=BackgroundImageTemplate
		StyleResolverTag="Background Image Style"
		ImageStyle=(DefaultStyleTag=ButtonBackground)
	End Object
	BackgroundImageComponent=BackgroundImageTemplate

	Begin Object Class=UIComp_DrawString Name=LabelStringRenderer
		StyleResolverTag="Caption Style"
		StringStyle=(DefaultStyleTag=DefaultLabelButtonStyle)
	End Object
	StringRenderComponent=LabelStringRenderer

	Begin Object Class=UIOptionListButton Name=DecrementButtonTemplate
		WidgetTag=DecrementButton
		TabIndex=0
		Position=(Value[2]=32.0,ScaleType[2]=EVALPOS_PixelOwner)
	End Object
	DecrementButton=DecrementButtonTemplate
	Children(0)=DecrementButtonTemplate

	Begin Object Class=UIOptionListButton Name=IncrementButtonTemplate
		WidgetTag=IncrementButton
		TabIndex=1
		Position=(Value[0]=224.0,ScaleType[0]=EVALPOS_PixelOwner)
	End Object
	IncrementButton=IncrementButtonTemplate
	Children(1)=IncrementButtonTemplate

	Begin Object Class=UIComp_Event Name=WidgetEventComponent
	End Object
	EventProvider=WidgetEventComponent
}
