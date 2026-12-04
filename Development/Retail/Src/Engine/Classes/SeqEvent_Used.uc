class SeqEvent_Used extends SequenceEvent
	native(Sequence);

cpptext
{
	virtual UBOOL CheckActivate(AActor* InOriginator, AActor* InInstigator, UBOOL bTest = FALSE,
		TArray<INT>* ActivateIndices = NULL, UBOOL bPushTop = FALSE);
}

var() bool bAimToInteract;
var() float InteractDistance;
var() string InteractText;
var() Texture2D InteractIcon;

defaultproperties
{
	bAimToInteract=True
	InteractDistance=128
	InteractText="Use"
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Instigator",bWriteable=True,MinVars=1,MaxVars=255)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Float',LinkDesc="Distance",bWriteable=True,MinVars=1,MaxVars=255)
	ObjName="Used"
}
