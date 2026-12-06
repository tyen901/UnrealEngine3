class SeqVar_Union extends SequenceVariable
	native
	hidecategories(Object);

var array< Class<SequenceVariable> > SupportedVariableClasses;
var() int IntValue;
var() int BoolValue;
var() float FloatValue;
var() string StringValue;
var() Object ObjectValue;

defaultproperties
{
	SupportedVariableClasses(0)=Class'Engine.SeqVar_Bool'
	SupportedVariableClasses(1)=Class'Engine.SeqVar_Int'
	SupportedVariableClasses(2)=Class'Engine.SeqVar_Object'
	SupportedVariableClasses(3)=Class'Engine.SeqVar_String'
	SupportedVariableClasses(4)=Class'Engine.SeqVar_Float'
	ObjName="Union"
	ObjColor=(R=255,G=255,B=255,A=255)
}
