// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class SeqAct_CauseDamage extends SequenceAction
	native(Sequence);

var() class<DamageType> DamageType;
var() float Momentum;
var() float DamageAmount;
var Actor Instigator;

defaultproperties
{
	Momentum=500.f
	VariableLinks(1)=(ExpectedType=class'SeqVar_Float',LinkDesc="Amount",PropertyName=DamageAmount,MinVars=1,MaxVars=255)
	VariableLinks(2)=(ExpectedType=class'SeqVar_Object',LinkDesc="Instigator",PropertyName=Instigator,MinVars=1,MaxVars=255)
	ObjClassVersion=2
	ObjName="Cause Damage"
	ObjCategory="Actor"
}
