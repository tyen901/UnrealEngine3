// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class SeqAct_GetVelocity extends SequenceAction
	native(Sequence);

var() editconst float Velocity;

cpptext
{
	virtual void Activated();
}

defaultproperties
{
	ObjName="Get Velocity"
	ObjCategory="Actor"
	VariableLinks(1)=(ExpectedType=class'SeqVar_Float',LinkDesc="Velocity",bWriteable=true,PropertyName=Velocity,MinVars=1,MaxVars=255)
}
