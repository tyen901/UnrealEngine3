class SeqAct_AttachToActor extends SequenceAction;

var() bool bDetach;
var() bool bHardAttach;
var() bool bUseRelativeOffset;
var() bool bUseRelativeRotation;
var() name BoneName;
var() vector RelativeOffset;
var() rotator RelativeRotation;

defaultproperties
{
	bHardAttach=True
	VariableLinks(1)=(ExpectedType=class'SeqVar_Object',LinkDesc="Attachment",MinVars=1,MaxVars=255)
	ObjClassVersion=2
	ObjName="Attach to Actor"
	ObjCategory="Actor"
}
