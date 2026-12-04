class UICheckbox extends UIButton
	native(UserInterface)
	placeable
	implements(UIDataStorePublisher);

var(Sound) name CheckedCue, UncheckedCue;
var(Data) databinding UIDataStoreBinding ValueDataSource;
var(Image) const export editinline noclear UIComp_DrawImage CheckedImageComponent;
var(Value) bool bIsChecked;

final public function SetCheckImage(Surface NewImage)
{
	if (CheckedImageComponent != None)
	{
		CheckedImageComponent.SetImage(NewImage);
	}
}

final public function bool IsChecked()
{
	return bIsChecked;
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

native public function bool SaveSubscriberValue(out array<UIDataStore> out_BoundDataStores, optional int BindingIndex);

native public function SetValue(bool bShouldBeChecked, optional int PlayerIndex);

final public function OnSetBoolValue(UIAction_SetBoolValue Action)
{
	SetValue(Action.bNewValue);
}

defaultproperties
{
	CheckedCue=CheckboxChecked
	UncheckedCue=CheckboxUnchecked
	ValueDataSource=(RequiredFieldType=DATATYPE_Property,BindingIndex=INDEX_NONE)
	ClickedCue=None

	Begin Object Class=UIComp_DrawImage Name=CheckedImageTemplate
		StyleResolverTag='Check Style'
		ImageStyle=(DefaultStyleTag=DefaultCheckbox)
	End Object
	CheckedImageComponent=CheckedImageTemplate

	Begin Object Name=BackgroundImageTemplate
	End Object
	BackgroundImageComponent=BackgroundImageTemplate

	Begin Object Name=WidgetEventComponent
	End Object
	EventProvider=WidgetEventComponent
}
