// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class SeqAct_AttachToEvent extends SequenceAction
	native(Sequence);

var() bool bPreferController;
cpptext
{
	virtual void Activated();
}

defaultproperties
{
	ObjName="Attach To Event"
	ObjCategory="Event"
	VariableLinks.Empty
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Attachee",MinVars=1,MaxVars=255)
	EventLinks(0)=(ExpectedType=class'SequenceEvent',LinkDesc="Event")
}
