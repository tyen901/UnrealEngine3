class SeqAct_Gate extends SequenceAction
	native(Sequence);

var() bool bOpen;
var() int AutoCloseCount;

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return true;
}

defaultproperties
{
	bOpen=True
	bAutoActivateOutputLinks=False
	InputLinks(0)=(LinkDesc="In")
	InputLinks(1)=(LinkDesc="Open")
	InputLinks(2)=(LinkDesc="Close")
	InputLinks(3)=(LinkDesc="Toggle")
	VariableLinks.Empty
	ObjName="Gate"
	ObjCategory="Misc"
}
