class SeqCond_SwitchBase extends SequenceCondition
	abstract
	native
	hidecategories(Object);

event VerifyDefaultCaseValue();

event bool IsFallThruEnabled(int ValueIndex)
{
	return false;
}

event InsertValueEntry(int InsertIndex);

event RemoveValueEntry(int RemoveIndex);

defaultproperties
{
	OutputLinks(0)=(Links=none,LinkDesc="Default",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,ActivateDelay=0.0000000,DrawY=0,bHidden=false)
	ObjCategory="Switch"
}
