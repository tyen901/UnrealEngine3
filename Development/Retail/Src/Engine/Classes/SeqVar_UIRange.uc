class SeqVar_UIRange extends SequenceVariable
	native(Sequence)
	hidecategories(Object)
	dependson(UIRoot);

var() UIRoot.UIRangeData RangeValue;

event bool IsValidLevelSequenceObject()
{
	return false;
}

defaultproperties
{
	ObjName="UI Range"
	ObjCategory="UI"
	ObjColor=(B=192,G=128,R=128,A=255)
}
