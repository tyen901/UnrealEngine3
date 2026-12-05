class UIAction_GetProgressBarValue extends UIAction_GetValue;

var float Value;
var() bool bPercentageValue;

defaultproperties
{
	VariableLinks(3)=(ExpectedType=class'SeqVar_Float',LinkDesc="Value",PropertyName=Value,bWriteable=true,MinVars=1,MaxVars=255)
	ObjName="Get ProgressBar Value"
}
