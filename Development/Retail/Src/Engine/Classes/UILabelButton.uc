class UILabelButton extends UIButton
	native(UserInterface)
	placeable
	implements(UIDataStorePublisher);

var(Data) UIDataStoreBinding CaptionDataSource;
var(Data) const export editinline noclear UIComp_DrawString StringRenderComponent;

native public function SetCaption(string NewText);

final public event string GetCaption()
{
	return StringRenderComponent.GetValue();
}

public function OnSetLabelText(UIAction_SetLabelText Action)
{
	SetCaption(Action.NewText);
}

public function OnGetTextValue(UIAction_GetTextValue Action)
{
	Action.StringValue = GetCaption();
}

native final public function SetTextAlignment(EUIAlignment Horizontal, EUIAlignment Vertical);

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

defaultproperties
{
	CaptionDataSource=(RequiredFieldType=DATATYPE_Property,MarkupString="Button Text",BindingIndex=INDEX_NONE)
	Begin Object Class=UIComp_DrawString Name=LabelStringRenderer
		StyleResolverTag="Caption Style"
		StringStyle=(DefaultStyleTag=DefaultLabelButtonStyle)
	End Object
	StringRenderComponent=LabelStringRenderer
	PrimaryStyle=(DefaultStyleTag=DefaultLabelButtonStyle,RequiredStyleClass=class'UIStyle_Combo')
}
