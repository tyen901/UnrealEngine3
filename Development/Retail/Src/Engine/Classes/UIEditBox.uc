class UIEditBox extends UIObject
	native(UIPrivate)
	placeable
	implements(UIDataStorePublisher);

enum EEditBoxCharacterSet
{
	CHARSET_All,
	CHARSET_NoSpecial,
	CHARSET_AlphaOnly,
	CHARSET_NumericOnly,
	CHARSET_AlphaNumeric
};

var() UIDataStoreBinding DataSource;
var() const editinline export noclear UIComp_DrawStringEditbox StringRenderComponent;
var() const editinline export UIComp_DrawImage BackgroundImageComponent;
var() const localized string InitialValue;
var() bool bReadOnly;
var() bool bPasswordMode;
var() int MaxCharacters;
var() EEditBoxCharacterSet CharacterSet;

delegate bool OnSubmitText(UIEditBox Sender, int PlayerIndex);

final function SetBackgroundImage(Surface NewImage)
{
	if (BackgroundImageComponent != None)
	{
		BackgroundImageComponent.SetImage(NewImage);
	}
}

native final function SetValue(string NewText, optional int PlayerIndex, optional bool bSkipNotification);
native final function string GetValue(optional bool bReturnUserText);
native function int CalculateCaretPositionFromCursorLocation(int PlayerIndex);
native final function SetDataStoreBinding(string MarkupText, optional int BindingIndex=INDEX_NONE);
native final function string GetDataStoreBinding(optional int BindingIndex=INDEX_NONE) const;
native final function bool RefreshSubscriberValue(optional int BindingIndex=INDEX_NONE);
native final function NotifyDataStoreValueUpdated(UIDataStore SourceDataStore, bool bValuesInvalidated,
	name PropertyTag, UIDataProvider SourceProvider, int ArrayIndex);
native function GetBoundDataStores(out array<UIDataStore> out_BoundDataStores);
native final function ClearBoundDataStores();
native function bool SaveSubscriberValue(out array<UIDataStore> out_BoundDataStores, optional int BindingIndex=INDEX_NONE);

event Initialized()
{
	Super.Initialized();
	if (bReadOnly && EventProvider != None)
	{
		EventProvider.DisabledEventAliases.AddItem('Consume');
	}
}

final function bool IsReadOnly()
{
	return bReadOnly;
}

function SetReadOnly(bool bShouldBeReadOnly)
{
	bReadOnly = bShouldBeReadOnly;
	if (EventProvider != None)
	{
		if (bReadOnly)
		{
			EventProvider.DisabledEventAliases.AddItem('Consume');
		}
		else
		{
			EventProvider.DisabledEventAliases.RemoveItem('Consume');
		}
	}
}

final function IgnoreMarkup(bool bShouldIgnoreMarkup)
{
	StringRenderComponent.bIgnoreMarkup = bShouldIgnoreMarkup;
}

function OnSetLabelText(UIAction_SetLabelText Action)
{
	SetValue(Action.NewText, Action.PlayerIndex);
}

function OnGetTextValue(UIAction_GetTextValue Action)
{
	Action.StringValue = GetValue(true);
}

defaultproperties
{
	Begin Object Class=UIComp_Event Name=WidgetEventComponent
	End Object
	EventProvider=WidgetEventComponent

	Begin Object Class=UIComp_DrawStringEditbox Name=EditboxStringRenderer
		StringCaret=(bDisplayCaret=true)
		bIgnoreMarkup=true
	End Object
	StringRenderComponent=EditboxStringRenderer

	Begin Object Class=UIComp_DrawImage Name=EditboxBackgroundTemplate
		StyleResolverTag="Background Image Style"
	End Object
	BackgroundImageComponent=EditboxBackgroundTemplate

	DataSource=(Subscriber=None,RequiredFieldType=DATATYPE_Property,MarkupString="",BindingIndex=-1,DataStoreName=None,DataStoreField=None,ResolvedDataStore=None)
	InitialValue="Initial Editbox Value"
	PrimaryStyle=(DefaultStyleTag=DefaultEditboxStyle,RequiredStyleClass=class'UIStyle_Combo')
	bSupportsPrimaryStyle=false
	DefaultStates=(class'UIState_Enabled',class'UIState_Disabled',class'UIState_Focused',class'UIState_Active',class'UIState_Pressed')
}
