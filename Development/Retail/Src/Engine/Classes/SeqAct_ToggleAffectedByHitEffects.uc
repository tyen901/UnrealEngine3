class SeqAct_ToggleAffectedByHitEffects extends SequenceAction
	hidecategories(Object);

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return true;
}

defaultproperties
{
	InputLinks(0)=(LinkDesc="Enable",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(1)=(LinkDesc="Disable",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(2)=(LinkDesc="Toggle",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	ObjName="Toggle AffectedByHitEffects"
	ObjCategory="Toggle"
}
