// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class SeqAct_Trace extends SequenceAction
	native(Sequence);

var() bool bTraceActors;
var() bool bTraceWorld;
var() vector TraceExtent;
var() vector StartOffset;
var() vector EndOffset;
var() editconst Object HitObject;
var() editconst float Distance;

cpptext
{
	virtual void Activated();
	virtual void DeActivated() {}
}

defaultproperties
{
	ObjName="Trace"
	ObjCategory="Level"
	bTraceWorld=true

	VariableLinks.Empty
	VariableLinks(0)=(LinkDesc="Start",ExpectedType=class'SeqVar_Object',MinVars=1,MaxVars=255)
	VariableLinks(1)=(LinkDesc="End",ExpectedType=class'SeqVar_Object',MinVars=1,MaxVars=255)
	VariableLinks(2)=(LinkDesc="HitObject",ExpectedType=class'SeqVar_Object',bWriteable=true,PropertyName=HitObject,MinVars=1,MaxVars=255)
	VariableLinks(3)=(LinkDesc="Distance",ExpectedType=class'SeqVar_Float',bWriteable=true,PropertyName=Distance,MinVars=1,MaxVars=255)

	OutputLinks(0)=(LinkDesc="Not Obstructed")
	OutputLinks(1)=(LinkDesc="Obstructed")
}
