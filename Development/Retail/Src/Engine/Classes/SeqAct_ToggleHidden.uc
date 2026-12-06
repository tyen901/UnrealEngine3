class SeqAct_ToggleHidden extends SeqAct_Toggle
	hidecategories(Object);

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return false;
}

defaultproperties
{
	InputLinks(0)=(LinkDesc="Hide",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(1)=(LinkDesc="UnHide",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(2)=(LinkDesc="Toggle",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	ObjName="Toggle Hidden"
}
