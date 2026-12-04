class SeqVar_Object extends SequenceVariable
	native(Sequence)
	hidecategories(Object);

var() Object ObjValue;
var const array<class<Object> > SupportedClasses;

function Object GetObjectValue()
{
	return ObjValue;
}

function SetObjectValue(Object NewValue)
{
	ObjValue = NewValue;
}

defaultproperties
{
	SupportedClasses(0)=class'Object'
	ObjName="Object"
	ObjCategory="Object"
	ObjColor=(B=255,G=0,R=255,A=255)
}
