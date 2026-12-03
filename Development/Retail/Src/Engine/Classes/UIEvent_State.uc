class UIEvent_State extends UIEvent
	native(Sequence)
	abstract;

defaultproperties
{
	bPropagateEvent=false
	VariableLinks.Empty
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="State",bWriteable=true,MinVars=1,MaxVars=255)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Int',LinkDesc="Player Index",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255)
	VariableLinks(2)=(ExpectedType=class'SeqVar_Int',LinkDesc="Gamepad Id",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255)
	ObjName="State Event"
}
