class SeqAct_ToggleDynamicChannel extends SequenceAction
	native(Sequence);

cpptext
{
	virtual void Activated();
}

defaultproperties
{
	InputLinks(0)=(LinkDesc="Turn On")
	InputLinks(1)=(LinkDesc="Turn Off")
	InputLinks(2)=(LinkDesc="Toggle")
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Light",MinVars=1,MaxVars=255)
	ObjName="Toggle Dynamic Channel"
	ObjCategory="Toggle"
}
