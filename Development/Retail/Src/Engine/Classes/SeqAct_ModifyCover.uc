class SeqAct_ModifyCover extends SequenceAction
	hidecategories(Object)
	dependson(CoverLink);

var() array<int> Slots;
var() CoverLink.ECoverType ManualCoverType;

defaultproperties
{
	InputLinks(0)=(LinkDesc="Enable Slots",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(1)=(LinkDesc="Disable Slots",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(2)=(LinkDesc="Auto Adjust",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(3)=(LinkDesc="Manual Adjust",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	ObjName="Modify Cover"
	ObjCategory="Cover"
}
