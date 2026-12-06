class UILabel extends UIObject
	native
	hidecategories(Object, UIRoot)
	implements(UIDataStoreSubscriber,UIStringRenderer);

var private native const noexport Pointer VfTable_IUIDataStoreSubscriber;
var private native const noexport Pointer VfTable_IUIStringRenderer;
var(Data) private UIDataStoreBinding DataSource;
var(Data) noclear const export editinline UIComp_DrawString StringRenderComponent;
var(Image) const export editinline UIComp_DrawImage LabelBackground;

native final function SetValue(string NewText);

native final function SetTextAlignment(UIRoot.EUIAlignment Horizontal, UIRoot.EUIAlignment Vertical);

native final function SetDataStoreBinding(string MarkupText, optional int BindingIndex);

native final function string GetDataStoreBinding(optional int BindingIndex);

native final function bool RefreshSubscriberValue(optional int BindingIndex);

native final function NotifyDataStoreValueUpdated(UIDataStore SourceDataStore, bool bValuesInvalidated, name PropertyTag, UIDataProvider SourceProvider, int ArrayIndex);

native final function GetBoundDataStores(out array<UIDataStore> out_BoundDataStores);

native final function ClearBoundDataStores();

final function SetArrayValue(array<string> ValueArray)
{
	local string Str;

	JoinArray(ValueArray, Str, "\n", false);
	SetValue(Str);
}

function string GetValue()
{
	return StringRenderComponent.super(UILabel).GetValue();
}

final function IgnoreMarkup(bool bShouldIgnoreMarkup)
{
	StringRenderComponent.bIgnoreMarkup = bShouldIgnoreMarkup;
}

function OnSetLabelText(UIAction_SetLabelText Action)
{
	SetValue(Action.NewText);
}

function OnGetTextValue(UIAction_GetTextValue Action)
{
	Action.StringValue = GetValue();
}

defaultproperties
{
	Begin Object Name=WidgetEventComponent
	End Object
	Begin Object Class=Engine.UIComp_DrawString Name=LabelStringRenderer
	End Object
	DataSource=(Subscriber=None,RequiredFieldType=DATATYPE_Property,MarkupString="Initial Label Text",BindingIndex=-1,DataStoreName="None",DataStoreField="None",ResolvedDataStore=None)
	StringRenderComponent=LabelStringRenderer
	PrimaryStyle=(RequiredStyleClass=Class'Engine.UIStyle_Combo')
	bSupportsPrimaryStyle=false
	Position=(Value(2)=100.0,Value(3)=40.0,ScaleType(2)=EVALPOS_PixelOwner,ScaleType(3)=EVALPOS_PixelOwner)
	EventProvider=WidgetEventComponent
}
