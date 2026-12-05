class UIAction_SetProgressBarValue extends UIAction_SetValue;

var() float NewValue;
var() bool bPercentageValue;

defaultproperties
{
	VariableLinks(3)=(ExpectedType=class'SeqVar_Float',LinkDesc="New Value",PropertyName=NewValue,MinVars=1,MaxVars=255)
	ObjName="Set ProgressBar Value"
}
