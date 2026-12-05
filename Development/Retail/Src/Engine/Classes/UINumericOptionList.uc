class UINumericOptionList extends UIOptionListBase
	native(UIPrivate)
	placeable;

var(OptionList) UIRangeData RangeValue;

native final function bool SetValue(float NewValue, optional bool bPercentageValue);
native final function float GetValue(optional bool bPercentageValue);

defaultproperties
{
	DataSource=(RequiredFieldType=DATATYPE_RangeProperty,BindingIndex=-1)
	RangeValue=(CurrentValue=0.0,MinValue=0.0,MaxValue=0.0,NudgeValue=1.0,bIntRange=false)
}
