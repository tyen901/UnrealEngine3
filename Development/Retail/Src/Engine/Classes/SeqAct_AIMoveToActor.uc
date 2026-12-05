// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class SeqAct_AIMoveToActor extends SeqAct_Latent
	native(Sequence)
	hidecategories(Object);

var() bool bInterruptable;
cpptext
{
	virtual void Activated();
	virtual UBOOL UpdateOp(FLOAT DeltaTime);
}

defaultproperties
{
	OutputLinks(2)=(LinkDesc="Out")
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Target",PropertyName=Targets,MinVars=1,MaxVars=255)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Object',LinkDesc="Destination",MinVars=1,MaxVars=255)
	VariableLinks(2)=(ExpectedType=class'SeqVar_Object',LinkDesc="Look At",MinVars=1,MaxVars=255)
	ObjClassVersion=2
	ObjName="Move To Actor (Latent)"
	ObjCategory="AI"
}
