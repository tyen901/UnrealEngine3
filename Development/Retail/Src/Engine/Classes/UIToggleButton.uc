class UIToggleButton extends UILabelButton
	native(UserInterface)
	placeable;

var(Data) databinding UIDataStoreBinding ValueDataSource;
var(Value) bool bIsChecked;
var(Data) const export editinline noclear UIComp_DrawString CheckedStringRenderComponent;
var(Image) const export editinline noclear UIComp_DrawImage CheckedBackgroundImageComponent;

native public function SetCaption(string NewText);

final public function bool IsChecked()
{
	return bIsChecked;
}

native final public function SetValue(bool bShouldBeChecked, optional int PlayerIndex);

public function bool ButtonClicked(UIScreenObject Sender, int PlayerIndex)
{
	SetValue(!IsChecked());
	return false;
}

final public function OnSetBoolValue(UIAction_SetBoolValue Action)
{
	SetValue(Action.bNewValue);
}

defaultproperties
{
	ValueDataSource=(RequiredFieldType=DATATYPE_Property,BindingIndex=INDEX_NONE)

	Begin Object Class=UIComp_DrawString Name=CheckedLabelStringRenderer
		StyleResolverTag="Caption Style (Checked)"
		StringStyle=(DefaultStyleTag=DefaultToggleButtonStyle)
	End Object
	CheckedStringRenderComponent=CheckedLabelStringRenderer

	Begin Object Class=UIComp_DrawImage Name=CheckedBackgroundImageTemplate
		StyleResolverTag="Background Image Style (Checked)"
		ImageStyle=(DefaultStyleTag=DefaultToggleButtonBackgroundStyle)
	End Object
	CheckedBackgroundImageComponent=CheckedBackgroundImageTemplate

	Begin Object Name=LabelStringRenderer
	End Object
	StringRenderComponent=LabelStringRenderer

	Begin Object Name=BackgroundImageTemplate
	End Object
	BackgroundImageComponent=BackgroundImageTemplate

	Begin Object Name=WidgetEventComponent
	End Object
	EventProvider=WidgetEventComponent
	OnClicked=ButtonClicked
}
