class SeqEvent_GetInventory extends SequenceEvent
	native(Sequence);

cpptext
{
	virtual UBOOL CheckActivate(AActor* InOriginator, AActor* InInstigator, UBOOL bTest = FALSE,
		TArray<INT>* ActivateIndices = NULL, UBOOL bPushTop = FALSE);
}

defaultproperties
{
	bPlayerOnly=False
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Inventory",bWriteable=True,MinVars=1,MaxVars=255)
	ObjName="Get Inventory"
	ObjCategory="Pawn"
}
