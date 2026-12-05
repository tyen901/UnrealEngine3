class UIAction_ActivateLevelEvent extends UIAction
	native;

var() name EventName;

defaultproperties
{
	EventName=DefaultEvent
	bAutoActivateOutputLinks=False
	OutputLinks(0)=(LinkDesc="Failed")
	OutputLinks(1)=(LinkDesc="Success")
	VariableLinks.Empty
	VariableLinks(0)=(ExpectedType=class'SeqVar_Int',LinkDesc="Player Index",bWriteable=True,bHidden=True,MinVars=1,MaxVars=255)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Int',LinkDesc="Gamepad Id",PropertyName=GamepadID,bWriteable=True,bHidden=True,MinVars=1,MaxVars=255)
	ObjName="Activate Level Event"
	ObjCategory="Level"
}
