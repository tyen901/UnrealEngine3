class SeqCond_IsSameTeam extends SequenceCondition
	native(Sequence);

defaultproperties
{
	OutputLinks(0)=(LinkDesc="True")
	OutputLinks(1)=(LinkDesc="False")
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Players",MinVars=1,MaxVars=255)
	ObjName="Same Team"
}
