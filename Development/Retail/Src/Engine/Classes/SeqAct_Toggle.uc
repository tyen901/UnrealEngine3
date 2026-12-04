class SeqAct_Toggle extends SequenceAction
	native(Sequence);

cpptext
{
	virtual void Activated() override;
}

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return true;
}

defaultproperties
{
	ObjName="Toggle"
	ObjCategory="Toggle"
	InputLinks(0)=(LinkDesc="Turn On")
	InputLinks(1)=(LinkDesc="Turn Off")
	InputLinks(2)=(LinkDesc="Toggle")
	VariableLinks(1)=(ExpectedType=class'SeqVar_Bool',LinkDesc="Bool",MinVars=0)
	EventLinks(0)=(ExpectedType=class'SequenceEvent',LinkDesc="Event")
}
